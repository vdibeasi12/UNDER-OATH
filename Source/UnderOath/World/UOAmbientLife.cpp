#include "World/UOAmbientLife.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "UnderOath.h"
#include "World/UOPlaceholderMaterial.h"

namespace
{
	FIntPoint AmbientJunctionKey(const FVector2D& Point)
	{
		return FIntPoint(FMath::RoundToInt32(static_cast<float>(Point.X) / 100.0f), FMath::RoundToInt32(static_cast<float>(Point.Y) / 100.0f));
	}

	const FVector AmbientCarBodySize(440.0, 185.0, 70.0);
	const FVector AmbientCarCabinSize(220.0, 168.0, 55.0);
	const FVector AmbientPedBodySize(42.0, 30.0, 150.0);
	const FVector AmbientPedHeadSize(26.0, 26.0, 26.0);
}

AUOAmbientLife::AUOAmbientLife()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SceneRoot->SetMobility(EComponentMobility::Movable);
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));

	const auto MakeBatch = [this, SceneRoot](const TCHAR* Name, bool bSolid)
	{
		UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Component->SetupAttachment(SceneRoot);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetCanEverAffectNavigation(false);
		Component->SetCastShadow(false);
		if (bSolid)
		{
			Component->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		}
		else
		{
			Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		if (CubeFinder.Succeeded())
		{
			Component->SetStaticMesh(CubeFinder.Object);
		}
		return Component;
	};

	PedestrianBodies = MakeBatch(TEXT("PedestrianBodies"), false);
	PedestrianHeads = MakeBatch(TEXT("PedestrianHeads"), false);
	CarBodies = MakeBatch(TEXT("CarBodies"), true);
	CarCabins = MakeBatch(TEXT("CarCabins"), false);

	Random.Initialize(2718);
}

float AUOAmbientLife::SegmentLength(int32 SegmentIndex) const
{
	return Segments.IsValidIndex(SegmentIndex) ? static_cast<float>(FVector2D::Distance(Segments[SegmentIndex].A, Segments[SegmentIndex].B)) : 0.0f;
}

void AUOAmbientLife::Setup(const TArray<FUORoadSegment>& InSegments)
{
	Segments = InSegments;
	Junctions.Reset();
	for (int32 Index = 0; Index < Segments.Num(); ++Index)
	{
		Junctions.FindOrAdd(AmbientJunctionKey(Segments[Index].A)).Add(Index);
		Junctions.FindOrAdd(AmbientJunctionKey(Segments[Index].B)).Add(Index);
	}

	UOPlaceholderMaterial::Tint(PedestrianBodies, FLinearColor(0.22f, 0.26f, 0.34f));
	UOPlaceholderMaterial::Tint(PedestrianHeads, FLinearColor(0.75f, 0.6f, 0.5f));
	UOPlaceholderMaterial::Tint(CarBodies, FLinearColor(0.45f, 0.47f, 0.5f));
	UOPlaceholderMaterial::Tint(CarCabins, FLinearColor(0.03f, 0.04f, 0.05f));

	if (Segments.Num() == 0)
	{
		return;
	}

	// Everyone starts parked far below the map and is placed on the first tick,
	// once the player exists.
	const FTransform Hidden(FRotator::ZeroRotator, FVector(0.0, 0.0, -5000.0), FVector(0.01));

	Pedestrians.SetNum(FMath::Max(PedestrianCount, 0));
	for (int32 Index = 0; Index < Pedestrians.Num(); ++Index)
	{
		PedestrianBodies->AddInstance(Hidden);
		PedestrianHeads->AddInstance(Hidden);
	}

	Traffic.SetNum(FMath::Max(TrafficCount, 0));
	for (int32 Index = 0; Index < Traffic.Num(); ++Index)
	{
		CarBodies->AddInstance(Hidden);
		CarCabins->AddInstance(Hidden);
	}

	bReady = true;
	UE_LOG(LogUnderOath, Log, TEXT("Ambient life: %d pedestrians and %d cars over %d road segments."), Pedestrians.Num(), Traffic.Num(), Segments.Num());
}

