#include "World/UOFleeingCar.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Player/UOPlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "Vehicles/UOVehicle.h"
#include "World/UOPlaceholderMaterial.h"

namespace
{
	const FVector FleeingCarHalfExtent(230.0, 95.0, 60.0);
	const float FleeingCarRideHeight = 82.0f;
	const FVector FleeingCarParkingSpot(0.0, 0.0, -6000.0);
}

int32 FUOPursuitMath::ChooseExit(const TArray<FVector2D>& FarEnds, const FVector2D& Threat)
{
	int32 Best = INDEX_NONE;
	double BestDistance = -1.0;
	for (int32 Index = 0; Index < FarEnds.Num(); ++Index)
	{
		const double Distance = FVector2D::DistSquared(FarEnds[Index], Threat);
		if (Distance > BestDistance)
		{
			BestDistance = Distance;
			Best = Index;
		}
	}
	return Best;
}

float FUOPursuitMath::SpeedOnFlats(float Speed)
{
	return Speed * 0.45f;
}

bool AUOFleeingCar::GetPointAhead(float Distance, FVector2D& OutPoint, FVector2D& OutDirection) const
{
	if (State != EUOFleeingCarState::Fleeing || !Segments.IsValidIndex(Segment))
	{
		return false;
	}
	const FUORoadSegment& Road = Segments[Segment];
	const FVector2D From = bTowardB ? Road.A : Road.B;
	const FVector2D To = bTowardB ? Road.B : Road.A;
	const float Length = static_cast<float>(FVector2D::Distance(From, To));
	OutDirection = (To - From).GetSafeNormal();
	// No further than the end of this road: nobody knows which way the driver turns after that.
	OutPoint = From + OutDirection * FMath::Min(Travelled + Distance, FMath::Max(Length - 150.0f, 0.0f));
	return true;
}

void AUOFleeingCar::BlowTires()
{
	if (!bTiresBlown)
	{
		bTiresBlown = true;
		Pressure = FMath::Min(Pressure + 0.3f, 0.95f);
	}
}

float FUOPursuitMath::PressureRate(float Distance, bool bBoxedIn, bool bSiren)
{
	if (bBoxedIn)
	{
		// Nowhere to go: about three seconds.
		return 0.35f;
	}
	if (Distance <= 1600.0f)
	{
		// On their tail: about nine seconds, or six with lights and siren going.
		return bSiren ? 0.165f : 0.11f;
	}
	if (Distance <= 3500.0f)
	{
		// In sight but not close: holds steady.
		return 0.0f;
	}
	return -0.05f;
}

AUOFleeingCar::AUOFleeingCar()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<UBoxComponent>(TEXT("Collision"));
	Collision->InitBoxExtent(FleeingCarHalfExtent);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Collision->SetCanEverAffectNavigation(false);
	SetRootComponent(Collision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));

	const auto MakePart = [this](const TCHAR* Name, const FVector& Offset, const FVector& Size)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetRelativeLocation(Offset);
		Part->SetRelativeScale3D(Size / 100.0);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (CubeFinder.Succeeded())
		{
			Part->SetStaticMesh(CubeFinder.Object);
		}
		return Part;
	};

	BodyMesh = MakePart(TEXT("Body"), FVector(0.0, 0.0, -15.0), FVector(460.0, 190.0, 70.0));
	CabinMesh = MakePart(TEXT("Cabin"), FVector(-30.0, 0.0, 45.0), FVector(230.0, 172.0, 55.0));
	NoseMesh = MakePart(TEXT("Nose"), FVector(226.0, 0.0, -5.0), FVector(12.0, 170.0, 22.0));
}

void AUOFleeingCar::BeginPlay()
{
	Super::BeginPlay();

	// Bright red, so it stands out from the grey traffic.
	UOPlaceholderMaterial::Tint(BodyMesh, FLinearColor(0.85f, 0.06f, 0.04f));
	UOPlaceholderMaterial::Tint(CabinMesh, FLinearColor(0.03f, 0.04f, 0.05f));
	UOPlaceholderMaterial::Tint(NoseMesh, FLinearColor(0.95f, 0.9f, 0.6f));
	Park();
}

FIntPoint AUOFleeingCar::JunctionKey(const FVector2D& Point)
{
	return FIntPoint(FMath::RoundToInt32(static_cast<float>(Point.X) / 50.0f), FMath::RoundToInt32(static_cast<float>(Point.Y) / 50.0f));
}

void AUOFleeingCar::Setup(const TArray<FUORoadSegment>& InSegments)
{
	Segments = InSegments;
	Junctions.Reset();
	for (int32 Index = 0; Index < Segments.Num(); ++Index)
	{
		// Keep to the roads traffic uses, so a chase never runs through a scene that is played on foot.
		if (Segments[Index].bTraffic)
		{
			Junctions.FindOrAdd(JunctionKey(Segments[Index].A)).Add(Index);
			Junctions.FindOrAdd(JunctionKey(Segments[Index].B)).Add(Index);
		}
	}
}

void AUOFleeingCar::Park()
{
	State = EUOFleeingCarState::Parked;
	Segment = INDEX_NONE;
	Pressure = 0.0f;
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
	SetActorLocation(FleeingCarParkingSpot);
}

