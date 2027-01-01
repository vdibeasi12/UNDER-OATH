#include "World/UOCityBuilder.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextRenderActor.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "UnderOath.h"
#include "Vehicles/UOVehicle.h"
#include "World/UOPlaceholderMaterial.h"

namespace
{
	// The story core, already built by hand, sits inside this box. Nothing generated goes in it.
	const float CityCoreMinX = -4600.0f;
	const float CityCoreMaxX = 7600.0f;
	const float CityCoreMinY = -6300.0f;
	const float CityCoreMaxY = 6300.0f;

	const float CityMainStreetX = -1100.0f;
	const float CityPortRoadY = -2100.0f;
	const float CitySuburbSpineY = -1050.0f;

	struct FCityCanvas
	{
		UWorld* World = nullptr;
		AActor* Holder = nullptr;
		UStaticMesh* Cube = nullptr;
		TMap<FString, UInstancedStaticMeshComponent*> Batches;
		int32 Boxes = 0;

		UInstancedStaticMeshComponent* Batch(const FLinearColor& Color, bool bSolid)
		{
			const FString Key = FString::Printf(TEXT("%d_%d_%d_%d"),
				FMath::RoundToInt32(Color.R * 100.0f), FMath::RoundToInt32(Color.G * 100.0f), FMath::RoundToInt32(Color.B * 100.0f), bSolid ? 1 : 0);
			if (UInstancedStaticMeshComponent** Found = Batches.Find(Key))
			{
				return *Found;
			}

			UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(Holder);
			Component->SetMobility(EComponentMobility::Movable);
			Component->SetStaticMesh(Cube);
			Component->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
			if (bSolid)
			{
				Component->SetCollisionProfileName(TEXT("BlockAll"));
			}
			Component->SetCastShadow(bSolid);
			Component->SetCanEverAffectNavigation(false);
			Component->AttachToComponent(Holder->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
			Component->RegisterComponent();
			UOPlaceholderMaterial::Tint(Component, Color);

			Batches.Add(Key, Component);
			return Component;
		}

		/** A box you can bump into. Center and Size in centimetres. */
		void Solid(const FVector& Center, const FVector& Size, const FLinearColor& Color)
		{
			Batch(Color, true)->AddInstance(FTransform(FRotator::ZeroRotator, Center, Size / 100.0));
			++Boxes;
		}

		/** A solid box standing on the ground. Base is the centre of its footprint. */
		void Block(const FVector2D& Base, const FVector& Size, const FLinearColor& Color)
		{
			Solid(FVector(Base.X, Base.Y, Size.Z * 0.5), Size, Color);
		}

		/** A thin patch painted on the ground: road, field, water. No collision. */
		void Flat(float MinX, float MaxX, float MinY, float MaxY, float Z, const FLinearColor& Color)
		{
			const FVector Center((MinX + MaxX) * 0.5f, (MinY + MaxY) * 0.5f, Z);
			const FVector Size(FMath::Abs(MaxX - MinX), FMath::Abs(MaxY - MinY), 2.0f);
			Batch(Color, false)->AddInstance(FTransform(FRotator::ZeroRotator, Center, Size / 100.0));
			++Boxes;
		}

		void Sign(const FVector& Location, float FacingYaw, const TCHAR* Text, float Size)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ATextRenderActor* SignActor = World->SpawnActor<ATextRenderActor>(
				ATextRenderActor::StaticClass(), FTransform(FRotator(0.0f, FacingYaw, 0.0f), Location), Params);
			UTextRenderComponent* TextComponent = SignActor ? SignActor->GetTextRender() : nullptr;
			if (TextComponent)
			{
				TextComponent->SetMobility(EComponentMobility::Movable);
				TextComponent->SetHorizontalAlignment(EHTA_Center);
				TextComponent->SetVerticalAlignment(EVRTA_TextCenter);
				TextComponent->SetWorldSize(Size);
				TextComponent->SetTextRenderColor(FColor(240, 200, 90));
				TextComponent->SetText(FText::FromString(Text));
			}
		}

		/** A district name readable from all four sides, high above its centre. */
		void DistrictSign(const FVector2D& Center, float Height, const TCHAR* Text)
		{
			for (int32 Side = 0; Side < 4; ++Side)
			{
				Sign(FVector(Center.X, Center.Y, Height), Side * 90.0f, Text, 900.0f);
			}
		}

