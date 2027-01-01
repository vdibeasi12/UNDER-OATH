#include "World/UOHelicopter.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "World/UOPlaceholderMaterial.h"

namespace
{
	const FVector HelicopterHangar(0.0, 6000.0, -7000.0);
	const float HelicopterSpeed = 3400.0f;
}

bool FUOAirSupport::MayRequest(bool bCallActive, float SecondsSinceLast)
{
	return bCallActive && SecondsSinceLast >= Cooldown();
}

FVector2D FUOAirSupport::OrbitPoint(const FVector2D& Centre, float Seconds)
{
	// One lap in about fourteen seconds.
	const float Angle = Seconds * 0.45f;
	return Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * OrbitRadius();
}

AUOHelicopter::AUOHelicopter()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	const auto MakePart = [this, SceneRoot](const TCHAR* Name, UStaticMesh* Mesh, const FVector& Offset, const FVector& Size)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(SceneRoot);
		Part->SetRelativeLocation(Offset);
		Part->SetRelativeScale3D(Size / 100.0);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		if (Mesh)
		{
			Part->SetStaticMesh(Mesh);
		}
		return Part;
	};

	Fuselage = MakePart(TEXT("Fuselage"), CubeFinder.Object, FVector(0.0, 0.0, 0.0), FVector(520.0, 190.0, 200.0));
	Tail = MakePart(TEXT("Tail"), CubeFinder.Object, FVector(-470.0, 0.0, 40.0), FVector(460.0, 50.0, 60.0));
	Rotor = MakePart(TEXT("Rotor"), CylinderFinder.Object, FVector(0.0, 0.0, 130.0), FVector(1100.0, 90.0, 8.0));

	Searchlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Searchlight"));
	Searchlight->SetupAttachment(SceneRoot);
	Searchlight->SetRelativeLocation(FVector(120.0, 0.0, -110.0));
	Searchlight->SetRelativeRotation(FRotator(-90.0, 0.0, 0.0));
	Searchlight->SetMobility(EComponentMobility::Movable);
	Searchlight->SetIntensityUnits(ELightUnits::Unitless);
	Searchlight->SetIntensity(90000.0f);
	Searchlight->SetAttenuationRadius(5200.0f);
	Searchlight->SetInnerConeAngle(9.0f);
	Searchlight->SetOuterConeAngle(15.0f);
	Searchlight->SetLightColor(FLinearColor(0.85f, 0.92f, 1.0f));
	// No shadows: one moving light must stay cheap.
	Searchlight->SetCastShadows(false);
}

void AUOHelicopter::BeginPlay()
{
	Super::BeginPlay();
	UOPlaceholderMaterial::Tint(Fuselage, FLinearColor(0.05f, 0.08f, 0.2f));
	UOPlaceholderMaterial::Tint(Tail, FLinearColor(0.05f, 0.08f, 0.2f));
	UOPlaceholderMaterial::Tint(Rotor, FLinearColor(0.12f, 0.12f, 0.13f));
	bUp = false;
	ApplyUp();
}

void AUOHelicopter::ApplyUp()
{
	SetActorHiddenInGame(!bUp);
	Searchlight->SetVisibility(bUp);
	if (!bUp)
	{
		bLeaving = false;
		SetActorLocation(HelicopterHangar);
	}
}

void AUOHelicopter::FlyIn(const FVector2D& Watch, const FVector2D& From)
{
	WatchPoint = Watch;
	OrbitSeconds = 0.0f;
	bLeaving = false;
	bUp = true;
	ApplyUp();

	// It comes in from well beyond whoever called it, on the far side from the target.
	FVector2D Away = (From - Watch).GetSafeNormal();
	if (Away.IsNearlyZero())
	{
		Away = FVector2D(-1.0, 0.0);
	}
	LeaveDirection = Away;
	const FVector2D Start = Watch + Away * 16000.0;
	SetActorLocation(FVector(Start.X, Start.Y, FUOAirSupport::Height() + 600.0));
}

void AUOHelicopter::FlyOff()
{
	if (bUp && !bLeaving)
	{
		bLeaving = true;
		LeavingFor = 0.0f;
	}
}

bool AUOHelicopter::IsOverhead() const
{
	const FVector Here = GetActorLocation();
	return bUp && !bLeaving && FVector2D::Distance(FVector2D(Here.X, Here.Y), WatchPoint) <= FUOAirSupport::OrbitRadius() * 2.0f;
}

void AUOHelicopter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bUp)
	{
		return;
	}

	Rotor->AddLocalRotation(FRotator(0.0, 900.0 * DeltaSeconds, 0.0));

	const FVector Here = GetActorLocation();
	FVector Goal;
	if (bLeaving)
	{
		LeavingFor += DeltaSeconds;
		Goal = Here + FVector(LeaveDirection.X, LeaveDirection.Y, 0.15) * 5000.0;
		if (LeavingFor > 7.0f)
		{
			bUp = false;
			ApplyUp();
			return;
		}
	}
	else
	{
		OrbitSeconds += DeltaSeconds;
		const FVector2D Spot = FUOAirSupport::OrbitPoint(WatchPoint, OrbitSeconds);
		Goal = FVector(Spot.X, Spot.Y, FUOAirSupport::Height());
	}

	const FVector Next = FMath::VInterpConstantTo(Here, Goal, DeltaSeconds, HelicopterSpeed);
	const FVector Step = Next - Here;
	SetActorLocation(Next);
	if (!Step.IsNearlyZero(1.0))
	{
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0, Step.Rotation().Yaw, 0.0), DeltaSeconds, 3.0f));
	}

	// Keep the light on what it is watching, not straight down.
	if (!bLeaving)
	{
		const FVector ToWatch = FVector(WatchPoint.X, WatchPoint.Y, 60.0) - Searchlight->GetComponentLocation();
		Searchlight->SetWorldRotation(ToWatch.Rotation());
	}
}