bool AUOAmbientLife::PlaceNear(FAgent& Agent, const FVector2D& Around, float MinRange, float MaxRange, bool bTrafficOnly)
{
	// Try a handful of random roads and take the first that is the right distance away.
	for (int32 Attempt = 0; Attempt < 40; ++Attempt)
	{
		const int32 SegmentIndex = Random.RandRange(0, Segments.Num() - 1);
		const FUORoadSegment& Segment = Segments[SegmentIndex];
		if (bTrafficOnly && !Segment.bTraffic)
		{
			continue;
		}

		const float Length = SegmentLength(SegmentIndex);
		const float Along = Random.FRandRange(0.0f, Length);
		const FVector2D Point = FMath::Lerp(Segment.A, Segment.B, Length > 1.0f ? Along / Length : 0.0f);
		const float Range = static_cast<float>(FVector2D::Distance(Point, Around));
		if (Range < MinRange || Range > MaxRange)
		{
			continue;
		}

		Agent.Segment = SegmentIndex;
		Agent.bForward = Random.RandRange(0, 1) == 0;
		Agent.Distance = Agent.bForward ? Along : Length - Along;
		Agent.Dodge = 0.0f;
		if (bTrafficOnly)
		{
			Agent.CruiseSpeed = Random.FRandRange(850.0f, 1350.0f);
			Agent.Lateral = Segment.Width * 0.25f;
		}
		else
		{
			Agent.CruiseSpeed = Random.FRandRange(95.0f, 165.0f);
			Agent.Lateral = Segment.Width * 0.5f + Random.FRandRange(90.0f, 230.0f);
		}
		Agent.Speed = Agent.CruiseSpeed;
		return true;
	}
	return false;
}

void AUOAmbientLife::Advance(FAgent& Agent, float Step, bool bTrafficOnly)
{
	Agent.Distance += Step;

	const float Length = SegmentLength(Agent.Segment);
	if (Agent.Distance < Length)
	{
		return;
	}

	// At a junction: carry on along any other road that meets here.
	const FUORoadSegment& Current = Segments[Agent.Segment];
	const FVector2D Junction = Agent.bForward ? Current.B : Current.A;

	TArray<int32, TInlineAllocator<4>> Options;
	if (const TArray<int32>* Meeting = Junctions.Find(AmbientJunctionKey(Junction)))
	{
		for (const int32 Candidate : *Meeting)
		{
			if (Candidate != Agent.Segment && (!bTrafficOnly || Segments[Candidate].bTraffic))
			{
				Options.Add(Candidate);
			}
		}
	}

	if (Options.Num() == 0)
	{
		// Dead end: turn round.
		Agent.bForward = !Agent.bForward;
		Agent.Distance = 0.0f;
		return;
	}

	const int32 Next = Options[Random.RandRange(0, Options.Num() - 1)];
	Agent.bForward = AmbientJunctionKey(Segments[Next].A) == AmbientJunctionKey(Junction);
	Agent.Segment = Next;
	Agent.Distance = 0.0f;
	if (bTrafficOnly)
	{
		Agent.Lateral = Segments[Next].Width * 0.25f;
	}
	else
	{
		Agent.Lateral = Segments[Next].Width * 0.5f + Random.FRandRange(90.0f, 230.0f);
	}
}

FVector2D AUOAmbientLife::PositionOf(const FAgent& Agent, FVector2D& OutDirection) const
{
	const FUORoadSegment& Segment = Segments[Agent.Segment];
	const FVector2D From = Agent.bForward ? Segment.A : Segment.B;
	const FVector2D To = Agent.bForward ? Segment.B : Segment.A;

	OutDirection = (To - From).GetSafeNormal();
	if (OutDirection.IsNearlyZero())
	{
		OutDirection = FVector2D(1.0, 0.0);
	}

	// North is +X and east is +Y, so the right of travel is the direction turned 90 degrees clockwise.
	const FVector2D Right(-OutDirection.Y, OutDirection.X);
	return From + OutDirection * Agent.Distance + Right * (Agent.Lateral + Agent.Dodge);
}