		bool Car(const FVector2D& Location, float Yaw, const FLinearColor& Color, const TCHAR* Name)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AUOVehicle* Vehicle = World->SpawnActor<AUOVehicle>(
				AUOVehicle::StaticClass(), FTransform(FRotator(0.0f, Yaw, 0.0f), FVector(Location.X, Location.Y, 90.0)), Params);
			if (!Vehicle)
			{
				return false;
			}
			Vehicle->DisplayName = FText::FromString(Name);
			Vehicle->SetBodyColor(Color);
			return true;
		}
	};

	FUORoad CityRoad(bool bAlongX, float Fixed, float Min, float Max, float Width, bool bTraffic = true)
	{
		FUORoad Road;
		Road.bAlongX = bAlongX;
		Road.Fixed = Fixed;
		Road.Min = Min;
		Road.Max = Max;
		Road.Width = Width;
		Road.bTraffic = bTraffic;
		return Road;
	}

	bool CityInsideCore(float X, float Y, float Margin)
	{
		return X > CityCoreMinX - Margin && X < CityCoreMaxX + Margin && Y > CityCoreMinY - Margin && Y < CityCoreMaxY + Margin;
	}
}

FName FUOCityBuilder::DistrictAt(const FVector2D& Point)
{
	// Chinatown sits in the corner between downtown and the industrial zone, so it is checked first.
	if (Point.X >= 14500.0 && Point.X <= 25000.0 && Point.Y >= 10500.0 && Point.Y <= 21500.0)
	{
		return FName(TEXT("chinatown"));
	}

	// These follow the road layout below: downtown is the eastern grid, the
	// industrial zone and port the northern one, the suburbs the southern one,
	// and everything out along the western highway is country.
	if (Point.Y >= 13000.0)
	{
		return FName(TEXT("downtown"));
	}
	if (Point.X >= 11000.0)
	{
		return Point.X >= 29000.0 ? FName(TEXT("port")) : FName(TEXT("industrial"));
	}
	if (Point.Y <= -14500.0)
	{
		return FName(TEXT("country"));
	}
	if (Point.X <= -8000.0)
	{
		return FName(TEXT("suburbs"));
	}
	return FName(TEXT("core"));
}

void FUOCityBuilder::LayOutRoads(TArray<FUORoad>& OutRoads)
{
	OutRoads.Reset();

	// The two story streets. No traffic: chases and scenes happen here on foot.
	OutRoads.Add(CityRoad(false, CityMainStreetX, -6000.0f, 6000.0f, 600.0f, false));
	OutRoads.Add(CityRoad(true, CityPortRoadY, CityMainStreetX, 7400.0f, 500.0f, false));

	// Their extensions out of the core.
	OutRoads.Add(CityRoad(false, CityMainStreetX, -72000.0f, -6000.0f, 700.0f));  // west: the country highway
	OutRoads.Add(CityRoad(false, CityMainStreetX, 6000.0f, 44000.0f, 700.0f));    // east: the downtown avenue
	OutRoads.Add(CityRoad(true, CityPortRoadY, 7400.0f, 40000.0f, 600.0f));       // north: the port road
	OutRoads.Add(CityRoad(true, CitySuburbSpineY, -37000.0f, CityMainStreetX, 500.0f)); // south: into the suburbs

	// Suburbs, south. Streets every 4000.
	for (int32 Row = 0; Row < 8; ++Row)
	{
		OutRoads.Add(CityRoad(false, -9000.0f - Row * 4000.0f, CitySuburbSpineY - 12000.0f, CitySuburbSpineY + 12000.0f, 420.0f));
	}
	for (int32 Column = -3; Column <= 3; ++Column)
	{
		if (Column != 0)
		{
			OutRoads.Add(CityRoad(true, CitySuburbSpineY + Column * 4000.0f, -37000.0f, -9000.0f, 420.0f));
		}
	}

	// Downtown, east. Blocks of 5000.
	for (int32 Row = 0; Row < 7; ++Row)
	{
		OutRoads.Add(CityRoad(true, 14000.0f + Row * 5000.0f, -16100.0f, 13900.0f, 600.0f));
	}
	for (int32 Column = -3; Column <= 3; ++Column)
	{
		if (Column != 0)
		{
			OutRoads.Add(CityRoad(false, CityMainStreetX + Column * 5000.0f, 14000.0f, 44000.0f, 600.0f));
		}
	}

	// Industrial zone and port, north. Blocks of 6000.
	for (int32 Row = 0; Row < 5; ++Row)
	{
		OutRoads.Add(CityRoad(false, 12000.0f + Row * 6000.0f, -14100.0f, 9900.0f, 600.0f));
	}
	const float IndustrialColumns[] = { -14100.0f, -8100.0f, 3900.0f, 9900.0f };
	for (const float Y : IndustrialColumns)
	{
		OutRoads.Add(CityRoad(true, Y, 12000.0f, 36000.0f, 600.0f));
	}

	// Chinatown, north-east: narrow streets between the docks and downtown.
	// Lantern Street runs on from the industrial grid; Gate Street runs on from the downtown grid.
	OutRoads.Add(CityRoad(false, 18000.0f, 9900.0f, 20500.0f, 420.0f));
	OutRoads.Add(CityRoad(false, 15500.0f, 11500.0f, 20500.0f, 380.0f));
	OutRoads.Add(CityRoad(false, 21000.0f, 11500.0f, 20500.0f, 380.0f));
	OutRoads.Add(CityRoad(false, 24000.0f, 11500.0f, 20500.0f, 380.0f));
	OutRoads.Add(CityRoad(true, 11500.0f, 15500.0f, 24000.0f, 380.0f));
	OutRoads.Add(CityRoad(true, 14500.0f, 13900.0f, 24000.0f, 420.0f));
	OutRoads.Add(CityRoad(true, 17500.0f, 15500.0f, 24000.0f, 380.0f));
	OutRoads.Add(CityRoad(true, 20500.0f, 15500.0f, 24000.0f, 380.0f));

	// A village on the highway, out west.
	OutRoads.Add(CityRoad(true, -45000.0f, -9000.0f, 7000.0f, 420.0f));
}

