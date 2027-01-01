#include "World/UOPrecinctBuilder.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Components/TextRenderComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextRenderActor.h"
#include "Combat/UOEnemyCharacter.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Interaction/UOInteractableActor.h"
#include "Investigation/UOEvidenceActor.h"
#include "Investigation/UOSuspectCharacter.h"
#include "World/UOCoverZone.h"
#include "World/UOPlaceholderMaterial.h"
#include "World/UOStashes.h"
#include "World/UOStores.h"
#include "World/UOStorySites.h"
#include "UnderOath.h"

namespace
{
	const float BuilderWallHeight = 350.0f;
	const float BuilderWallThickness = 20.0f;

	const FLinearColor ColGround(0.16f, 0.18f, 0.16f);
	const FLinearColor ColAsphalt(0.035f, 0.035f, 0.04f);
	const FLinearColor ColSidewalk(0.42f, 0.42f, 0.42f);
	const FLinearColor ColFloor(0.3f, 0.31f, 0.34f);
	const FLinearColor ColOuterWall(0.45f, 0.4f, 0.34f);
	const FLinearColor ColInnerWall(0.62f, 0.63f, 0.66f);
	const FLinearColor ColFurniture(0.23f, 0.15f, 0.09f);
	const FLinearColor ColMetal(0.2f, 0.22f, 0.25f);
	const FLinearColor ColPolice(0.05f, 0.12f, 0.35f);
	const FLinearColor ColCivilian(0.4f, 0.4f, 0.42f);
	const FLinearColor ColAccent(0.83f, 0.66f, 0.26f);
	const FLinearColor ColWarehouse(0.3f, 0.2f, 0.16f);
	const FLinearColor ColHouse(0.55f, 0.5f, 0.42f);
	const FLinearColor ColRoof(0.25f, 0.1f, 0.08f);
	const FLinearColor ColEvidence(1.0f, 0.82f, 0.05f);

	struct FGreyboxBuilder
	{
		UWorld* World = nullptr;
		UStaticMesh* Cube = nullptr;
		int32 PointsOfInterest = 0;

		/**
		 * Added to every position while a story site is being built, so a whole
		 * site can be authored around the precinct and then set down in its
		 * district. Zero for everything that belongs to the precinct's own block.
		 */
		FVector Origin = FVector::ZeroVector;

		FActorSpawnParameters SpawnParams() const
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			return Params;
		}

		/** Solid box. Center and Size are in world centimetres. */
		void Box(const FVector& Center, const FVector& Size, const FLinearColor& Color) const
		{
			AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform(Center + Origin), SpawnParams());
			if (!Actor)
			{
				return;
			}

			UStaticMeshComponent* Component = Actor->GetStaticMeshComponent();
			Component->SetMobility(EComponentMobility::Movable);
			Component->SetStaticMesh(Cube);
			Actor->SetActorScale3D(Size / 100.0);