void AUOAmbientLife::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!bReady || !PlayerPawn || DeltaSeconds <= 0.0f)
	{
		return;
	}

	const FVector PlayerLocation3D = PlayerPawn->GetActorLocation();
	const FVector2D PlayerLocation(PlayerLocation3D.X, PlayerLocation3D.Y);
	const float Step = FMath::Min(DeltaSeconds, 0.1f);

	// ---- Pedestrians
	for (int32 Index = 0; Index < Pedestrians.Num(); ++Index)
	{
		FAgent& Agent = Pedestrians[Index];

		FVector2D Direction;
		FVector2D Position = Agent.Segment == INDEX_NONE ? FVector2D(1.0e9, 1.0e9) : PositionOf(Agent, Direction);
		if (Agent.Segment == INDEX_NONE || FVector2D::Distance(Position, PlayerLocation) > PedestrianRange * 1.25f)
		{
			// Recycle a few per frame, not all at once.
			if (Index % 6 != RecycleCursor % 6 || !PlaceNear(Agent, PlayerLocation, Agent.Segment == INDEX_NONE ? 600.0f : PedestrianRange * 0.45f, PedestrianRange, false))
			{
				continue;
			}
			Position = PositionOf(Agent, Direction);
		}

		// Step away from the player, toward the buildings, when they come close.
		const float PlayerRange = static_cast<float>(FVector2D::Distance(Position, PlayerLocation));
		const float WantedDodge = PlayerRange < 320.0f ? 170.0f : 0.0f;
		Agent.Dodge = FMath::FInterpTo(Agent.Dodge, WantedDodge, Step, 5.0f);

		Advance(Agent, Agent.CruiseSpeed * (PlayerRange < 320.0f ? 1.6f : 1.0f) * Step, false);
		Position = PositionOf(Agent, Direction);

		const FRotator Facing(0.0f, FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Direction.Y), static_cast<float>(Direction.X))), 0.0f);
		PedestrianBodies->UpdateInstanceTransform(Index,
			FTransform(Facing, FVector(Position.X, Position.Y, AmbientPedBodySize.Z * 0.5), AmbientPedBodySize / 100.0), true, false, true);
		PedestrianHeads->UpdateInstanceTransform(Index,
			FTransform(Facing, FVector(Position.X, Position.Y, AmbientPedBodySize.Z + AmbientPedHeadSize.Z * 0.5), AmbientPedHeadSize / 100.0), true, false, true);
	}

	PedestrianBodies->MarkRenderStateDirty();
	PedestrianHeads->MarkRenderStateDirty();

	// ---- Traffic
	for (int32 Index = 0; Index < Traffic.Num(); ++Index)
	{
		FAgent& Agent = Traffic[Index];

		FVector2D Direction;
		FVector2D Position = Agent.Segment == INDEX_NONE ? FVector2D(1.0e9, 1.0e9) : PositionOf(Agent, Direction);
		if (Agent.Segment == INDEX_NONE || FVector2D::Distance(Position, PlayerLocation) > TrafficRange * 1.25f)
		{
			if (Index % 6 != RecycleCursor % 6 || !PlaceNear(Agent, PlayerLocation, TrafficRange * 0.3f, TrafficRange, true))
			{
				continue;
			}
			Position = PositionOf(Agent, Direction);
		}

		// Brake for the player, or for another car, if it is just ahead in this lane.
		bool bBlocked = false;
		{
			const FVector2D ToPlayer = PlayerLocation - Position;
			const float Ahead = static_cast<float>(FVector2D::DotProduct(ToPlayer, Direction));
			const float Sideways = static_cast<float>(FMath::Abs(FVector2D::CrossProduct(Direction, ToPlayer)));
			bBlocked = Ahead > 0.0f && Ahead < 1100.0f && Sideways < 260.0f;
		}
		for (int32 OtherIndex = 0; OtherIndex < Traffic.Num() && !bBlocked; ++OtherIndex)
		{
			const FAgent& Other = Traffic[OtherIndex];
			if (OtherIndex == Index || Other.Segment == INDEX_NONE)
			{
				continue;
			}
			FVector2D OtherDirection;
			const FVector2D ToOther = PositionOf(Other, OtherDirection) - Position;
			const float Ahead = static_cast<float>(FVector2D::DotProduct(ToOther, Direction));
			const float Sideways = static_cast<float>(FMath::Abs(FVector2D::CrossProduct(Direction, ToOther)));
			bBlocked = Ahead > 0.0f && Ahead < 800.0f && Sideways < 220.0f;
		}

		Agent.Speed = FMath::FInterpConstantTo(Agent.Speed, bBlocked ? 0.0f : Agent.CruiseSpeed, Step, bBlocked ? 2600.0f : 700.0f);
		Advance(Agent, Agent.Speed * Step, true);
		Position = PositionOf(Agent, Direction);

		const FRotator Facing(0.0f, FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Direction.Y), static_cast<float>(Direction.X))), 0.0f);
		CarBodies->UpdateInstanceTransform(Index,
			FTransform(Facing, FVector(Position.X, Position.Y, 22.0 + AmbientCarBodySize.Z * 0.5), AmbientCarBodySize / 100.0), true, false, true);
		const FVector CabinOffset = Facing.RotateVector(FVector(-30.0, 0.0, 0.0));
		CarCabins->UpdateInstanceTransform(Index,
			FTransform(Facing, FVector(Position.X, Position.Y, 22.0 + AmbientCarBodySize.Z + AmbientCarCabinSize.Z * 0.5) + CabinOffset, AmbientCarCabinSize / 100.0), true, false, true);
	}

	CarBodies->MarkRenderStateDirty();
	CarCabins->MarkRenderStateDirty();

	++RecycleCursor;
}