void FUOCityBuilder::SplitIntoSegments(const TArray<FUORoad>& Roads, TArray<FUORoadSegment>& OutSegments)
{
	OutSegments.Reset();

	for (int32 Index = 0; Index < Roads.Num(); ++Index)
	{
		const FUORoad& Road = Roads[Index];

		// Every point along this road where another road meets or crosses it.
		TArray<float> Stops;
		Stops.Add(Road.Min);
		Stops.Add(Road.Max);
		for (int32 OtherIndex = 0; OtherIndex < Roads.Num(); ++OtherIndex)
		{
			const FUORoad& Other = Roads[OtherIndex];
			if (OtherIndex == Index || Other.bAlongX == Road.bAlongX)
			{
				continue;
			}
			const bool bOtherReachesUs = Road.Fixed >= Other.Min - 1.0f && Road.Fixed <= Other.Max + 1.0f;
			const bool bWithinUs = Other.Fixed > Road.Min + 1.0f && Other.Fixed < Road.Max - 1.0f;
			if (bOtherReachesUs && bWithinUs)
			{
				Stops.Add(Other.Fixed);
			}
		}
		Stops.Sort();

		for (int32 StopIndex = 0; StopIndex + 1 < Stops.Num(); ++StopIndex)
		{
			const float From = Stops[StopIndex];
			const float To = Stops[StopIndex + 1];
			if (To - From < 50.0f)
			{
				continue;
			}

			FUORoadSegment Segment;
			Segment.A = Road.bAlongX ? FVector2D(From, Road.Fixed) : FVector2D(Road.Fixed, From);
			Segment.B = Road.bAlongX ? FVector2D(To, Road.Fixed) : FVector2D(Road.Fixed, To);
			Segment.Width = Road.Width;
			Segment.bTraffic = Road.bTraffic;
			OutSegments.Add(Segment);
		}
	}
}