			UOPlaceholderMaterial::Tint(Component, Color);
		}

		/** Axis-aligned wall from (X0,Y0) to (X1,Y1), standing on Z 0. */
		void Wall(float X0, float Y0, float X1, float Y1, const FLinearColor& Color, float Height = BuilderWallHeight) const
		{
			const FVector Center((X0 + X1) * 0.5f, (Y0 + Y1) * 0.5f, Height * 0.5f);
			const FVector Size(
				FMath::Abs(X1 - X0) + BuilderWallThickness,
				FMath::Abs(Y1 - Y0) + BuilderWallThickness,
				Height);
			Box(Center, Size, Color);
		}

		/** Prop sitting on the floor: Base is the centre of its footprint. */
		void Prop(const FVector& Base, const FVector& Size, const FLinearColor& Color) const
		{
			Box(Base + FVector(0.0, 0.0, Size.Z * 0.5), Size, Color);
		}

		AUOInteractableActor* PointOfInterest(
			const FVector& Base,
			EUOPlaceholderShape Shape,
			const FVector& Size,
			const FLinearColor& Color,
			const TCHAR* DiscoveryId,
			const TCHAR* Prompt,
			const TCHAR* Title,
			const TCHAR* Body,
			const TCHAR* DialogueId = nullptr)
		{
			AUOInteractableActor* Actor = World->SpawnActor<AUOInteractableActor>(AUOInteractableActor::StaticClass(), FTransform(Base + Origin), SpawnParams());
			if (!Actor)
			{
				return nullptr;
			}

			Actor->ConfigurePlaceholder(Shape, Size, Color);
			Actor->DiscoveryId = FName(DiscoveryId);
			Actor->Prompt = FText::FromString(Prompt);
			Actor->MessageTitle = FText::FromString(Title);
			Actor->MessageBody = FText::FromString(Body);
			if (DialogueId)
			{
				Actor->DialogueId = FName(DialogueId);
			}
			++PointsOfInterest;
			return Actor;
		}

		/** Collectable evidence. Bright yellow so it reads as an evidence marker in greybox. */
		void Evidence(const FVector& Base, const FVector& Size, const TCHAR* EvidenceId) const
		{
			AUOEvidenceActor* Actor = World->SpawnActor<AUOEvidenceActor>(AUOEvidenceActor::StaticClass(), FTransform(Base + Origin), SpawnParams());
			if (Actor)
			{
				Actor->ConfigurePlaceholder(EUOPlaceholderShape::Box, Size, ColEvidence);
				Actor->EvidenceId = FName(EvidenceId);
			}
		}

		/** Evidence that only exists while the given conditions pass. Optionally sets a discovery flag when collected. */
		void EvidenceWhen(const FVector& Base, const FVector& Size, const TCHAR* EvidenceId, const TArray<FUOStateCondition>& Conditions, const TCHAR* DiscoveryId = nullptr) const
		{
			AUOEvidenceActor* Actor = World->SpawnActor<AUOEvidenceActor>(AUOEvidenceActor::StaticClass(), FTransform(Base + Origin), SpawnParams());
			if (Actor)
			{
				Actor->ConfigurePlaceholder(EUOPlaceholderShape::Box, Size, ColEvidence);
				Actor->EvidenceId = FName(EvidenceId);
				if (DiscoveryId)
				{
					Actor->DiscoveryId = FName(DiscoveryId);
				}
				Actor->SetPresentWhen(Conditions);
			}
		}

		/** A character who is in the scene only while the conditions pass. Not counted as a point of interest. */
		void StoryCharacter(const FVector& Base, const FLinearColor& Color, const TCHAR* Prompt, const TCHAR* DialogueId, const TArray<FUOStateCondition>& Conditions, EUOPlaceholderShape Shape = EUOPlaceholderShape::Person, const FVector& Size = FVector::ZeroVector) const
		{
			AUOInteractableActor* Actor = World->SpawnActor<AUOInteractableActor>(AUOInteractableActor::StaticClass(), FTransform(Base + Origin), SpawnParams());
			if (Actor)
			{
				Actor->ConfigurePlaceholder(Shape, Size, Color);
				Actor->Prompt = FText::FromString(Prompt);
				Actor->DialogueId = FName(DialogueId);
				Actor->SetPresentWhen(Conditions);
			}
		}

		/** Floating name over a building. Yaw is the direction the text faces (0 = north, 90 = east). */
		void Sign(const FVector& Location, float FacingYaw, const TCHAR* Text, float Size = 110.0f) const
		{
			ATextRenderActor* SignActor = World->SpawnActor<ATextRenderActor>(
				ATextRenderActor::StaticClass(), FTransform(FRotator(0.0f, FacingYaw, 0.0f), Location), SpawnParams());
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

		void BuildSigns() const
		{
			// North is +X and east is +Y, matching the compass on the HUD.
			Sign(FVector(-60.0, 0.0, 520.0), 180.0f, TEXT("14TH PRECINCT"), 130.0f);
			Sign(FVector(4980.0, 1000.0, 420.0), 180.0f, TEXT("OLD FREIGHT DEPOT"));
			Sign(FVector(-1780.0, 0.0, 380.0), 0.0f, TEXT("LUCKY'S DINER"));
			Sign(FVector(-1780.0, -5400.0, 400.0), 0.0f, TEXT("CARVER STREET APARTMENTS"), 90.0f);
			Sign(FVector(-1975.0, -2600.0, 660.0), 0.0f, TEXT("HARBOR STREET WAREHOUSE"), 110.0f);
			Sign(FVector(1380.0, 2900.0, 420.0), 180.0f, TEXT("MORETTI CONSTRUCTION"));
			Sign(FVector(-560.0, 3850.0, 360.0), 180.0f, TEXT("CORNER SHOP"), 80.0f);
			Sign(FVector(80.0, 4400.0, 400.0), 180.0f, TEXT("POOL HALL"));
			Sign(FVector(80.0, 5500.0, 400.0), 180.0f, TEXT("VARELA CAPITAL"));
			Sign(FVector(1750.0, 3630.0, 300.0) + UOStorySites::DowntownOffset, -90.0f, TEXT("SUBSTATION"), 80.0f);
			Sign(FVector(2400.0, 4620.0, 400.0) + UOStorySites::DowntownOffset, 90.0f, TEXT("MERIDIAN CLUB"));
			Sign(FVector(2450.0, 4950.0, 520.0) + UOStorySites::DowntownOffset, -90.0f, TEXT("POLICE HEADQUARTERS"));
			Sign(FVector(4800.0, -2680.0, 400.0) + UOStorySites::IronportOffset, 90.0f, TEXT("THE ANCHOR"));
			Sign(FVector(4500.0, -1520.0, 340.0) + UOStorySites::IronportOffset, -90.0f, TEXT("HARBOR GATE"), 80.0f);
			Sign(FVector(5380.0, 2300.0, 400.0) + UOStorySites::IronportOffset, 180.0f, TEXT("MORETTI DEPOT"));
			Sign(FVector(4150.0, 600.0, 460.0) + UOStorySites::IronportOffset, 180.0f, TEXT("IRONPORT CONTAINER YARD"), 130.0f);
			Sign(FVector(-820.0, 4900.0, 520.0), 180.0f, TEXT("EAST BOROUGH"), 150.0f);
		}

		/** An armed hostile. Enemies sharing a group fight together; the cleared flag is set when all are down. */
		void Enemy(const FVector& Base, float Yaw, const TCHAR* Name, const TCHAR* Group, const TCHAR* ClearedDiscovery, const TCHAR* ActivateDiscovery = nullptr, const FLinearColor& Color = FLinearColor(0.35f, 0.08f, 0.08f)) const
		{
			AUOEnemyCharacter* Spawned = World->SpawnActor<AUOEnemyCharacter>(
				AUOEnemyCharacter::StaticClass(), FTransform(FRotator(0.0f, Yaw, 0.0f), Base + Origin + FVector(0.0, 0.0, 100.0)), SpawnParams());
			if (Spawned)
			{
				Spawned->DisplayName = FText::FromString(Name);
				Spawned->GroupId = FName(Group);
				Spawned->ClearedDiscovery = FName(ClearedDiscovery);
				if (ActivateDiscovery)
				{
					Spawned->ActivateDiscovery = FName(ActivateDiscovery);
				}
				Spawned->BodyColor = Color;
			}
		}

		/**
		 * A walled lot with armed men in it and something to find once they are dealt with.
		 * DoorSide: 0 = the south wall (low X), 2 = the west wall (low Y).
		 */
		void SideSite(float X0, float Y0, float X1, float Y1, int32 DoorSide, const FLinearColor& WallColor, const TCHAR* SignText,
			const TCHAR* Group, const TCHAR* ClearedDiscovery, const TCHAR* DoneDiscovery, const TCHAR* SearchDialogue,
			const TCHAR* EnemyName, const FLinearColor& EnemyColor)
		{
			const float MidX = (X0 + X1) * 0.5f;
			const float MidY = (Y0 + Y1) * 0.5f;
			const float Gap = 160.0f;

			Box(FVector(MidX, MidY, 2.5), FVector(X1 - X0, Y1 - Y0, 3.0), ColFloor);
			Wall(X1, Y0, X1, Y1, WallColor);
			Wall(X0, Y1, X1, Y1, WallColor);
			if (DoorSide == 0)
			{
				Wall(X0, Y0, X0, MidY - Gap, WallColor);
				Wall(X0, MidY + Gap, X0, Y1, WallColor);
				Wall(X0, Y0, X1, Y0, WallColor);
				Sign(FVector(X0 - 20.0f, MidY, 420.0f), 180.0f, SignText);
				Enemy(FVector(X0 - 450.0f, MidY + 250.0f, 0.0), 180.0f, EnemyName, Group, ClearedDiscovery, nullptr, EnemyColor);
			}
			else
			{
				Wall(X0, Y0, MidX - Gap, Y0, WallColor);
				Wall(MidX + Gap, Y0, X1, Y0, WallColor);
				Wall(X0, Y0, X0, Y1, WallColor);
				Sign(FVector(MidX, Y0 - 20.0f, 420.0f), -90.0f, SignText);
				Enemy(FVector(MidX + 250.0f, Y0 - 450.0f, 0.0), -90.0f, EnemyName, Group, ClearedDiscovery, nullptr, EnemyColor);
			}

			// Two inside, and something solid to shoot from behind.
			Prop(FVector(MidX - 150.0f, MidY - 100.0f, 0.0), FVector(240.0, 110.0, 125.0), ColFurniture);
			Enemy(FVector(MidX + 200.0f, MidY + 200.0f, 0.0), 180.0f, EnemyName, Group, ClearedDiscovery, nullptr, EnemyColor);
			Enemy(FVector(X1 - 250.0f, Y1 - 250.0f, 0.0), 180.0f, EnemyName, Group, ClearedDiscovery, nullptr, EnemyColor);

			StoryCharacter(FVector(X1 - 200.0f, Y0 + 220.0f, 0.0), ColAccent, TEXT("Search the place"), SearchDialogue,
				{ FUOStateCondition::Make(EUOConditionType::Discovery, ClearedDiscovery), FUOStateCondition::Make(EUOConditionType::NoDiscovery, DoneDiscovery) },
				EUOPlaceholderShape::Box, FVector(110.0, 80.0, 70.0));
		}

		/** A place where a cover identity is in use while the conditions pass. Blowing it sets the flag. */
		void CoverZone(const FVector& Center, float Radius, const TCHAR* Name, const TArray<FUOStateCondition>& ActiveWhen, const TCHAR* BlownDiscovery, const TCHAR* BlownText, const TCHAR* WireDiscovery) const
		{
			AUOCoverZone* Zone = World->SpawnActor<AUOCoverZone>(AUOCoverZone::StaticClass(), FTransform(Center + Origin), SpawnParams());
			if (Zone)
			{
				Zone->ZoneName = FText::FromString(Name);
				Zone->Radius = Radius;
				Zone->ActiveWhen = ActiveWhen;
				Zone->BlownDiscovery = FName(BlownDiscovery);
				Zone->BlownText = FText::FromString(BlownText);
				Zone->WireDiscovery = FName(WireDiscovery);
			}
		}

		void BuildCoverZones()
		{
			const auto Found = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::Discovery, Id); };
			const auto NotFound = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::NoDiscovery, Id); };

			// Ironport, while you are the buyer the Volkovs think you are: from taking the job to the meeting.
			Origin = UOStorySites::IronportOffset;
			CoverZone(FVector(5800.0, 0.0, 0.0), 3200.0f, TEXT("Ironport"),
				{ Found(TEXT("m07_started")), NotFound(TEXT("m08_meeting")) },
				TEXT("m08_cover_blown"),
				TEXT("Somebody on the dock has seen a police officer, not a buyer. The Volkovs will hear about it before you leave the yard."),
				TEXT("wire_ironport"));
			Origin = FVector::ZeroVector;

			// The Meridian Club, once you are past the door and until you are out again.
			Origin = UOStorySites::DowntownOffset;
			CoverZone(FVector(2400.0, 4200.0, 0.0), 750.0f, TEXT("Meridian Club"),
				{ Found(TEXT("m18_inside")), NotFound(TEXT("m18_resolved")) },
				TEXT("m18_burned"),
				TEXT("Every head at the table has turned. Get out of the club and get to your car."),
				TEXT("wire_meridian"));
			Origin = FVector::ZeroVector;
		}

		/** Stores: a room with a door, a counter, shelves and someone behind the till. */
		void BuildStores()
		{
			Origin = FVector::ZeroVector;
			const FLinearColor WallColor(0.46f, 0.4f, 0.3f);
			const FLinearColor ShelfColor(0.3f, 0.32f, 0.36f);
			const float Gap = 170.0f;

			for (const FUOStore& Store : UOStores::All())
			{
				const float X0 = static_cast<float>(Store.X0);
				const float Y0 = static_cast<float>(Store.Y0);
				const float X1 = static_cast<float>(Store.X1);
				const float Y1 = static_cast<float>(Store.Y1);
				const float MidX = (X0 + X1) * 0.5f;
				const float MidY = (Y0 + Y1) * 0.5f;

				Box(FVector(MidX, MidY, 2.5), FVector(X1 - X0, Y1 - Y0, 3.0), ColFloor);

				// Four walls, with a gap for the door in one of them and the name over it.
				if (Store.DoorSide == 0)
				{
					Wall(X0, Y0, X0, MidY - Gap, WallColor);
					Wall(X0, MidY + Gap, X0, Y1, WallColor);
					Sign(FVector(X0 - 20.0f, MidY, 420.0f), 180.0f, Store.Name, 70.0f);
				}
				else
				{
					Wall(X0, Y0, X0, Y1, WallColor);
				}
				if (Store.DoorSide == 1)
				{
					Wall(X1, Y0, X1, MidY - Gap, WallColor);
					Wall(X1, MidY + Gap, X1, Y1, WallColor);
					Sign(FVector(X1 + 20.0f, MidY, 420.0f), 0.0f, Store.Name, 70.0f);
				}
				else
				{
					Wall(X1, Y0, X1, Y1, WallColor);
				}
				if (Store.DoorSide == 2)
				{
					Wall(X0, Y0, MidX - Gap, Y0, WallColor);
					Wall(MidX + Gap, Y0, X1, Y0, WallColor);
					Sign(FVector(MidX, Y0 - 20.0f, 420.0f), -90.0f, Store.Name, 70.0f);
				}
				else
				{
					Wall(X0, Y0, X1, Y0, WallColor);
				}
				if (Store.DoorSide == 3)
				{
					Wall(X0, Y1, MidX - Gap, Y1, WallColor);
					Wall(MidX + Gap, Y1, X1, Y1, WallColor);
					Sign(FVector(MidX, Y1 + 20.0f, 420.0f), 90.0f, Store.Name, 70.0f);
				}
				else
				{
					Wall(X0, Y1, X1, Y1, WallColor);
				}

				// The counter against the back wall, with the clerk behind it, and two runs of shelving.
				const FVector2D Counter = Store.CounterSpot();
				const bool bDoorAlongX = Store.DoorSide < 2;
				Prop(FVector(Counter.X, Counter.Y, 0.0), bDoorAlongX ? FVector(70.0, 360.0, 105.0) : FVector(360.0, 70.0, 105.0), ColFurniture);
				if (bDoorAlongX)
				{
					Prop(FVector(MidX, Y0 + 170.0f, 0.0), FVector(330.0, 60.0, 170.0), ShelfColor);
					Prop(FVector(MidX, Y1 - 170.0f, 0.0), FVector(330.0, 60.0, 170.0), ShelfColor);
				}
				else
				{
					Prop(FVector(X0 + 170.0f, MidY, 0.0), FVector(60.0, 330.0, 170.0), ShelfColor);
					Prop(FVector(X1 - 170.0f, MidY, 0.0), FVector(60.0, 330.0, 170.0), ShelfColor);
				}

				// The clerk stands between the counter and the back wall.
				const FVector2D Behind = Counter + (Counter - Store.Middle()).GetSafeNormal() * 95.0;
				const FString DialogueId = FString::Printf(TEXT("store_%s"), Store.Id);
				const FString TalkPrompt = FString::Printf(TEXT("Talk to the %s"), *FString(Store.Clerk).ToLower());
				StoryCharacter(FVector(Behind.X, Behind.Y, 0.0), FLinearColor(0.5f, 0.5f, 0.3f), *TalkPrompt, *DialogueId, {});
			}
		}

		/** Things hidden around the city. Small, dark, and not on the compass. Each is gone once found. */
		void BuildStashes()
		{
			Origin = FVector::ZeroVector;
			for (const FUOStash& Stash : UOStashes::All())
			{
				const FString DialogueId = FString::Printf(TEXT("stash_%s"), Stash.Id);
				const FString FoundFlag = FString::Printf(TEXT("stash_%s_found"), Stash.Id);
				StoryCharacter(FVector(Stash.X, Stash.Y, 0.0), FLinearColor(0.09f, 0.08f, 0.07f), Stash.Prompt, *DialogueId,
					{ FUOStateCondition::Make(EUOConditionType::NoDiscovery, FName(*FoundFlag)) },
					EUOPlaceholderShape::Box, FVector(70.0, 50.0, 34.0));
			}
		}

		void BuildCombatSites()
		{
			const auto Found = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::Discovery, Id); };
			const auto NotFound = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::NoDiscovery, Id); };

			const FLinearColor ColDepot(0.3f, 0.26f, 0.22f);

			// ---- Side job: armed men at the old freight depot, on the empty ground north of the precinct.
			// Footprint X 5000..6400, Y 300..1700. The doorway faces south, toward the precinct.
			Box(FVector(5700.0, 1000.0, 2.5), FVector(1400.0, 1400.0, 3.0), ColFloor);
			Wall(5000.0f, 300.0f, 5000.0f, 850.0f, ColDepot);
			Wall(5000.0f, 1150.0f, 5000.0f, 1700.0f, ColDepot);
			Wall(6400.0f, 300.0f, 6400.0f, 1700.0f, ColDepot);
			Wall(5000.0f, 300.0f, 6400.0f, 300.0f, ColDepot);
			Wall(5000.0f, 1700.0f, 6400.0f, 1700.0f, ColDepot);
			// Things to stand behind, inside and out.
			Prop(FVector(5600.0, 700.0, 0.0), FVector(260.0, 120.0, 130.0), ColFurniture);
			Prop(FVector(5900.0, 1300.0, 0.0), FVector(120.0, 300.0, 130.0), ColFurniture);
			Prop(FVector(4300.0, 700.0, 0.0), FVector(120.0, 320.0, 130.0), ColMetal);
			Prop(FVector(4300.0, 1300.0, 0.0), FVector(120.0, 320.0, 130.0), ColMetal);
			Prop(FVector(3900.0, 1000.0, 0.0), FVector(300.0, 120.0, 130.0), ColMetal);

			Enemy(FVector(4750.0, 800.0, 0.0), 180.0f, TEXT("lookout"), TEXT("depot"), TEXT("side_depot_cleared"));
			Enemy(FVector(4750.0, 1250.0, 0.0), 180.0f, TEXT("lookout"), TEXT("depot"), TEXT("side_depot_cleared"));
			Enemy(FVector(5500.0, 1000.0, 0.0), 180.0f, TEXT("gunman"), TEXT("depot"), TEXT("side_depot_cleared"));
			Enemy(FVector(6100.0, 1400.0, 0.0), 180.0f, TEXT("gunman"), TEXT("depot"), TEXT("side_depot_cleared"));

			StoryCharacter(FVector(6200.0, 600.0, 0.0), ColAccent, TEXT("Search the depot"), TEXT("side_depot"),
				{ Found(TEXT("side_depot_cleared")), NotFound(TEXT("side_depot_done")) },
				EUOPlaceholderShape::Box, FVector(120.0, 90.0, 70.0));

			// The notice in reception that lists the open jobs.
			StoryCharacter(FVector(960.0, 700.0, 130.0), ColAccent, TEXT("Read the duty board"), TEXT("side_board"),
				{},
				EUOPlaceholderShape::Box, FVector(10.0, 160.0, 110.0));

			// ---- Side jobs out in the districts, each a short drive from the precinct.
			SideSite(-7600.0f, 300.0f, -6400.0f, 1500.0f, 2, FLinearColor(0.5f, 0.42f, 0.3f), TEXT("STARLITE MOTEL"),
				TEXT("motel"), TEXT("side_motel_cleared"), TEXT("side_motel_done"), TEXT("side_motel"), TEXT("burglar"), FLinearColor(0.12f, 0.12f, 0.14f));
			SideSite(9000.0f, -1400.0f, 10200.0f, -200.0f, 2, FLinearColor(0.28f, 0.3f, 0.32f), TEXT("NORTHSIDE AUTO"),
				TEXT("chopshop"), TEXT("side_chopshop_cleared"), TEXT("side_chopshop_done"), TEXT("side_chopshop"), TEXT("car thief"), FLinearColor(0.2f, 0.25f, 0.4f));
			SideSite(-300.0f, -11500.0f, 900.0f, -10300.0f, 0, FLinearColor(0.35f, 0.2f, 0.12f), TEXT("THE LAST CHANCE"),
				TEXT("bar"), TEXT("side_bar_cleared"), TEXT("side_bar_done"), TEXT("side_bar"), TEXT("gun runner"), FLinearColor(0.3f, 0.22f, 0.1f));
			SideSite(-300.0f, 9000.0f, 900.0f, 10200.0f, 0, FLinearColor(0.45f, 0.45f, 0.47f), TEXT("AVENUE PARKING"),
				TEXT("garage"), TEXT("side_garage_cleared"), TEXT("side_garage_done"), TEXT("side_garage"), TEXT("stripper crew"), FLinearColor(0.4f, 0.1f, 0.3f));

			// ---- Narcotics: the stash house off the dock road, on the empty ground between the factories and Chinatown.
			// It is there from the start. How the detective comes to raid it, and with what paper, is the case.
			SideSite(22000.0f, 10350.0f, 23200.0f, 11150.0f, 0, FLinearColor(0.3f, 0.28f, 0.26f), TEXT("UNIT 9 STORAGE"),
				TEXT("narc_house"), TEXT("narc_house_cleared"), TEXT("narc_house_done"), TEXT("narc_house"), TEXT("Iron Jackal"), FLinearColor(0.7f, 0.05f, 0.05f));

			// Wren, who has seen the van, waits at the back of the North End Grocery once Narcotics has named him.
			StoryCharacter(FVector(19150.0, 10600.0, 0.0), FLinearColor(0.35f, 0.38f, 0.2f), TEXT("Talk to Wren"), TEXT("narc_wren"),
				{ FUOStateCondition::Make(EUOConditionType::Discovery, TEXT("narc_intro_done")), FUOStateCondition::Make(EUOConditionType::NoDiscovery, TEXT("narc_wren_done")) });

			// ---- Mission 12: if Pike's request leaked, or you squeezed him, Deacon has men on the pool hall.
			Enemy(FVector(300.0, 4250.0, 0.0), 180.0f, TEXT("Kingsley gunman"), TEXT("m12_poolhall"), TEXT("m12_guards_down"), TEXT("m12_guards"));
			Enemy(FVector(650.0, 4550.0, 0.0), 180.0f, TEXT("Kingsley gunman"), TEXT("m12_poolhall"), TEXT("m12_guards_down"), TEXT("m12_guards"));

			// ---- Mission 24: if you hold the precinct yourself, they come across the street from both ends.
			// They start well away from where the detective wakes up after being shot, so a retry is not an ambush.
			const FLinearColor ColCityJacket(0.1f, 0.12f, 0.1f);
			Enemy(FVector(-1200.0, -1800.0, 0.0), 0.0f, TEXT("man in a city jacket"), TEXT("m24_siege"), TEXT("m24_siege_won"), TEXT("m24_siege_started"), ColCityJacket);
			Enemy(FVector(-1200.0, 1800.0, 0.0), 0.0f, TEXT("man in a city jacket"), TEXT("m24_siege"), TEXT("m24_siege_won"), TEXT("m24_siege_started"), ColCityJacket);
			Enemy(FVector(-1700.0, -1300.0, 0.0), 0.0f, TEXT("man in a city jacket"), TEXT("m24_siege"), TEXT("m24_siege_won"), TEXT("m24_siege_started"), ColCityJacket);
			Enemy(FVector(-1700.0, 1300.0, 0.0), 0.0f, TEXT("man in a city jacket"), TEXT("m24_siege"), TEXT("m24_siege_won"), TEXT("m24_siege_started"), ColCityJacket);
			StoryCharacter(FVector(300.0, 250.0, 0.0), ColAccent, TEXT("Check the records are still here"), TEXT("m24_precinct_after"),
				{ Found(TEXT("m24_siege_won")), NotFound(TEXT("m24_resolved")) },
				EUOPlaceholderShape::Box, FVector(60.0, 45.0, 40.0));

			// ---- Mission 10: if you called both crews in, three of them make for the gate you are standing at.
			Origin = UOStorySites::IronportOffset;
			Enemy(FVector(6200.0, -900.0, 0.0), 180.0f, TEXT("dock gunman"), TEXT("m10_gate"), TEXT("m10_gate_held"), TEXT("m10_arrest_called"), FLinearColor(0.3f, 0.3f, 0.12f));
			Enemy(FVector(6400.0, -1500.0, 0.0), 180.0f, TEXT("dock gunman"), TEXT("m10_gate"), TEXT("m10_gate_held"), TEXT("m10_arrest_called"), FLinearColor(0.3f, 0.3f, 0.12f));
			Enemy(FVector(6000.0, -300.0, 0.0), 180.0f, TEXT("dock gunman"), TEXT("m10_gate"), TEXT("m10_gate_held"), TEXT("m10_arrest_called"), FLinearColor(0.12f, 0.2f, 0.3f));
			StoryCharacter(FVector(4500.0, -1500.0, 0.0), ColAccent, TEXT("Wave the units through"), TEXT("m10_after"),
				{ Found(TEXT("m10_gate_held")), NotFound(TEXT("m10_aftermath")) },
				EUOPlaceholderShape::Box, FVector(40.0, 40.0, 120.0));
			Origin = FVector::ZeroVector;

			// ---- Mission 19: if you go after the grey car, it is waiting at the end of the street with two men in it.
			struct FGreyCarSite { const TCHAR* DeadFlag; const TCHAR* Group; FVector Car; FVector ShooterA; FVector ShooterB; };
			const FGreyCarSite GreyCarSites[] =
			{
				{ TEXT("lorraine_dead"), TEXT("m19_family"), FVector(-400.0, 6450.0, 0.0), FVector(-250.0, 6650.0, 0.0), FVector(-650.0, 6350.0, 0.0) },
				{ TEXT("kessler_dead"), TEXT("m19_witness"), FVector(-1100.0, -4200.0, 0.0), FVector(-900.0, -4050.0, 0.0), FVector(-1300.0, -4350.0, 0.0) },
				{ TEXT("mitchell_dead"), TEXT("m19_partner"), FVector(-1100.0, 1500.0, 0.0), FVector(-900.0, 1700.0, 0.0), FVector(-1300.0, 1350.0, 0.0) },
				{ TEXT("sergeant_dead"), TEXT("m19_sergeant"), FVector(-1100.0, -1500.0, 0.0), FVector(-900.0, -1700.0, 0.0), FVector(-1300.0, -1350.0, 0.0) }
			};
			for (const FGreyCarSite& Site : GreyCarSites)
			{
				Enemy(Site.ShooterA, 0.0f, TEXT("man from the grey car"), Site.Group, TEXT("m19_shooters_down"), Site.DeadFlag, FLinearColor(0.25f, 0.25f, 0.27f));
				Enemy(Site.ShooterB, 0.0f, TEXT("man from the grey car"), Site.Group, TEXT("m19_shooters_down"), Site.DeadFlag, FLinearColor(0.25f, 0.25f, 0.27f));
				StoryCharacter(Site.Car, FLinearColor(0.3f, 0.3f, 0.32f), TEXT("Search the grey car"), TEXT("m19_car"),
					{ Found(Site.DeadFlag), Found(TEXT("m19_shooters_down")), NotFound(TEXT("m19_aftermath")) },
					EUOPlaceholderShape::Box, FVector(420.0, 190.0, 130.0));
			}

			// ---- Mission 20: if you made the open call, three bodyguards come out of the club.
			Origin = UOStorySites::DowntownOffset;
			Enemy(FVector(2700.0, 4850.0, 0.0), 90.0f, TEXT("bodyguard"), TEXT("m20_guards"), TEXT("m20_guards_down"), TEXT("m20_partial_called"), FLinearColor(0.05f, 0.05f, 0.06f));
			Enemy(FVector(2500.0, 5050.0, 0.0), 90.0f, TEXT("bodyguard"), TEXT("m20_guards"), TEXT("m20_guards_down"), TEXT("m20_partial_called"), FLinearColor(0.05f, 0.05f, 0.06f));
			Enemy(FVector(2250.0, 4900.0, 0.0), 90.0f, TEXT("bodyguard"), TEXT("m20_guards"), TEXT("m20_guards_down"), TEXT("m20_partial_called"), FLinearColor(0.05f, 0.05f, 0.06f));
			StoryCharacter(FVector(2400.0, 4660.0, 0.0), ColAccent, TEXT("Secure the club"), TEXT("m20_after"),
				{ Found(TEXT("m20_guards_down")), Found(TEXT("m20_partial_called")), NotFound(TEXT("m20_aftermath")) },
				EUOPlaceholderShape::Box, FVector(40.0, 40.0, 120.0));
			Origin = FVector::ZeroVector;

			// ---- Mission 8: one of the Kingsley gunmen stays behind in the yard.
			Origin = UOStorySites::IronportOffset;
			Enemy(FVector(6950.0, -250.0, 0.0), 180.0f, TEXT("Kingsley gunman"), TEXT("m08_yard"), TEXT("m08_gunman_down"), TEXT("m08_escape_done"));
			Origin = FVector::ZeroVector;
		}

		void Door(const FVector& Base, const FVector& Size, const FVector& SlideOffset) const
		{
			AUODoor* DoorActor = World->SpawnActor<AUODoor>(AUODoor::StaticClass(), FTransform(Base + Origin), SpawnParams());
			if (DoorActor)
			{
				DoorActor->ConfigurePlaceholder(EUOPlaceholderShape::Box, Size, ColMetal);
				DoorActor->SlideOffset = SlideOffset;
			}
		}

		void BuildLighting() const
		{
			if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FTransform(FRotator(-48.0, 35.0, 0.0), FVector(0.0, 0.0, 3000.0)), SpawnParams()))
			{
				if (ULightComponent* Light = Sun->GetLightComponent())
				{
					Light->SetMobility(EComponentMobility::Movable);
					// A slightly warm sun, so grey buildings stop reading as blue.
					Light->SetLightColor(FLinearColor(1.0f, 0.95f, 0.86f));
				}
			}

			if (ASkyLight* Sky = World->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FTransform(FVector(0.0, 0.0, 3200.0)), SpawnParams()))
			{
				if (USkyLightComponent* SkyComponent = Sky->GetLightComponent())
				{
					SkyComponent->SetMobility(EComponentMobility::Movable);
					SkyComponent->bRealTimeCapture = true;
					// Less blue fill from the sky.
					// Raised from 0.55: the shaded side of everything, people included, was coming out black.
					SkyComponent->SetIntensity(0.95f);
					SkyComponent->MarkRenderStateDirty();
				}
			}

			World->SpawnActor<ASkyAtmosphere>(ASkyAtmosphere::StaticClass(), FTransform::Identity, SpawnParams());

			// The automatic exposure was running bright: roads looked pale grey and pavement white.
			// One map-wide adjustment pulls it down by a little over a stop.
			if (APostProcessVolume* Grade = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, SpawnParams()))
			{
				Grade->bUnbound = true;
				Grade->Settings.bOverride_AutoExposureBias = true;
				Grade->Settings.AutoExposureBias = -1.2f;
			}
		}

		void BuildExterior()
		{
			// Ground, with its top face at Z 0.
			Box(FVector(0.0, 0.0, -25.0), FVector(240000.0, 240000.0, 50.0), ColGround);

			// Plaza in front of the precinct and the east-west street beyond it.
			Box(FVector(-400.0, 0.0, 1.0), FVector(800.0, 3400.0, 2.0), ColSidewalk);
			Box(FVector(-1100.0, 0.0, 1.0), FVector(600.0, 12000.0, 2.0), ColAsphalt);
			Box(FVector(-1500.0, 0.0, 1.0), FVector(200.0, 12000.0, 2.0), ColSidewalk);

			// Centre line dashes.
			for (int32 Index = -9; Index <= 9; ++Index)
			{
				Box(FVector(-1100.0, Index * 600.0, 2.5), FVector(12.0, 240.0, 1.0), ColAccent);
			}

			// Parked patrol car placeholder.
			Prop(FVector(-650.0, 700.0, 0.0), FVector(200.0, 460.0, 90.0), ColPolice);
			Box(FVector(-650.0, 720.0, 120.0), FVector(180.0, 240.0, 60.0), FLinearColor(0.85f, 0.85f, 0.88f));
			Box(FVector(-650.0, 720.0, 158.0), FVector(120.0, 30.0, 16.0), FLinearColor(0.8f, 0.05f, 0.05f));

			// Civilian car on the far kerb.
			Prop(FVector(-1300.0, -900.0, 0.0), FVector(200.0, 440.0, 85.0), ColCivilian);
			Box(FVector(-1300.0, -900.0, 112.0), FVector(180.0, 230.0, 55.0), FLinearColor(0.2f, 0.2f, 0.22f));

			// Warehouse shell south-west of the street. Loading door faces north.
			const float WX0 = -4200.0f;
			const float WX1 = -2000.0f;
			const float WY0 = -3600.0f;
			const float WY1 = -1600.0f;
			const float WH = 600.0f;
			Box(FVector((WX0 + WX1) * 0.5f, (WY0 + WY1) * 0.5f, 1.5f), FVector(WX1 - WX0, WY1 - WY0, 3.0f), ColFloor);
			Wall(WX0, WY0, WX0, WY1, ColWarehouse, WH);
			Wall(WX0, WY0, WX1, WY0, ColWarehouse, WH);
			Wall(WX0, WY1, WX1, WY1, ColWarehouse, WH);
			Wall(WX1, WY0, WX1, -2900.0f, ColWarehouse, WH);
			Wall(WX1, -2300.0f, WX1, WY1, ColWarehouse, WH);

			// Crates.
			Prop(FVector(-3600.0, -3200.0, 0.0), FVector(200.0, 200.0, 200.0), ColFurniture);
			Prop(FVector(-3600.0, -2950.0, 0.0), FVector(200.0, 200.0, 200.0), ColFurniture);
			Prop(FVector(-3380.0, -3200.0, 0.0), FVector(200.0, 200.0, 120.0), ColFurniture);
			Prop(FVector(-2600.0, -2000.0, 0.0), FVector(300.0, 200.0, 160.0), ColFurniture);
			Prop(FVector(-3900.0, -2000.0, 0.0), FVector(160.0, 500.0, 260.0), ColMetal);

			PointOfInterest(
				FVector(-3000.0, -2600.0, 0.0), EUOPlaceholderShape::Box, FVector(120.0, 120.0, 90.0), ColAccent,
				TEXT("warehouse_dock"),
				TEXT("Inspect shipping crate"),
				TEXT("HARBOR STREET WAREHOUSE"),
				TEXT("Shipping labels for a Moretti-linked freight company. Whatever was on these pallets left in a hurry."));

			// Harbor Street robbery scene. Ids match Content/Data/Cases/harbor_street_robbery.json.
			Evidence(FVector(-2600.0, -2000.0, 160.0), FVector(45.0, 32.0, 6.0), TEXT("ev_shipping_manifest"));
			Evidence(FVector(-2080.0, -2850.0, 0.0), FVector(22.0, 16.0, 10.0), TEXT("ev_cut_padlock"));
			Evidence(FVector(-3300.0, -2850.0, 0.0), FVector(14.0, 14.0, 14.0), TEXT("ev_shell_casing"));
			Evidence(FVector(-1800.0, -2600.0, 2.0), FVector(120.0, 220.0, 3.0), TEXT("ev_tire_tracks"));

			AUOInteractableActor* Guard = PointOfInterest(
				FVector(-1880.0, -2150.0, 0.0), EUOPlaceholderShape::Person, FVector::ZeroVector, ColMetal,
				TEXT("warehouse_guard"),
				TEXT("Talk to the night guard"),
				TEXT("NIGHT GUARD"),
				TEXT("I already told the uniforms. I didn't see much."),
				TEXT("warehouse_guard"));
			if (Guard)
			{
				Guard->SetPresentWhen({ FUOStateCondition::Make(EUOConditionType::MissionNotComplete, TEXT("M02")) });
			}

			// Residential row east of the plaza, south of the street.
			for (int32 Index = 0; Index < 3; ++Index)
			{
				const float HouseY = 1900.0f + Index * 1100.0f;
				Prop(FVector(-2600.0, HouseY, 0.0), FVector(900.0, 800.0, 320.0), ColHouse);
				Box(FVector(-2600.0, HouseY, 350.0), FVector(980.0, 880.0, 60.0), ColRoof);
				Prop(FVector(-2120.0, HouseY, 0.0), FVector(60.0, 120.0, 210.0), ColFurniture);
			}

			PointOfInterest(
				FVector(-1850.0, 1900.0, 0.0), EUOPlaceholderShape::Person, FVector::ZeroVector, ColCivilian,
				TEXT("resident"),
				TEXT("Talk to resident"),
				TEXT("RESIDENT"),
				TEXT("You the new detective? Folks around here stopped calling the 14th a long time ago. Maybe you can change that."),
				TEXT("resident_intro"));

			// The box truck from the warehouse job, dumped behind the row houses.
			Prop(FVector(-3450.0, 2450.0, 0.0), FVector(620.0, 240.0, 60.0), ColAsphalt);
			Box(FVector(-3520.0, 2450.0, 190.0), FVector(440.0, 236.0, 260.0), FLinearColor(0.75f, 0.75f, 0.72f));
			Box(FVector(-3210.0, 2450.0, 140.0), FVector(140.0, 220.0, 160.0), FLinearColor(0.2f, 0.25f, 0.3f));

			// The driver. He appears once Reed has been briefed, and runs east behind the houses.
			if (AUOSuspectCharacter* Driver = World->SpawnActor<AUOSuspectCharacter>(
				AUOSuspectCharacter::StaticClass(),
				FTransform(FRotator(0.0, 90.0, 0.0), FVector(-3250.0, 2750.0, 100.0)),
				SpawnParams()))
			{
				Driver->DisplayName = FText::FromString(TEXT("the driver"));
				Driver->ActivateDiscovery = TEXT("m02_reported");
				Driver->CaughtDiscovery = TEXT("m02_suspect_caught");
				Driver->EscapedDiscovery = TEXT("m02_suspect_escaped");
				Driver->ResolvedDiscovery = TEXT("m02_suspect_resolved");
				Driver->CaughtDialogueId = TEXT("m02_driver");
				Driver->FleeWaypoints.Add(FVector(-3400.0, 3600.0, 0.0));
				Driver->FleeWaypoints.Add(FVector(-3400.0, 4950.0, 0.0));
				Driver->FleeWaypoints.Add(FVector(-1750.0, 5350.0, 0.0));
				Driver->FleeWaypoints.Add(FVector(-1150.0, 6600.0, 0.0));
			}
		}

		void BuildChapterOneLocations()
		{
			const auto Found = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::Discovery, Id); };
			const auto NotFound = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::NoDiscovery, Id); };
			const auto Done = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::MissionComplete, Id); };
			const auto NotDone = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::MissionNotComplete, Id); };

			const FLinearColor ColBrick(0.35f, 0.16f, 0.12f);
			const FLinearColor ColDiner(0.55f, 0.12f, 0.12f);
			const FLinearColor ColOffice(0.5f, 0.52f, 0.48f);
			const FLinearColor ColSuit(0.08f, 0.08f, 0.1f);

			// ---- Mission 3: Carver Street apartment, west along the street past the warehouse.
			// Footprint X -3000..-1800, Y -6000..-4800. Door on the street side.
			Box(FVector(-2400.0, -5400.0, 1.5), FVector(1200.0, 1200.0, 3.0), ColFloor);
			Wall(-1800.0f, -6000.0f, -1800.0f, -5500.0f, ColBrick);
			Wall(-1800.0f, -5300.0f, -1800.0f, -4800.0f, ColBrick);
			Wall(-3000.0f, -6000.0f, -3000.0f, -4800.0f, ColBrick);
			Wall(-3000.0f, -6000.0f, -1800.0f, -6000.0f, ColBrick);
			Wall(-3000.0f, -4800.0f, -1800.0f, -4800.0f, ColBrick);
			Wall(-2400.0f, -6000.0f, -2400.0f, -5100.0f, ColInnerWall);
			Wall(-2400.0f, -4900.0f, -2400.0f, -4800.0f, ColInnerWall);
			Prop(FVector(-2100.0, -5750.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);
			Prop(FVector(-2850.0, -5850.0, 0.0), FVector(200.0, 90.0, 45.0), ColCivilian);

			const TArray<FUOStateCondition> DuringM03 = { Done(TEXT("M02")), Found(TEXT("m03_started")), NotDone(TEXT("M03")) };
			EvidenceWhen(FVector(-2100.0, -5750.0, 75.0), FVector(30.0, 22.0, 4.0), TEXT("ev_threat_note"), DuringM03);
			EvidenceWhen(FVector(-2850.0, -5850.0, 45.0), FVector(16.0, 10.0, 6.0), TEXT("ev_burner_phone"), DuringM03);

			// The witness hides in the back room until the player has spoken to him.
			StoryCharacter(FVector(-2750.0, -5200.0, 0.0), ColMetal, TEXT("Talk to Walt Kessler"), TEXT("m03_witness"),
				{ Done(TEXT("M02")), Found(TEXT("m03_started")), NotFound(TEXT("m03_ambush")) });

			// The man watching the building. He comes after the player once the ambush starts.
			if (AUOSuspectCharacter* Enforcer = World->SpawnActor<AUOSuspectCharacter>(
				AUOSuspectCharacter::StaticClass(),
				FTransform(FRotator(0.0, 90.0, 0.0), FVector(-2000.0, -6500.0, 100.0)),
				SpawnParams()))
			{
				Enforcer->bHuntsPlayer = true;
				Enforcer->DisplayName = FText::FromString(TEXT("A Moretti enforcer"));
				Enforcer->ActivateDiscovery = TEXT("m03_ambush");
				Enforcer->CaughtDiscovery = TEXT("m03_ambush_caught");
				Enforcer->ResolvedDiscovery = TEXT("m03_escape_done");
				Enforcer->NoticeDistance = 20000.0f;
				Enforcer->CatchDistance = 140.0f;
				Enforcer->FleeSpeed = 600.0f;
				Enforcer->AlertTitle = FText::FromString(TEXT("THEY WERE WATCHING THE BUILDING"));
				Enforcer->AlertBody = FText::FromString(TEXT("A Moretti enforcer is coming for you. Sprint for the precinct and get to the front desk."));
				Enforcer->HunterCaughtTitle = FText::FromString(TEXT("THEY CAUGHT UP WITH YOU"));
				Enforcer->HunterCaughtBody = FText::FromString(TEXT("He gets a few hard hits in before a patrol car scares him off. Anyone with you was not so lucky."));
			}

			// ---- Mission 4: Moretti Construction Supply, east of the precinct.
			// Office footprint X 1400..2200, Y 2400..3400. Door faces the street.
			Box(FVector(1200.0, 3400.0, 1.0), FVector(2000.0, 2000.0, 2.0), ColSidewalk);
			Box(FVector(1800.0, 2900.0, 2.5), FVector(800.0, 1000.0, 3.0), ColFloor);
			Wall(1400.0f, 2400.0f, 1400.0f, 2800.0f, ColOffice);
			Wall(1400.0f, 3000.0f, 1400.0f, 3400.0f, ColOffice);
			Wall(2200.0f, 2400.0f, 2200.0f, 3400.0f, ColOffice);
			Wall(1400.0f, 2400.0f, 2200.0f, 2400.0f, ColOffice);
			Wall(1400.0f, 3400.0f, 2200.0f, 3400.0f, ColOffice);
			Box(FVector(1380.0, 2900.0, 400.0), FVector(40.0, 700.0, 100.0), ColAccent);
			Prop(FVector(1800.0, 3150.0, 0.0), FVector(100.0, 200.0, 75.0), ColFurniture);
			Prop(FVector(2100.0, 2520.0, 0.0), FVector(90.0, 120.0, 60.0), ColMetal);
			Prop(FVector(600.0, 3900.0, 0.0), FVector(300.0, 300.0, 140.0), ColFurniture);
			Prop(FVector(950.0, 4050.0, 0.0), FVector(300.0, 300.0, 220.0), ColFurniture);
			Prop(FVector(500.0, 2700.0, 0.0), FVector(240.0, 120.0, 90.0), ColCivilian);

			const TArray<FUOStateCondition> DuringM04 = { Done(TEXT("M03")), Found(TEXT("m04_started")), NotDone(TEXT("M04")) };
			EvidenceWhen(FVector(1800.0, 3150.0, 75.0), FVector(34.0, 26.0, 5.0), TEXT("ev_delivery_log"), DuringM04, TEXT("m04_has_proof"));
			EvidenceWhen(FVector(2100.0, 2520.0, 60.0), FVector(40.0, 30.0, 20.0), TEXT("ev_permit_filings"), DuringM04);
			StoryCharacter(FVector(900.0, 3000.0, 0.0), ColSuit, TEXT("Talk to Anthony Moretti"), TEXT("m04_moretti"), DuringM04);
			StoryCharacter(FVector(1950.0, 2750.0, 0.0), ColCivilian, TEXT("Talk to Dana Whitlock"), TEXT("m04_bookkeeper"), DuringM04);

			// ---- Mission 5: Lucky's Diner, across the street from the precinct.
			// Footprint X -2600..-1800, Y -500..500. Door faces the street.
			Box(FVector(-2200.0, 0.0, 1.5), FVector(800.0, 1000.0, 3.0), ColFloor);
			Wall(-1800.0f, -500.0f, -1800.0f, -100.0f, ColDiner);
			Wall(-1800.0f, 100.0f, -1800.0f, 500.0f, ColDiner);
			Wall(-2600.0f, -500.0f, -2600.0f, 500.0f, ColDiner);
			Wall(-2600.0f, -500.0f, -1800.0f, -500.0f, ColDiner);
			Wall(-2600.0f, 500.0f, -1800.0f, 500.0f, ColDiner);
			Prop(FVector(-2450.0, -150.0, 0.0), FVector(90.0, 500.0, 105.0), ColMetal);
			Prop(FVector(-2150.0, 330.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);

			StoryCharacter(FVector(-2300.0, 330.0, 0.0), ColWarehouse, TEXT("Talk to Eddie Russo"), TEXT("m05_eddie"),
				{ Done(TEXT("M04")), Found(TEXT("m05_started")), NotFound(TEXT("m05_decided")) });

			// The call that ends the chapter comes in on a bullpen desk phone.
			StoryCharacter(FVector(1700.0, -200.0, 75.0), ColAccent, TEXT("Answer the phone"), TEXT("m05_unknown_caller"),
				{ Found(TEXT("m05_decided")), NotFound(TEXT("m05_call")) },
				EUOPlaceholderShape::Box, FVector(22.0, 22.0, 12.0));
		}

		void BuildIronport()
		{
			const auto Found = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::Discovery, Id); };
			const auto NotFound = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::NoDiscovery, Id); };
			const auto Done = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::MissionComplete, Id); };
			const auto NotDone = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::MissionNotComplete, Id); };
			const auto Chose = [](const TCHAR* Decision, const TCHAR* Choice) { return FUOStateCondition::Make(EUOConditionType::Decision, Decision, Choice); };
			const auto Has = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::Evidence, Id); };

			const FLinearColor ColDock(0.12f, 0.13f, 0.15f);
			const FLinearColor ColContainerA(0.1f, 0.25f, 0.45f);
			const FLinearColor ColContainerB(0.5f, 0.2f, 0.1f);
			const FLinearColor ColBar(0.1f, 0.2f, 0.18f);
			const FLinearColor ColShed(0.4f, 0.36f, 0.3f);
			const FLinearColor ColCoat(0.15f, 0.15f, 0.2f);

			// The port road runs north from the main street, along the west side of the precinct,
			// and on to the docks. The Ironport site itself is set down at the North Docks.
			Box(FVector(3300.0, -2100.0, 1.0), FVector(8200.0, 500.0, 2.0), ColAsphalt);
			Origin = UOStorySites::IronportOffset;

			// The docks: X 4200..7400, north of the precinct.
			Box(FVector(5800.0, 600.0, 1.0), FVector(3200.0, 5000.0, 2.0), ColDock);

			// Container yard.
			const FVector ContainerSize(600.0, 240.0, 260.0);
			Prop(FVector(5700.0, -600.0, 0.0), ContainerSize, ColContainerA);
			Prop(FVector(6500.0, -600.0, 0.0), ContainerSize, ColContainerB);
			Prop(FVector(5700.0, 200.0, 0.0), ContainerSize, ColContainerB);
			Prop(FVector(6500.0, 200.0, 0.0), ContainerSize, ColContainerA);
			Prop(FVector(5700.0, 1000.0, 0.0), ContainerSize, ColContainerA);
			Prop(FVector(6500.0, 1000.0, 0.0), ContainerSize, ColContainerB);
			Prop(FVector(6900.0, 1900.0, 0.0), ContainerSize, ColContainerB);
			Prop(FVector(5000.0, 300.0, 0.0), FVector(120.0, 120.0, 60.0), ColFurniture);

			// Harbor gate hut, at the yard entrance beside the road.
			Prop(FVector(4500.0, -1250.0, 0.0), FVector(400.0, 500.0, 260.0), ColMetal);

			// The Anchor, a bar west of the road. Footprint X 4400..5200, Y -3600..-2700. Door faces the road.
			Box(FVector(4800.0, -3150.0, 2.5), FVector(800.0, 900.0, 3.0), ColFloor);
			Wall(4400.0f, -2700.0f, 4700.0f, -2700.0f, ColBar);
			Wall(4900.0f, -2700.0f, 5200.0f, -2700.0f, ColBar);
			Wall(4400.0f, -3600.0f, 5200.0f, -3600.0f, ColBar);
			Wall(4400.0f, -3600.0f, 4400.0f, -2700.0f, ColBar);
			Wall(5200.0f, -3600.0f, 5200.0f, -2700.0f, ColBar);
			Prop(FVector(5050.0, -3200.0, 0.0), FVector(90.0, 500.0, 105.0), ColFurniture);
			Prop(FVector(4500.0, -3480.0, 0.0), FVector(120.0, 90.0, 180.0), ColMetal);

			// Brenner's shed, the Moretti depot. Footprint X 5400..6200, Y 1900..2700. Door faces south.
			Box(FVector(5800.0, 2300.0, 2.5), FVector(800.0, 800.0, 3.0), ColFloor);
			Wall(5400.0f, 1900.0f, 5400.0f, 2200.0f, ColShed);
			Wall(5400.0f, 2400.0f, 5400.0f, 2700.0f, ColShed);
			Wall(6200.0f, 1900.0f, 6200.0f, 2700.0f, ColShed);
			Wall(5400.0f, 1900.0f, 6200.0f, 1900.0f, ColShed);
			Wall(5400.0f, 2700.0f, 6200.0f, 2700.0f, ColShed);

			// ---- Mission 6: Ironport
			const TArray<FUOStateCondition> DuringM06 = { Done(TEXT("M05")), Found(TEXT("m06_started")), NotDone(TEXT("M06")) };
			EvidenceWhen(FVector(5700.0, -790.0, 0.0), FVector(26.0, 20.0, 12.0), TEXT("ev_volkov_seal"), DuringM06);
			EvidenceWhen(FVector(6500.0, 10.0, 0.0), FVector(60.0, 40.0, 30.0), TEXT("ev_moretti_pallets"), DuringM06);
			EvidenceWhen(FVector(5000.0, 300.0, 60.0), FVector(36.0, 28.0, 6.0), TEXT("ev_port_ledger"), DuringM06);
			StoryCharacter(FVector(5050.0, 520.0, 0.0), ColWarehouse, TEXT("Talk to the dock foreman"), TEXT("m06_foreman"), DuringM06);

			// ---- Mission 7: Pavel Orlov at The Anchor
			StoryCharacter(FVector(4800.0, -3200.0, 0.0), ColCoat, TEXT("Talk to Pavel Orlov"), TEXT("m07_orlov"),
				{ Done(TEXT("M06")), Found(TEXT("m07_started")), NotFound(TEXT("m07_invited")) });

			// ---- Mission 8: the meeting at the far end of the yard
			StoryCharacter(FVector(7200.0, -600.0, 0.0), ColCoat, TEXT("Approach Orlov's man"), TEXT("m08_lookout"),
				{ Done(TEXT("M07")), NotFound(TEXT("m08_meeting")) });
			StoryCharacter(FVector(4500.0, -940.0, 0.0), ColPolice, TEXT("Get behind the gate guard"), TEXT("m08_gate"),
				{ Found(TEXT("m08_ambush")), NotFound(TEXT("m08_escape_done")) });
			EvidenceWhen(FVector(7200.0, -420.0, 0.0), FVector(16.0, 10.0, 6.0), TEXT("ev_dropped_phone"),
				{ Found(TEXT("m08_escape_done")), NotDone(TEXT("M08")) });

			if (AUOSuspectCharacter* Gunman = World->SpawnActor<AUOSuspectCharacter>(
				AUOSuspectCharacter::StaticClass(),
				FTransform(FRotator(0.0, 180.0, 0.0), FVector(7300.0, 1400.0, 100.0) + Origin),
				SpawnParams()))
			{
				Gunman->bHuntsPlayer = true;
				Gunman->DisplayName = FText::FromString(TEXT("A Kingsley Crew gunman"));
				Gunman->ActivateDiscovery = TEXT("m08_ambush");
				Gunman->CaughtDiscovery = TEXT("m08_caught");
				Gunman->ResolvedDiscovery = TEXT("m08_escape_done");
				Gunman->NoticeDistance = 20000.0f;
				Gunman->CatchDistance = 140.0f;
				Gunman->FleeSpeed = 610.0f;
				Gunman->AlertTitle = FText::FromString(TEXT("IT'S A SETUP"));
				Gunman->AlertBody = FText::FromString(TEXT("The Kingsley Crew has crashed the meeting. Sprint back through the yard to the harbor gate."));
				Gunman->HunterCaughtTitle = FText::FromString(TEXT("THEY RAN YOU DOWN"));
				Gunman->HunterCaughtBody = FText::FromString(TEXT("You are thrown against a container and left there as a message. Port security finds you an hour later."));
			}

			// ---- Mission 9: Detective Alvarez
			Prop(FVector(6900.0, -2620.0, 0.0), FVector(200.0, 440.0, 85.0), ColCivilian);
			StoryCharacter(FVector(6760.0, -2620.0, 0.0), ColAccent, TEXT("Search Alvarez's car"), TEXT("m09_car"),
				{ Done(TEXT("M08")), Found(TEXT("m09_started")), NotFound(TEXT("m09_car_searched")) },
				EUOPlaceholderShape::Box, FVector(40.0, 120.0, 90.0));
			StoryCharacter(FVector(6900.0, 1650.0, 0.0), ColPolice, TEXT("Cut Alvarez loose"), TEXT("m09_alvarez"),
				{ Chose(TEXT("M09_Priority"), TEXT("Rescue")), NotFound(TEXT("m09_resolved")) });
			StoryCharacter(FVector(6900.0, 1700.0, 0.0), ColAccent, TEXT("Open container 7"), TEXT("m09_container"),
				{ Chose(TEXT("M09_Priority"), TEXT("EvidenceFirst")), Has(TEXT("ev_alvarez_file")), NotFound(TEXT("m09_resolved")) },
				EUOPlaceholderShape::Box, FVector(40.0, 40.0, 120.0));
			EvidenceWhen(FVector(4500.0, -3380.0, 0.0), FVector(30.0, 24.0, 8.0), TEXT("ev_alvarez_file"),
				{ Chose(TEXT("M09_Priority"), TEXT("EvidenceFirst")), NotDone(TEXT("M09")) });

			// ---- Mission 10: both sides, and the phone at the gate
			const TArray<FUOStateCondition> DuringM10 = { Done(TEXT("M09")), Found(TEXT("m10_started")), NotDone(TEXT("M10")) };
			StoryCharacter(FVector(5900.0, 2300.0, 0.0), ColWarehouse, TEXT("Talk to Sal Brenner"), TEXT("m10_brenner"), DuringM10);
			StoryCharacter(FVector(4800.0, -3200.0, 0.0), ColCoat, TEXT("Talk to Pavel Orlov"), TEXT("m10_orlov"), DuringM10);
			StoryCharacter(FVector(4270.0, -1250.0, 90.0), ColAccent, TEXT("Use the gate phone"), TEXT("m10_decision"), DuringM10,
				EUOPlaceholderShape::Box, FVector(20.0, 30.0, 40.0));
		
			Origin = FVector::ZeroVector;
		}

		void BuildChapterThree()
		{
			const auto Found = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::Discovery, Id); };
			const auto NotFound = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::NoDiscovery, Id); };
			const auto Done = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::MissionComplete, Id); };
			const auto NotDone = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::MissionNotComplete, Id); };
			const auto Chose = [](const TCHAR* Decision, const TCHAR* Choice) { return FUOStateCondition::Make(EUOConditionType::Decision, Decision, Choice); };

			const FLinearColor ColPoolHall(0.28f, 0.12f, 0.14f);
			const FLinearColor ColFelt(0.05f, 0.3f, 0.16f);
			const FLinearColor ColGlass(0.35f, 0.5f, 0.58f);
			const FLinearColor ColSuitDark(0.08f, 0.08f, 0.1f);
			const FLinearColor ColShop(0.5f, 0.42f, 0.2f);

			// ---- The task force floor gains three people in Chapter 3.
			StoryCharacter(FVector(1250.0, -320.0, 0.0), ColPolice, TEXT("Talk to Lieutenant Hale"), TEXT("lt_hale"),
				{ Done(TEXT("M10")), NotFound(TEXT("hale_gone")) });
			StoryCharacter(FVector(2560.0, 200.0, 0.0), ColCivilian, TEXT("Talk to Detective Brooks"), TEXT("det_brooks"),
				{ Done(TEXT("M10")), NotFound(TEXT("brooks_gone")) });
			StoryCharacter(FVector(2660.0, 1000.0, 0.0), ColSuitDark, TEXT("Talk to Inspector Calloway"), TEXT("ia_calloway"),
				{ Found(TEXT("m13_started")), NotFound(TEXT("calloway_gone")) });

			// ---- Mission 13: the evidence room sign-out sheet, on the back shelf.
			EvidenceWhen(FVector(1750.0, 1290.0, 110.0), FVector(26.0, 6.0, 34.0), TEXT("ev_signout_sheet"),
				{ Chose(TEXT("M13_IA"), TEXT("Assist")), NotDone(TEXT("M13")) }, TEXT("m13_resolved"));
			StoryCharacter(FVector(1250.0, 1290.0, 110.0), ColAccent, TEXT("Look at the sign-out sheet"), TEXT("m13_locker"),
				{ Chose(TEXT("M13_IA"), TEXT("Deny")), NotFound(TEXT("m13_resolved")) },
				EUOPlaceholderShape::Box, FVector(26.0, 6.0, 34.0));

			// ---- Mission 15: the note, and the paper trail around the precinct.
			StoryCharacter(FVector(1700.0, -170.0, 78.0), ColAccent, TEXT("Read the note on your desk"), TEXT("m15_note"),
				{ Done(TEXT("M14")), NotFound(TEXT("m15_started")) },
				EUOPlaceholderShape::Box, FVector(22.0, 16.0, 3.0));
			const TArray<FUOStateCondition> LeakIsHale = { Found(TEXT("m15_culprit_hale")), NotDone(TEXT("M15")) };
			const TArray<FUOStateCondition> LeakIsBrooks = { Found(TEXT("m15_culprit_brooks")), NotDone(TEXT("M15")) };
			EvidenceWhen(FVector(2500.0, -1000.0, 74.0), FVector(30.0, 22.0, 3.0), TEXT("ev_duty_roster"),
				{ Found(TEXT("m15_started")), NotDone(TEXT("M15")) });
			EvidenceWhen(FVector(1500.0, 1000.0, 100.0), FVector(30.0, 22.0, 3.0), TEXT("ev_terminal_log_hale"), LeakIsHale, TEXT("m15_has_log"));
			EvidenceWhen(FVector(1500.0, 1000.0, 100.0), FVector(30.0, 22.0, 3.0), TEXT("ev_terminal_log_brooks"), LeakIsBrooks, TEXT("m15_has_log"));
			EvidenceWhen(FVector(2400.0, 220.0, 75.0), FVector(20.0, 10.0, 3.0), TEXT("ev_bank_slip_hale"), LeakIsHale, TEXT("m15_has_slip"));
			EvidenceWhen(FVector(2400.0, 220.0, 75.0), FVector(20.0, 10.0, 3.0), TEXT("ev_bank_slip_brooks"), LeakIsBrooks, TEXT("m15_has_slip"));

			// ---- East Borough: north-east along the street, past the Moretti office.
			// Pavement between the street and the buildings.
			Box(FVector(-350.0, 4900.0, 1.5), FVector(900.0, 2400.0, 3.0), ColSidewalk);

			// Grace Tully's corner shop: a kiosk on the pavement.
			Prop(FVector(-350.0, 3850.0, 0.0), FVector(360.0, 300.0, 260.0), ColShop);
			Box(FVector(-350.0, 3850.0, 280.0), FVector(420.0, 360.0, 40.0), ColRoof);

			// Pool hall. Footprint X 100..1100, Y 3900..4900. Door on the street side.
			Box(FVector(600.0, 4400.0, 2.5), FVector(1000.0, 1000.0, 3.0), ColFloor);
			Wall(100.0f, 3900.0f, 100.0f, 4300.0f, ColPoolHall);
			Wall(100.0f, 4500.0f, 100.0f, 4900.0f, ColPoolHall);
			Wall(1100.0f, 3900.0f, 1100.0f, 4900.0f, ColPoolHall);
			Wall(100.0f, 3900.0f, 1100.0f, 3900.0f, ColPoolHall);
			Wall(100.0f, 4900.0f, 1100.0f, 4900.0f, ColPoolHall);
			// Count room at the back, behind the far table. Doorway at the south end.
			Wall(820.0f, 4150.0f, 820.0f, 4900.0f, ColPoolHall);
			Prop(FVector(450.0, 4150.0, 0.0), FVector(260.0, 140.0, 80.0), ColFelt);
			Prop(FVector(450.0, 4650.0, 0.0), FVector(260.0, 140.0, 80.0), ColFelt);
			Prop(FVector(1000.0, 4780.0, 0.0), FVector(90.0, 90.0, 110.0), ColMetal);

			// Varela Capital Partners. Footprint X 100..1300, Y 5100..5900. Glass front, door on the street side.
			Box(FVector(700.0, 5500.0, 2.5), FVector(1200.0, 800.0, 3.0), ColFloor);
			Wall(100.0f, 5100.0f, 100.0f, 5400.0f, ColGlass);
			Wall(100.0f, 5600.0f, 100.0f, 5900.0f, ColGlass);
			Wall(1300.0f, 5100.0f, 1300.0f, 5900.0f, ColInnerWall);
			Wall(100.0f, 5100.0f, 1300.0f, 5100.0f, ColInnerWall);
			Wall(100.0f, 5900.0f, 1300.0f, 5900.0f, ColInnerWall);
			Prop(FVector(900.0, 5300.0, 0.0), FVector(100.0, 220.0, 78.0), ColFurniture);
			Prop(FVector(500.0, 5750.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);
			Prop(FVector(1220.0, 5700.0, 0.0), FVector(70.0, 200.0, 200.0), ColMetal);

			// Street camera pole between the two buildings.
			Prop(FVector(-150.0, 5000.0, 0.0), FVector(16.0, 16.0, 420.0), ColMetal);

			// ---- Mission 11: three scenes, a witness, and the man who keeps the count.
			const TArray<FUOStateCondition> DuringM11 = { Found(TEXT("m11_started")), NotDone(TEXT("M11")) };
			EvidenceWhen(FVector(-350.0, 4060.0, 0.0), FVector(14.0, 14.0, 5.0), TEXT("ev_kingsley_casings"), DuringM11);
			EvidenceWhen(FVector(60.0, 4700.0, 120.0), FVector(8.0, 60.0, 60.0), TEXT("ev_kingsley_tag"), DuringM11);
			EvidenceWhen(FVector(-150.0, 4960.0, 0.0), FVector(24.0, 24.0, 30.0), TEXT("ev_kingsley_camera"), DuringM11);
			StoryCharacter(FVector(-620.0, 3850.0, 0.0), ColCivilian, TEXT("Talk to Grace Tully"), TEXT("m11_shopkeeper"), DuringM11);
			StoryCharacter(FVector(450.0, 4400.0, 0.0), ColWarehouse, TEXT("Talk to the man keeping count"), TEXT("m11_pike"),
				{ Found(TEXT("m11_identified")), NotDone(TEXT("M11")) });

			// ---- Mission 12: Pike again, and the book under the safe.
			StoryCharacter(FVector(450.0, 4400.0, 0.0), ColWarehouse, TEXT("Talk to Jonah Pike"), TEXT("m12_pike"),
				{ Found(TEXT("m12_started")), NotDone(TEXT("M12")) });
			EvidenceWhen(FVector(1000.0, 4680.0, 0.0), FVector(30.0, 22.0, 6.0), TEXT("ev_count_room_book"),
				{ Found(TEXT("m12_location")), NotDone(TEXT("M12")) });

			// ---- Mission 14: Varela Capital.
			const TArray<FUOStateCondition> DuringM14 = { Found(TEXT("m14_started")), NotDone(TEXT("M14")) };
			StoryCharacter(FVector(1030.0, 5300.0, 0.0), ColSuitDark, TEXT("Talk to Elena Varela"), TEXT("m14_varela"), DuringM14);
			StoryCharacter(FVector(500.0, 5620.0, 0.0), ColCivilian, TEXT("Talk to Peter Nolan"), TEXT("m14_employee"), DuringM14);
			EvidenceWhen(FVector(900.0, 5300.0, 78.0), FVector(34.0, 26.0, 5.0), TEXT("ev_varela_statements"),
				{ Found(TEXT("m14_exec")), NotDone(TEXT("M14")) });
			EvidenceWhen(FVector(1150.0, 5830.0, 0.0), FVector(30.0, 22.0, 6.0), TEXT("ev_varela_second_book"),
				{ Found(TEXT("m14_hint")), NotDone(TEXT("M14")) });
		}

		void BuildChapterFour()
		{
			const auto Found = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::Discovery, Id); };
			const auto NotFound = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::NoDiscovery, Id); };
			const auto Done = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::MissionComplete, Id); };
			const auto NotDone = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::MissionNotComplete, Id); };
			const auto Chose = [](const TCHAR* Decision, const TCHAR* Choice) { return FUOStateCondition::Make(EUOConditionType::Decision, Decision, Choice); };

			const FLinearColor ColStone(0.55f, 0.55f, 0.52f);
			const FLinearColor ColClub(0.12f, 0.1f, 0.16f);
			const FLinearColor ColSuitGrey(0.3f, 0.3f, 0.33f);
			const FLinearColor ColSuitBlack(0.05f, 0.05f, 0.06f);

			// ---- Downtown: a plaza with the substation, the Meridian Club and Police Headquarters.
			// Authored beside the pool hall, then set down in the downtown district.
			Origin = UOStorySites::DowntownOffset;
			Box(FVector(2350.0, 4800.0, 1.5), FVector(1500.0, 2300.0, 3.0), ColSidewalk);

			// Substation, at the south-west corner of the plaza.
			Prop(FVector(1750.0, 3800.0, 0.0), FVector(200.0, 300.0, 220.0), ColMetal);

			// Meridian Club. Footprint X 1900..2900, Y 3800..4600. Door on the north wall, facing the plaza.
			Box(FVector(2400.0, 4200.0, 2.5), FVector(1000.0, 800.0, 3.0), ColFloor);
			Wall(1900.0f, 3800.0f, 2900.0f, 3800.0f, ColClub);
			Wall(1900.0f, 3800.0f, 1900.0f, 4600.0f, ColClub);
			Wall(2900.0f, 3800.0f, 2900.0f, 4600.0f, ColClub);
			Wall(1900.0f, 4600.0f, 2300.0f, 4600.0f, ColClub);
			Wall(2500.0f, 4600.0f, 2900.0f, 4600.0f, ColClub);
			Prop(FVector(2400.0, 4080.0, 0.0), FVector(420.0, 160.0, 78.0), ColFurniture);

			// Police Headquarters. Footprint X 2000..2900, Y 5000..5800. Door on the south wall, facing the plaza.
			Box(FVector(2450.0, 5400.0, 2.5), FVector(900.0, 800.0, 3.0), ColFloor);
			Wall(2000.0f, 5000.0f, 2350.0f, 5000.0f, ColStone);
			Wall(2550.0f, 5000.0f, 2900.0f, 5000.0f, ColStone);
			Wall(2000.0f, 5800.0f, 2900.0f, 5800.0f, ColStone);
			Wall(2000.0f, 5000.0f, 2000.0f, 5800.0f, ColStone);
			Wall(2900.0f, 5000.0f, 2900.0f, 5800.0f, ColStone);
			Box(FVector(2450.0, 4980.0, 400.0), FVector(700.0, 40.0, 100.0), ColPolice);
			Prop(FVector(2450.0, 5520.0, 0.0), FVector(240.0, 110.0, 78.0), ColFurniture);

			Origin = FVector::ZeroVector;

			// ---- Mission 16: Blackout
			const TArray<FUOStateCondition> DuringM16 = { Found(TEXT("m16_started")), NotDone(TEXT("M16")) };
			StoryCharacter(FVector(-1680.0, 0.0, 0.0), ColAccent, TEXT("Help at Lucky's Diner"), TEXT("m16_diner"), DuringM16,
				EUOPlaceholderShape::Box, FVector(40.0, 160.0, 120.0));
			StoryCharacter(FVector(1500.0, 780.0, 0.0), ColSuitGrey, TEXT("Stop the man in the evidence room"), TEXT("m16_intruder"),
				{ Chose(TEXT("M16_Priority"), TEXT("Evidence")), NotFound(TEXT("m16_evidence_done")) });
			EvidenceWhen(FVector(600.0, 5000.0, 0.0), FVector(70.0, 50.0, 40.0), TEXT("ev_dumped_box"),
				{ Chose(TEXT("M16_Priority"), TEXT("Civilians")), Found(TEXT("m16_diner_done")), NotDone(TEXT("M16")) }, TEXT("m16_evidence_done"));
			StoryCharacter(FVector(-620.0, 3850.0, 0.0), ColCivilian, TEXT("Check on Grace Tully"), TEXT("m16_tully"),
				{ Found(TEXT("m16_started")), NotFound(TEXT("m16_tully_done")), NotDone(TEXT("M16")) });
			Origin = UOStorySites::DowntownOffset;
			EvidenceWhen(FVector(1750.0, 3990.0, 0.0), FVector(16.0, 12.0, 10.0), TEXT("ev_substation_lock"), DuringM16);
			Origin = FVector::ZeroVector;

			Origin = UOStorySites::DowntownOffset;
			// ---- Mission 17: the Commissioner
			const TArray<FUOStateCondition> DuringM17 = { Found(TEXT("m17_started")), NotDone(TEXT("M17")) };
			StoryCharacter(FVector(2680.0, 5520.0, 0.0), ColPolice, TEXT("Talk to Commissioner Harlan"), TEXT("m17_harlan"), DuringM17);
			EvidenceWhen(FVector(2540.0, 5490.0, 78.0), FVector(30.0, 22.0, 5.0), TEXT("ev_harlan_calendar"), DuringM17);

			Origin = FVector::ZeroVector;
			// ---- Mission 18: the Meridian Club
			StoryCharacter(FVector(1700.0, -230.0, 78.0), ColAccent, TEXT("Read the card on your desk"), TEXT("m18_invite"),
				{ Done(TEXT("M17")), NotFound(TEXT("m18_started")) },
				EUOPlaceholderShape::Box, FVector(18.0, 12.0, 3.0));
			const TArray<FUOStateCondition> DuringM18 = { Found(TEXT("m18_started")), NotDone(TEXT("M18")) };
			Origin = UOStorySites::DowntownOffset;
			StoryCharacter(FVector(2240.0, 4680.0, 0.0), ColSuitBlack, TEXT("Talk to the doorman"), TEXT("m18_door"), DuringM18);
			StoryCharacter(FVector(2700.0, 4080.0, 0.0), ColSuitGrey, TEXT("Sit down with Adrian Cross"), TEXT("m18_cross"),
				{ Found(TEXT("m18_inside")), NotDone(TEXT("M18")) });
			StoryCharacter(FVector(1720.0, 4750.0, 0.0), ColAccent, TEXT("Get to your car"), TEXT("m18_car"),
				{ Found(TEXT("m18_burned")), NotFound(TEXT("m18_resolved")) },
				EUOPlaceholderShape::Box, FVector(200.0, 420.0, 130.0));

			if (AUOSuspectCharacter* Minder = World->SpawnActor<AUOSuspectCharacter>(
				AUOSuspectCharacter::StaticClass(),
				FTransform(FRotator(0.0, 90.0, 0.0), FVector(2100.0, 3950.0, 100.0) + Origin),
				SpawnParams()))
			{
				Minder->bHuntsPlayer = true;
				Minder->DisplayName = FText::FromString(TEXT("One of Cross's men"));
				Minder->ActivateDiscovery = TEXT("m18_burned");
				Minder->CaughtDiscovery = TEXT("m18_caught");
				Minder->ResolvedDiscovery = TEXT("m18_resolved");
				Minder->NoticeDistance = 20000.0f;
				Minder->CatchDistance = 140.0f;
				Minder->FleeSpeed = 600.0f;
				Minder->AlertTitle = FText::FromString(TEXT("YOU HAVE BEEN SEEN"));
				Minder->AlertBody = FText::FromString(TEXT("Out of the club door and sprint to your car at the corner of the plaza."));
				Minder->HunterCaughtTitle = FText::FromString(TEXT("THEY TOOK YOU OUTSIDE"));
				Minder->HunterCaughtBody = FText::FromString(TEXT("You wake in the plaza with your phone broken beside you. They did not take the badge. That was the message."));
			}

			Origin = FVector::ZeroVector;

			// ---- Mission 19: the phone, and wherever it sends you
			StoryCharacter(FVector(1700.0, -200.0, 75.0), ColAccent, TEXT("Answer the phone"), TEXT("m19_call"),
				{ Done(TEXT("M18")), NotFound(TEXT("m19_started")) },
				EUOPlaceholderShape::Box, FVector(20.0, 30.0, 12.0));
			StoryCharacter(FVector(-500.0, 5600.0, 0.0), ColCivilian, TEXT("Go to Lorraine Pike"), TEXT("m19_scene"),
				{ Found(TEXT("m19_target_family")), NotFound(TEXT("m19_resolved")) });
			StoryCharacter(FVector(-1650.0, -5400.0, 0.0), ColMetal, TEXT("Go to Walt Kessler"), TEXT("m19_scene"),
				{ Found(TEXT("m19_target_witness")), NotFound(TEXT("m19_resolved")) });
			StoryCharacter(FVector(-450.0, 420.0, 0.0), ColCivilian, TEXT("Go to Mitchell"), TEXT("m19_scene"),
				{ Found(TEXT("m19_target_partner")), NotFound(TEXT("m19_resolved")) });
			StoryCharacter(FVector(-250.0, -300.0, 0.0), ColPolice, TEXT("Go to the sergeant"), TEXT("m19_scene"),
				{ Found(TEXT("m19_target_sergeant")), NotFound(TEXT("m19_resolved")) });

			// ---- Mission 20: the side door and the radio
			Origin = UOStorySites::DowntownOffset;
			StoryCharacter(FVector(2700.0, 4640.0, 0.0), ColAccent, TEXT("Listen at the side door"), TEXT("m20_listen"),
				{ Found(TEXT("m20_started")), NotFound(TEXT("m20_listened")), NotDone(TEXT("M20")) },
				EUOPlaceholderShape::Box, FVector(90.0, 14.0, 210.0));
			StoryCharacter(FVector(2050.0, 4700.0, 0.0), ColAccent, TEXT("Use your radio"), TEXT("m20_call"),
				{ Found(TEXT("m20_listened")), NotFound(TEXT("m20_resolved")) },
				EUOPlaceholderShape::Box, FVector(30.0, 30.0, 40.0));
			Origin = FVector::ZeroVector;
		}

		void BuildChapterFive()
		{
			const auto Found = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::Discovery, Id); };
			const auto NotFound = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::NoDiscovery, Id); };
			const auto NotDone = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::MissionNotComplete, Id); };
			const auto Has = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::Evidence, Id); };

			const FLinearColor ColSuitGrey(0.3f, 0.3f, 0.33f);
			const FLinearColor ColFederal(0.1f, 0.14f, 0.2f);
			const FLinearColor ColSuitDark(0.08f, 0.08f, 0.1f);

			// ---- Mission 21: three documents in three buildings, then the briefing table.
			const TArray<FUOStateCondition> DuringM21 = { Found(TEXT("m21_started")), NotDone(TEXT("M21")) };
			Origin = UOStorySites::DowntownOffset;
			EvidenceWhen(FVector(2400.0, 5500.0, 78.0), FVector(30.0, 22.0, 5.0), TEXT("ev_trust_filing"), DuringM21);
			Origin = FVector::ZeroVector;
			EvidenceWhen(FVector(500.0, 5750.0, 75.0), FVector(24.0, 16.0, 4.0), TEXT("ev_signature_card"), DuringM21);
			EvidenceWhen(FVector(2500.0, 1000.0, 74.0), FVector(30.0, 22.0, 4.0), TEXT("ev_typed_note"), DuringM21);
			StoryCharacter(FVector(2500.0, -1000.0, 74.0), ColAccent, TEXT("Lay the three documents side by side"), TEXT("m21_board"),
				{ Has(TEXT("ev_trust_filing")), Has(TEXT("ev_signature_card")), Has(TEXT("ev_typed_note")), NotFound(TEXT("m21_resolved")) },
				EUOPlaceholderShape::Box, FVector(70.0, 50.0, 5.0));

			// ---- Mission 22: the Internal Affairs locker in the evidence room.
			StoryCharacter(FVector(1090.0, 900.0, 0.0), ColMetal, TEXT("Go to the sealed locker"), TEXT("m22_locker"),
				{ Found(TEXT("m22_started")), NotFound(TEXT("m22_resolved")) },
				EUOPlaceholderShape::Box, FVector(80.0, 200.0, 200.0));

			// ---- Mission 23: a federal agent at the front desk, and Cross at the club.
			StoryCharacter(FVector(400.0, 320.0, 0.0), ColFederal, TEXT("Talk to Agent Brandt"), TEXT("m23_brandt"),
				{ Found(TEXT("m23_started")), NotDone(TEXT("M25")) });
			Origin = UOStorySites::DowntownOffset;
			StoryCharacter(FVector(2700.0, 4080.0, 0.0), ColSuitGrey, TEXT("Hear the offer from Adrian Cross"), TEXT("m23_cross"),
				{ Found(TEXT("m23_started")), NotDone(TEXT("M23")) });
			Origin = FVector::ZeroVector;

			// ---- Mission 24: plan, then be in one place.
			StoryCharacter(FVector(2500.0, -1000.0, 74.0), ColAccent, TEXT("Plan the night"), TEXT("m24_plan"),
				{ Found(TEXT("m24_started")), NotFound(TEXT("m24_planned")) },
				EUOPlaceholderShape::Box, FVector(70.0, 50.0, 5.0));
			StoryCharacter(FVector(200.0, -260.0, 0.0), ColAccent, TEXT("Hold the front doors"), TEXT("m24_precinct"),
				{ Found(TEXT("m24_self_precinct")), Found(TEXT("m24_planned")), NotFound(TEXT("m24_siege_started")), NotFound(TEXT("m24_resolved")) },
				EUOPlaceholderShape::Box, FVector(40.0, 40.0, 120.0));
			StoryCharacter(FVector(-1680.0, 0.0, 0.0), ColAccent, TEXT("Guard the safe house"), TEXT("m24_witnesses"),
				{ Found(TEXT("m24_self_witnesses")), Found(TEXT("m24_planned")), NotFound(TEXT("m24_resolved")) },
				EUOPlaceholderShape::Box, FVector(40.0, 160.0, 120.0));

			// Adrian Cross runs for the boat along Ironport Road and into the yard.
			if (AUOSuspectCharacter* Runner = World->SpawnActor<AUOSuspectCharacter>(
				AUOSuspectCharacter::StaticClass(),
				FTransform(FRotator(0.0, 0.0, 0.0), FVector(4000.0, -2100.0, 100.0) + UOStorySites::IronportOffset),
				SpawnParams()))
			{
				Runner->DisplayName = FText::FromString(TEXT("Adrian Cross"));
				Runner->ActivateDiscovery = TEXT("m24_self_cross");
				Runner->CaughtDiscovery = TEXT("m24_cross_caught");
				Runner->EscapedDiscovery = TEXT("m24_cross_lost");
				Runner->ResolvedDiscovery = TEXT("m24_resolved");
				Runner->CaughtDialogueId = TEXT("m24_cross");
				Runner->FleeSpeed = 540.0f;
				Runner->FleeWaypoints.Add(FVector(5600.0, -2100.0, 0.0) + UOStorySites::IronportOffset);
				Runner->FleeWaypoints.Add(FVector(7250.0, -2100.0, 0.0) + UOStorySites::IronportOffset);
				Runner->FleeWaypoints.Add(FVector(7300.0, -1300.0, 0.0) + UOStorySites::IronportOffset);
				Runner->FleeWaypoints.Add(FVector(7300.0, 2900.0, 0.0) + UOStorySites::IronportOffset);
			}

			// ---- Mission 25: the Commissioner's office.
			Origin = UOStorySites::DowntownOffset;
			StoryCharacter(FVector(2680.0, 5520.0, 0.0), ColSuitDark, TEXT("Face Inspector Calloway"), TEXT("m25_calloway"),
				{ Found(TEXT("m25_started")), NotDone(TEXT("M25")) });
			Origin = FVector::ZeroVector;
		}

		void BuildPrecinct()
		{
			// Floor slab.
			Box(FVector(1500.0, 0.0, 2.0), FVector(3000.0, 3000.0, 4.0), ColFloor);

			// Outer walls. The south wall has a 300 cm entrance at Y 0.
			Wall(0.0f, -1500.0f, 0.0f, -150.0f, ColOuterWall);
			Wall(0.0f, 150.0f, 0.0f, 1500.0f, ColOuterWall);
			Wall(3000.0f, -1500.0f, 3000.0f, 1500.0f, ColOuterWall);
			Wall(0.0f, -1500.0f, 3000.0f, -1500.0f, ColOuterWall);
			Wall(0.0f, 1500.0f, 3000.0f, 1500.0f, ColOuterWall);

			// Sign block over the entrance.
			Box(FVector(-20.0, 0.0, 400.0), FVector(40.0, 700.0, 100.0), ColPolice);

			// Reception | back offices.
			Wall(1000.0f, -1500.0f, 1000.0f, -150.0f, ColInnerWall);
			Wall(1000.0f, 150.0f, 1000.0f, 1500.0f, ColInnerWall);

			// West strip (captain's office, briefing room) | bullpen.
			Wall(1000.0f, -500.0f, 1400.0f, -500.0f, ColInnerWall);
			Wall(1600.0f, -500.0f, 2400.0f, -500.0f, ColInnerWall);
			Wall(2600.0f, -500.0f, 3000.0f, -500.0f, ColInnerWall);
			Wall(2000.0f, -1500.0f, 2000.0f, -500.0f, ColInnerWall);

			// Bullpen | east strip (evidence room, interrogation).
			Wall(1000.0f, 500.0f, 1400.0f, 500.0f, ColInnerWall);
			Wall(1600.0f, 500.0f, 2400.0f, 500.0f, ColInnerWall);
			Wall(2600.0f, 500.0f, 3000.0f, 500.0f, ColInnerWall);
			Wall(2000.0f, 500.0f, 2000.0f, 1500.0f, ColInnerWall);

			// Sliding doors: captain's office and evidence room.
			Door(FVector(1500.0, -500.0, 0.0), FVector(200.0, 14.0, 300.0), FVector(-195.0, 0.0, 0.0));
			Door(FVector(1500.0, 500.0, 0.0), FVector(200.0, 14.0, 300.0), FVector(-195.0, 0.0, 0.0));

			// Reception.
			Prop(FVector(600.0, -650.0, 0.0), FVector(120.0, 520.0, 110.0), ColFurniture);
			Prop(FVector(250.0, 900.0, 0.0), FVector(120.0, 500.0, 45.0), ColMetal);
			AUOInteractableActor* SergeantActor = PointOfInterest(
				FVector(720.0, -650.0, 0.0), EUOPlaceholderShape::Person, FVector::ZeroVector, ColPolice,
				TEXT("desk_sergeant"),
				TEXT("Talk to the desk sergeant"),
				TEXT("DESK SERGEANT"),
				TEXT("Task force is through the doors behind me. Captain Reed's office is first on the left. Try not to get lost on day one."),
				TEXT("desk_sergeant_intro"));
			if (SergeantActor)
			{
				SergeantActor->SetPresentWhen({ FUOStateCondition::Make(EUOConditionType::NoDiscovery, TEXT("sergeant_dead")) });
			}

			// Bullpen.
			Prop(FVector(1700.0, -200.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);
			Prop(FVector(1700.0, 200.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);
			Prop(FVector(2400.0, -200.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);
			Prop(FVector(2400.0, 200.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);
			AUOInteractableActor* MitchellActor = PointOfInterest(
				FVector(1850.0, 200.0, 0.0), EUOPlaceholderShape::Person, FVector::ZeroVector, ColCivilian,
				TEXT("mitchell"),
				TEXT("Talk to Detective Mitchell"),
				TEXT("DETECTIVE SARAH MITCHELL"),
				TEXT("So you are my new partner. I read your file. Here is how this works: I notice things, you notice things, and we tell each other. All of it."),
				TEXT("mitchell_intro"));
			if (MitchellActor)
			{
				MitchellActor->SetPresentWhen({ FUOStateCondition::Make(EUOConditionType::NoDiscovery, TEXT("mitchell_dead")) });
			}
			AUOInteractableActor* Terminal = PointOfInterest(
				FVector(2400.0, -200.0, 75.0), EUOPlaceholderShape::Box, FVector(12.0, 55.0, 40.0), FLinearColor(0.05f, 0.25f, 0.3f),
				TEXT("case_terminal"),
				TEXT("Use case terminal"),
				TEXT("CASE MANAGEMENT TERMINAL"),
				TEXT("The terminal is not responding."));
			if (Terminal)
			{
				Terminal->bOpensCaseFile = true;
			}

			// Captain's office.
			Prop(FVector(1600.0, -1100.0, 0.0), FVector(100.0, 220.0, 78.0), ColFurniture);
			PointOfInterest(
				FVector(1730.0, -1100.0, 0.0), EUOPlaceholderShape::Person, FVector::ZeroVector, ColPolice,
				TEXT("captain_reed"),
				TEXT("Talk to Captain Reed"),
				TEXT("CAPTAIN MARCUS REED"),
				TEXT("Welcome to Blackridge. Around here the job is different. Witnesses change their stories. Evidence goes missing. Keep your eyes open, Detective."),
				TEXT("captain_reed_intro"));

			// Briefing room.
			Prop(FVector(2500.0, -1000.0, 0.0), FVector(260.0, 500.0, 74.0), ColFurniture);
			PointOfInterest(
				FVector(2975.0, -1000.0, 90.0), EUOPlaceholderShape::Box, FVector(14.0, 520.0, 180.0), FLinearColor(0.85f, 0.85f, 0.8f),
				TEXT("briefing_board"),
				TEXT("Attend the briefing"),
				TEXT("MORNING BRIEFING"),
				TEXT("Organized Crime Task Force. Open item: overnight robbery at a Harbor Street warehouse."),
				TEXT("morning_briefing"));

			// Evidence room.
			Prop(FVector(1250.0, 1350.0, 0.0), FVector(400.0, 60.0, 240.0), ColMetal);
			Prop(FVector(1750.0, 1350.0, 0.0), FVector(400.0, 60.0, 240.0), ColMetal);
			PointOfInterest(
				FVector(1500.0, 1000.0, 0.0), EUOPlaceholderShape::Box, FVector(90.0, 140.0, 100.0), ColAccent,
				TEXT("evidence_locker"),
				TEXT("Inspect evidence locker"),
				TEXT("EVIDENCE ROOM"),
				TEXT("Sealed bags, a sign-out sheet, and three gaps where items should be. Evidence handling arrives in Phase 2."));

			// Interrogation.
			Prop(FVector(2500.0, 1000.0, 0.0), FVector(120.0, 180.0, 74.0), ColMetal);
			PointOfInterest(
				FVector(2985.0, 1000.0, 110.0), EUOPlaceholderShape::Box, FVector(10.0, 360.0, 140.0), FLinearColor(0.1f, 0.12f, 0.16f),
				TEXT("interrogation_mirror"),
				TEXT("Look through the one-way glass"),
				TEXT("INTERROGATION ROOM"),
				TEXT("An empty chair and a bolted table. Suspect interviews arrive with the dialogue system in Phase 2."));
		}
	};
}

FUOBuildResult FUOPrecinctBuilder::Build(UWorld* World)
{
	FUOBuildResult Result;
	if (!World)
	{
		return Result;
	}

	FGreyboxBuilder Builder;
	Builder.World = World;
	Builder.Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!Builder.Cube)
	{
		UE_LOG(LogUnderOath, Error, TEXT("Could not load /Engine/BasicShapes/Cube. The greybox world was not built."));
		return Result;
	}

	Builder.BuildLighting();
	Builder.BuildExterior();
	Builder.BuildPrecinct();
	Builder.BuildChapterOneLocations();
	Builder.BuildIronport();
	Builder.BuildChapterThree();
	Builder.BuildChapterFour();
	Builder.BuildChapterFive();
	Builder.BuildCombatSites();
	Builder.BuildCoverZones();
	Builder.BuildStashes();
	Builder.BuildStores();
	Builder.BuildSigns();

	// Player starts on the plaza facing the entrance (+X).
	Result.PlayerStart = World->SpawnActor<APlayerStart>(
		APlayerStart::StaticClass(),
		FTransform(FRotator::ZeroRotator, FVector(-500.0, 0.0, 110.0)),
		Builder.SpawnParams());
	Result.PointsOfInterest = Builder.PointsOfInterest;
	return Result;
}