void AUOFleeingCar::BeginRun(int32 SegmentIndex, const FVector2D& Threat)
{
	if (!Segments.IsValidIndex(SegmentIndex))
	{
		return;
	}

	const FUORoadSegment& Road = Segments[SegmentIndex];
	Segment = SegmentIndex;
	// Head for whichever end is further from the detective.
	bTowardB = FVector2D::DistSquared(Road.B, Threat) >= FVector2D::DistSquared(Road.A, Threat);
	Travelled = static_cast<float>(FVector2D::Distance(Road.A, Road.B)) * 0.5f;
	Pressure = 0.0f;
	bTiresBlown = false;
	State = EUOFleeingCarState::Fleeing;

	bool bBoxedIn = false;
	PlaceOnRoad(false, bBoxedIn);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}

void AUOFleeingCar::PlaceOnRoad(bool bSweep, bool& bOutBoxedIn)
{
	bOutBoxedIn = false;
	if (!Segments.IsValidIndex(Segment))
	{
		return;
	}

	const FUORoadSegment& Road = Segments[Segment];
	const FVector2D From = bTowardB ? Road.A : Road.B;
	const FVector2D To = bTowardB ? Road.B : Road.A;
	const FVector2D Direction = (To - From).GetSafeNormal();
	// Drive on the right. X is north and Y is east, so right of north is east.
	const FVector2D Right(-Direction.Y, Direction.X);
	const FVector2D Spot = From + Direction * Travelled + Right * (Road.Width * 0.22f);

	const FVector Target(Spot.X, Spot.Y, FleeingCarRideHeight);
	const FRotator Facing(0.0, FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X)), 0.0);

	if (!bSweep)
	{
		SetActorLocationAndRotation(Target, Facing, false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}

	SetActorRotation(Facing, ETeleportType::TeleportPhysics);
	FHitResult Hit;
	SetActorLocation(Target, true, &Hit);
	if (Hit.bBlockingHit)
	{
		const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
		const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		if (PlayerPawn && Hit.GetActor() == PlayerPawn)
		{
			// The detective is in the way. Stay put.
			bOutBoxedIn = true;
		}
		else
		{
			// Anything else on the road is driven straight through, so the chase cannot jam on traffic.
			SetActorLocation(Target, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
}

void AUOFleeingCar::TakeNextRoad(const FVector2D& Threat)
{
	const FUORoadSegment& Road = Segments[Segment];
	const FVector2D Junction = bTowardB ? Road.B : Road.A;

	TArray<int32> Options;
	TArray<FVector2D> FarEnds;
	if (const TArray<int32>* Meeting = Junctions.Find(JunctionKey(Junction)))
	{
		for (const int32 Candidate : *Meeting)
		{
			if (Candidate == Segment || !Segments.IsValidIndex(Candidate))
			{
				continue;
			}
			const FUORoadSegment& Other = Segments[Candidate];
			const bool bStartsAtA = JunctionKey(Other.A) == JunctionKey(Junction);
			Options.Add(Candidate);
			FarEnds.Add(bStartsAtA ? Other.B : Other.A);
		}
	}

	const int32 Choice = FUOPursuitMath::ChooseExit(FarEnds, Threat);
	if (Choice == INDEX_NONE)
	{
		// Dead end: turn round and come back the way it went.
		bTowardB = !bTowardB;
	}
	else
	{
		Segment = Options[Choice];
		bTowardB = JunctionKey(Segments[Segment].A) == JunctionKey(Junction);
	}
	Travelled = 0.0f;
}

void AUOFleeingCar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (State != EUOFleeingCarState::Fleeing || !Segments.IsValidIndex(Segment))
	{
		return;
	}

	const AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn || PlayerController->IsModalOpen())
	{
		return;
	}

	const FVector PlayerLocation = PlayerPawn->GetActorLocation();
	const FVector2D Threat(PlayerLocation.X, PlayerLocation.Y);

	const float Before = Travelled;
	Travelled += (bTiresBlown ? FUOPursuitMath::SpeedOnFlats(RunSpeed) : RunSpeed) * DeltaSeconds;
	const float Length = static_cast<float>(FVector2D::Distance(Segments[Segment].A, Segments[Segment].B));
	if (Travelled >= Length)
	{
		TakeNextRoad(Threat);
	}

	bool bBoxedIn = false;
	PlaceOnRoad(true, bBoxedIn);
	if (bBoxedIn)
	{
		// Did not get anywhere this frame.
		Travelled = FMath::Min(Before, Travelled);
	}

	const float Distance = static_cast<float>(FVector::Dist2D(GetActorLocation(), PlayerLocation));
	const AUOVehicle* PlayerVehicle = Cast<AUOVehicle>(PlayerPawn);
	const bool bSiren = PlayerVehicle && PlayerVehicle->IsSirenOn();
	Pressure = FMath::Clamp(Pressure + FUOPursuitMath::PressureRate(Distance, bBoxedIn, bSiren) * DeltaSeconds, 0.0f, 1.0f);
	if (Pressure >= 1.0f)
	{
		State = EUOFleeingCarState::Stopped;
	}
}