FUOCityResult FUOCityBuilder::Build(UWorld* World)
{
	FUOCityResult Result;
	if (!World)
	{
		return Result;
	}

	FCityCanvas Canvas;
	Canvas.World = World;
	Canvas.Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!Canvas.Cube)
	{
		UE_LOG(LogUnderOath, Error, TEXT("Could not load /Engine/BasicShapes/Cube. The wider city was not built."));
		return Result;
	}

	FActorSpawnParameters HolderParams;
	HolderParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Canvas.Holder = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, HolderParams);
	if (!Canvas.Holder)
	{
		return Result;
	}
	USceneComponent* HolderRoot = NewObject<USceneComponent>(Canvas.Holder, TEXT("CityRoot"));
	HolderRoot->SetMobility(EComponentMobility::Movable);
	Canvas.Holder->SetRootComponent(HolderRoot);
	HolderRoot->RegisterComponent();

	const FLinearColor ColRoad(0.035f, 0.035f, 0.04f);
	const FLinearColor ColPavement(0.4f, 0.4f, 0.4f);
	const FLinearColor ColTree(0.1f, 0.3f, 0.1f);
	const FLinearColor ColWater(0.05f, 0.2f, 0.4f);

	FRandomStream Random(1414);

	// ---- Roads
	TArray<FUORoad> Roads;
	LayOutRoads(Roads);
	for (const FUORoad& Road : Roads)
	{
		const float Half = Road.Width * 0.5f;
		if (Road.bAlongX)
		{
			Canvas.Flat(Road.Min, Road.Max, Road.Fixed - Half, Road.Fixed + Half, 1.2f, ColRoad);
		}
		else
		{
			Canvas.Flat(Road.Fixed - Half, Road.Fixed + Half, Road.Min, Road.Max, 1.2f, ColRoad);
		}
	}
	SplitIntoSegments(Roads, Result.Segments);

	// ---- Suburbs, south: four houses and some trees in every block.
	{
		const FLinearColor HouseColors[] = { FLinearColor(0.6f, 0.55f, 0.45f), FLinearColor(0.5f, 0.42f, 0.38f), FLinearColor(0.62f, 0.62f, 0.58f) };
		const FLinearColor RoofColors[] = { FLinearColor(0.25f, 0.1f, 0.08f), FLinearColor(0.15f, 0.15f, 0.17f) };

		for (int32 Row = 0; Row < 7; ++Row)
		{
			for (int32 Column = -3; Column < 3; ++Column)
			{
				const float BlockX = -11000.0f - Row * 4000.0f;
				const float BlockY = CitySuburbSpineY + Column * 4000.0f + 2000.0f;

				Canvas.Flat(BlockX - 1750.0f, BlockX + 1750.0f, BlockY - 1750.0f, BlockY + 1750.0f, 0.8f, FLinearColor(0.2f, 0.34f, 0.18f));

				for (int32 House = 0; House < 4; ++House)
				{
					const float OffsetX = (House < 2 ? -850.0f : 850.0f) + Random.FRandRange(-120.0f, 120.0f);
					const float OffsetY = (House % 2 == 0 ? -850.0f : 850.0f) + Random.FRandRange(-120.0f, 120.0f);
					const float Wide = Random.FRandRange(800.0f, 1050.0f);
					const float Deep = Random.FRandRange(700.0f, 900.0f);
					const float Tall = Random.RandRange(0, 3) == 0 ? 580.0f : 320.0f;
					const FVector2D Base(BlockX + OffsetX, BlockY + OffsetY);

					Canvas.Block(Base, FVector(Wide, Deep, Tall), HouseColors[Random.RandRange(0, 2)]);
					Canvas.Solid(FVector(Base.X, Base.Y, Tall + 30.0), FVector(Wide + 80.0, Deep + 80.0, 60.0), RoofColors[Random.RandRange(0, 1)]);
					++Result.BuildingCount;
				}

				for (int32 Tree = 0; Tree < 3; ++Tree)
				{
					const FVector2D Base(BlockX + Random.FRandRange(-250.0f, 250.0f), BlockY + Random.FRandRange(-1600.0f, 1600.0f));
					Canvas.Block(Base, FVector(160.0, 160.0, Random.FRandRange(380.0f, 620.0f)), ColTree);
				}
			}
		}
		Canvas.DistrictSign(FVector2D(-23000.0, CitySuburbSpineY), 2600.0f, TEXT("SOUTH SUBURBS"));
	}

	// ---- Downtown, east: towers on a pavement slab in every block.
	{
		const FLinearColor TowerColors[] = { FLinearColor(0.34f, 0.36f, 0.38f), FLinearColor(0.16f, 0.17f, 0.19f), FLinearColor(0.52f, 0.47f, 0.4f), FLinearColor(0.4f, 0.24f, 0.18f) };

		for (int32 Row = 0; Row < 6; ++Row)
		{
			for (int32 Column = -3; Column < 3; ++Column)
			{
				const float BlockY = 16500.0f + Row * 5000.0f;
				const float BlockX = CityMainStreetX + Column * 5000.0f + 2500.0f;

				Canvas.Flat(BlockX - 2150.0f, BlockX + 2150.0f, BlockY - 2150.0f, BlockY + 2150.0f, 1.6f, ColPavement);

				// Taller toward the middle of the district.
				// The first block on the avenue belongs to the story: club, headquarters, substation.
				if (Row == 0 && Column == 0)
				{
					continue;
				}

				const float Centrality = 1.0f - FMath::Clamp((FMath::Abs(Row - 2.5f) + FMath::Abs(Column + 0.5f)) / 5.5f, 0.0f, 1.0f);
				for (int32 Tower = 0; Tower < 4; ++Tower)
				{
					if (Random.RandRange(0, 5) == 0)
					{
						continue; // an empty lot
					}
					const float OffsetX = Tower < 2 ? -1000.0f : 1000.0f;
					const float OffsetY = Tower % 2 == 0 ? -1000.0f : 1000.0f;
					const float Side = Random.FRandRange(1300.0f, 1750.0f);
					const float Tall = Random.FRandRange(1200.0f, 2600.0f) + Centrality * Random.FRandRange(2000.0f, 9000.0f);

					Canvas.Block(FVector2D(BlockX + OffsetX, BlockY + OffsetY), FVector(Side, Side, Tall), TowerColors[Random.RandRange(0, 3)]);
					++Result.BuildingCount;
				}
			}
		}
		Canvas.DistrictSign(FVector2D(CityMainStreetX, 29000.0), 13500.0f, TEXT("DOWNTOWN BLACKRIDGE"));
	}

	// ---- Industrial zone and port, north.
	{
		const FLinearColor ShedColors[] = { FLinearColor(0.32f, 0.3f, 0.28f), FLinearColor(0.4f, 0.36f, 0.3f), FLinearColor(0.25f, 0.28f, 0.3f) };
		const FLinearColor ContainerColors[] = { FLinearColor(0.1f, 0.25f, 0.45f), FLinearColor(0.5f, 0.2f, 0.1f), FLinearColor(0.15f, 0.4f, 0.2f), FLinearColor(0.55f, 0.5f, 0.15f) };
		const float ColumnEdges[] = { -14100.0f, -8100.0f, CityPortRoadY, 3900.0f, 9900.0f };

		for (int32 Row = 0; Row < 4; ++Row)
		{
			for (int32 Column = 0; Column < 4; ++Column)
			{
				const float BlockX = 15000.0f + Row * 6000.0f;
				const float BlockY = (ColumnEdges[Column] + ColumnEdges[Column + 1]) * 0.5f;
				const bool bPortRow = Row == 3;

				if (bPortRow && (Column == 1 || Column == 2))
				{
					// Ironport, the story's own container yard, stands here.
					continue;
				}

				if (bPortRow)
				{
					// Container stacks.
					for (int32 Stack = 0; Stack < 10; ++Stack)
					{
						const FVector2D Base(BlockX + Random.FRandRange(-2000.0f, 2000.0f), BlockY + Random.FRandRange(-2000.0f, 2000.0f));
						const int32 High = Random.RandRange(1, 3);
						Canvas.Block(Base, FVector(1220.0, 244.0, 260.0 * High), ContainerColors[Random.RandRange(0, 3)]);
					}
				}
				else
				{
					const float Long = Random.FRandRange(2800.0f, 4200.0f);
					const float Wide = Random.FRandRange(2000.0f, 3400.0f);
					Canvas.Block(FVector2D(BlockX, BlockY), FVector(Long, Wide, Random.FRandRange(700.0f, 1300.0f)), ShedColors[Random.RandRange(0, 2)]);
					++Result.BuildingCount;

					// A chimney or a pair of tanks beside some of them.
					if (Random.RandRange(0, 1) == 0)
					{
						Canvas.Block(FVector2D(BlockX + Long * 0.5f + 350.0f, BlockY), FVector(260.0, 260.0, Random.FRandRange(2200.0f, 3600.0f)), FLinearColor(0.5f, 0.2f, 0.15f));
					}
					else
					{
						Canvas.Block(FVector2D(BlockX - Long * 0.5f - 450.0f, BlockY - 500.0f), FVector(600.0, 600.0, 800.0), FLinearColor(0.7f, 0.7f, 0.72f));
						Canvas.Block(FVector2D(BlockX - Long * 0.5f - 450.0f, BlockY + 500.0f), FVector(600.0, 600.0, 800.0), FLinearColor(0.7f, 0.7f, 0.72f));
					}
				}
			}
		}

		// Quay cranes, the quay wall, and the water beyond it.
		for (int32 Crane = 0; Crane < 5; ++Crane)
		{
			const float Y = -10500.0f + Crane * 5000.0f;
			Canvas.Block(FVector2D(39200.0, Y), FVector(300.0, 300.0, 4200.0), FLinearColor(0.75f, 0.45f, 0.05f));
			Canvas.Solid(FVector(40100.0, Y, 4100.0), FVector(2600.0, 240.0, 220.0), FLinearColor(0.75f, 0.45f, 0.05f));
		}
		Canvas.Solid(FVector(40600.0, CityPortRoadY, 60.0), FVector(200.0, 30000.0, 120.0), ColPavement);
		Canvas.Flat(40700.0f, 110000.0f, -110000.0f, 110000.0f, 2.0f, ColWater);

		Canvas.DistrictSign(FVector2D(24000.0, CityPortRoadY), 4500.0f, TEXT("NORTH DOCKS  -  IRONPORT"));
	}

	// ---- Chinatown, north-east: shop-houses with awnings on narrow streets, a gate, lanterns and a community centre.
	{
		const FLinearColor ShopColors[] = { FLinearColor(0.5f, 0.16f, 0.12f), FLinearColor(0.62f, 0.5f, 0.3f), FLinearColor(0.2f, 0.36f, 0.3f), FLinearColor(0.68f, 0.64f, 0.55f), FLinearColor(0.42f, 0.28f, 0.2f) };
		const FLinearColor AwningColors[] = { FLinearColor(0.75f, 0.06f, 0.05f), FLinearColor(0.08f, 0.4f, 0.22f), FLinearColor(0.8f, 0.62f, 0.1f) };
		const FLinearColor ColLantern(0.9f, 0.05f, 0.04f);
		const FLinearColor ColGateRed(0.65f, 0.05f, 0.05f);
		const FLinearColor ColGateGreen(0.06f, 0.3f, 0.2f);
		const FLinearColor ColGateGold(0.85f, 0.65f, 0.12f);
		const TCHAR* ShopNames[] =
		{
			TEXT("GOLDEN HARVEST RESTAURANT"), TEXT("LOTUS BAKERY"), TEXT("LUCKY STAR GROCERY"), TEXT("HARMONY TEA HOUSE"),
			TEXT("PEARL RIVER SEAFOOD"), TEXT("EVERGREEN HERBAL"), TEXT("EASTERN STAR IMPORTS"), TEXT("MOON GATE NOODLES"),
			TEXT("NEW FORTUNE MARKET"), TEXT("RED LANTERN CAFE"), TEXT("PHOENIX TAILORS"), TEXT("MEI'S DUMPLINGS"),
			TEXT("BLOSSOM BOOKS"), TEXT("NINE BRIDGES PHARMACY"), TEXT("SILVER CRANE GIFTS"), TEXT("LANTERN STREET LAUNDRY"),
			TEXT("WEN FAMILY HARDWARE"), TEXT("SPRING RAIN FLORIST")
		};
		int32 NextShopName = 0;

		// Decoration with no collision: awnings and lanterns.
		const auto Deco = [&Canvas](const FVector& Center, const FVector& Size, const FLinearColor& Color)
		{
			Canvas.Batch(Color, false)->AddInstance(FTransform(FRotator::ZeroRotator, Center, Size / 100.0));
			++Canvas.Boxes;
		};

		const float EdgesX[] = { 15500.0f, 18000.0f, 21000.0f, 24000.0f };
		const float EdgesY[] = { 11500.0f, 14500.0f, 17500.0f, 20500.0f };
		for (int32 BlockRow = 0; BlockRow < 3; ++BlockRow)
		{
			for (int32 BlockColumn = 0; BlockColumn < 3; ++BlockColumn)
			{
				// The pavement starts at the kerb. Buildings stand back from it, leaving room for people to walk.
				Canvas.Flat(EdgesX[BlockRow] + 200.0f, EdgesX[BlockRow + 1] - 200.0f, EdgesY[BlockColumn] + 200.0f, EdgesY[BlockColumn + 1] - 200.0f, 1.6f, ColPavement);
				const float MinX = EdgesX[BlockRow] + 540.0f;
				const float MaxX = EdgesX[BlockRow + 1] - 540.0f;
				const float MinY = EdgesY[BlockColumn] + 540.0f;
				const float MaxY = EdgesY[BlockColumn + 1] - 540.0f;

				if (BlockRow == 1 && BlockColumn == 1)
				{
					// The middle block: the community centre, set back in a square.
					const FVector2D Middle((MinX + MaxX) * 0.5f, (MinY + MaxY) * 0.5f);
					Canvas.Block(Middle, FVector(1500.0, 1700.0, 800.0), FLinearColor(0.7f, 0.66f, 0.56f));
					Canvas.Solid(FVector(Middle.X, Middle.Y, 850.0), FVector(1700.0, 1900.0, 100.0), ColGateGreen);
					Canvas.Sign(FVector(Middle.X, Middle.Y - 870.0, 520.0), -90.0f, TEXT("BLACKRIDGE CHINESE COMMUNITY CENTER"), 110.0f);
					Canvas.Sign(FVector(Middle.X, Middle.Y + 870.0, 520.0), 90.0f, TEXT("BLACKRIDGE CHINESE COMMUNITY CENTER"), 110.0f);
					++Result.BuildingCount;
					continue;
				}

				// Two rows of shop-houses, one facing each of the streets that run past the block.
				for (int32 Face = 0; Face < 2; ++Face)
				{
					const bool bLowSide = Face == 0;
					const float RowY = bLowSide ? MinY + 420.0f : MaxY - 420.0f;
					const float FrontY = bLowSide ? MinY - 10.0f : MaxY + 10.0f;
					const float SignYaw = bLowSide ? -90.0f : 90.0f;
					const int32 Shops = FMath::Max(FMath::FloorToInt32((MaxX - MinX) / 560.0f), 1);
					const float ShopWidth = (MaxX - MinX) / Shops;
					for (int32 Shop = 0; Shop < Shops; ++Shop)
					{
						const float ShopX = MinX + ShopWidth * (Shop + 0.5f);
						const float Tall = Random.FRandRange(650.0f, 1500.0f);
						Canvas.Block(FVector2D(ShopX, RowY), FVector(ShopWidth - 30.0f, 800.0f, Tall), ShopColors[Random.RandRange(0, 4)]);
						Deco(FVector(ShopX, FrontY + (bLowSide ? -60.0f : 60.0f), 320.0f), FVector(ShopWidth - 90.0f, 150.0f, 24.0f), AwningColors[Random.RandRange(0, 2)]);
						++Result.BuildingCount;

						if (Shop == 0 || Shop == Shops / 2)
						{
							Canvas.Sign(FVector(ShopX, FrontY + (bLowSide ? -20.0f : 20.0f), 420.0f), SignYaw, ShopNames[NextShopName % static_cast<int32>(UE_ARRAY_COUNT(ShopNames))], 62.0f);
							++NextShopName;
						}
					}
				}
			}
		}

		// Lanterns strung along Gate Street and Lantern Street.
		for (float LanternX = 14600.0f; LanternX <= 23800.0f; LanternX += 450.0f)
		{
			Deco(FVector(LanternX, 14500.0 - 150.0, 540.0), FVector(46.0, 46.0, 60.0), ColLantern);
			Deco(FVector(LanternX + 225.0, 14500.0 + 150.0, 540.0), FVector(46.0, 46.0, 60.0), ColLantern);
		}
		for (float LanternY = 11700.0f; LanternY <= 20300.0f; LanternY += 450.0f)
		{
			Deco(FVector(18000.0 - 150.0, LanternY, 540.0), FVector(46.0, 46.0, 60.0), ColLantern);
			Deco(FVector(18000.0 + 150.0, LanternY + 225.0, 540.0), FVector(46.0, 46.0, 60.0), ColLantern);
		}

		// The gate, across Gate Street where it leaves downtown.
		{
			const FVector2D Gate(14250.0, 14500.0);
			Canvas.Block(FVector2D(Gate.X, Gate.Y - 330.0), FVector(130.0, 130.0, 950.0), ColGateRed);
			Canvas.Block(FVector2D(Gate.X, Gate.Y + 330.0), FVector(130.0, 130.0, 950.0), ColGateRed);
			Canvas.Solid(FVector(Gate.X, Gate.Y, 1000.0), FVector(170.0, 900.0, 110.0), ColGateGreen);
			Canvas.Solid(FVector(Gate.X, Gate.Y, 1085.0), FVector(260.0, 1080.0, 60.0), ColGateGold);
			Canvas.Sign(FVector(Gate.X - 95.0, Gate.Y, 1000.0), 180.0f, TEXT("CHINATOWN"), 100.0f);
			Canvas.Sign(FVector(Gate.X + 95.0, Gate.Y, 1000.0), 0.0f, TEXT("CHINATOWN"), 100.0f);
		}

		Canvas.DistrictSign(FVector2D(19750.0, 16000.0), 2600.0f, TEXT("CHINATOWN"));
	}

	// ---- Countryside, west: fields, farms and trees along the highway, and a village.
	{
		const FLinearColor FieldColors[] = { FLinearColor(0.55f, 0.5f, 0.15f), FLinearColor(0.25f, 0.4f, 0.12f), FLinearColor(0.35f, 0.25f, 0.12f), FLinearColor(0.4f, 0.5f, 0.2f) };

		for (int32 Strip = 0; Strip < 9; ++Strip)
		{
			const float FieldY = -18000.0f - Strip * 6000.0f;
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				const float NearX = CityMainStreetX + Side * 900.0f;
				const float FarX = CityMainStreetX + Side * Random.FRandRange(9000.0f, 16000.0f);
				Canvas.Flat(FMath::Min(NearX, FarX), FMath::Max(NearX, FarX), FieldY - 2800.0f, FieldY + 2800.0f, 0.8f, FieldColors[Random.RandRange(0, 3)]);

				// A farm on some fields: barn, silo, farmhouse.
				if (Random.RandRange(0, 2) == 0)
				{
					const float FarmX = CityMainStreetX + Side * Random.FRandRange(2200.0f, 4200.0f);
					Canvas.Block(FVector2D(FarmX, FieldY), FVector(1500.0, 1000.0, 700.0), FLinearColor(0.5f, 0.12f, 0.1f));
					Canvas.Block(FVector2D(FarmX + Side * 1100.0f, FieldY - 500.0f), FVector(420.0, 420.0, 1300.0), FLinearColor(0.7f, 0.7f, 0.72f));
					Canvas.Block(FVector2D(FarmX, FieldY + 1500.0f), FVector(900.0, 800.0, 320.0), FLinearColor(0.62f, 0.62f, 0.58f));
					Result.BuildingCount += 2;
				}

				// A stand of trees at the back of the field.
				for (int32 Tree = 0; Tree < 8; ++Tree)
				{
					const FVector2D Base(FarX + Side * Random.FRandRange(200.0f, 2200.0f), FieldY + Random.FRandRange(-2600.0f, 2600.0f));
					Canvas.Block(Base, FVector(200.0, 200.0, Random.FRandRange(500.0f, 900.0f)), ColTree);
				}
			}
		}

		// The village, on a crossroads.
		for (int32 House = 0; House < 12; ++House)
		{
			const float Along = -8200.0f + House * 1250.0f;
			if (FMath::Abs(Along - CityMainStreetX) < 900.0f)
			{
				continue;
			}
			const float Side = House % 2 == 0 ? -1.0f : 1.0f;
			Canvas.Block(FVector2D(Along, -45000.0f + Side * 900.0f), FVector(900.0, 800.0, 320.0), FLinearColor(0.6f, 0.55f, 0.45f));
			Canvas.Solid(FVector(Along, -45000.0f + Side * 900.0f, 350.0), FVector(980.0, 880.0, 60.0), FLinearColor(0.25f, 0.1f, 0.08f));
			++Result.BuildingCount;
		}
		Canvas.Block(FVector2D(900.0, -47200.0), FVector(1200.0, 900.0, 400.0), FLinearColor(0.75f, 0.75f, 0.72f));
		Canvas.Sign(FVector(280.0, -47200.0, 560.0), 180.0f, TEXT("GAS AND GROCERY"), 120.0f);

		Canvas.DistrictSign(FVector2D(CityMainStreetX, -45000.0), 2400.0f, TEXT("MILLBROOK"));
		Canvas.DistrictSign(FVector2D(CityMainStreetX, -24000.0), 2400.0f, TEXT("WEST COUNTY"));
	}

	// ---- Cars to drive, parked clear of the roads.
	{
		const FLinearColor Unmarked(0.08f, 0.1f, 0.16f);
		if (Canvas.Car(FVector2D(-520.0, -1050.0), 0.0f, Unmarked, TEXT("unmarked police car")))
		{
			++Result.VehicleCount;
		}

		struct FParkedCar { FVector2D Location; float Yaw; FLinearColor Color; };
		const FParkedCar Parked[] =
		{
			{ FVector2D(-600.0, 6700.0), 90.0f, FLinearColor(0.5f, 0.08f, 0.08f) },
			{ FVector2D(8000.0, -2600.0), 0.0f, FLinearColor(0.6f, 0.6f, 0.62f) },
			{ FVector2D(-8400.0, -1600.0), 0.0f, FLinearColor(0.1f, 0.3f, 0.15f) },
			{ FVector2D(-620.0, 14600.0), 90.0f, FLinearColor(0.75f, 0.7f, 0.2f) },
			{ FVector2D(12600.0, -2650.0), 0.0f, FLinearColor(0.2f, 0.2f, 0.22f) },
			{ FVector2D(29300.0, -1550.0), 0.0f, FLinearColor(0.35f, 0.1f, 0.1f) },
			{ FVector2D(-1700.0, -44400.0), 90.0f, FLinearColor(0.15f, 0.25f, 0.5f) },
			{ FVector2D(-21500.0, -1450.0), 0.0f, FLinearColor(0.55f, 0.3f, 0.1f) },
			{ FVector2D(-600.0, 29600.0), 90.0f, FLinearColor(0.9f, 0.9f, 0.9f) }
		};
		for (const FParkedCar& Spot : Parked)
		{
			if (!CityInsideCore(static_cast<float>(Spot.Location.X), static_cast<float>(Spot.Location.Y), -400.0f) && Canvas.Car(Spot.Location, Spot.Yaw, Spot.Color, TEXT("car")))
			{
				++Result.VehicleCount;
			}
		}
	}

	UE_LOG(LogUnderOath, Log, TEXT("Wider city built: %d boxes in %d batches, %d buildings, %d road segments, %d cars to drive."),
		Canvas.Boxes, Canvas.Batches.Num(), Result.BuildingCount, Result.Segments.Num(), Result.VehicleCount);
	return Result;
}
