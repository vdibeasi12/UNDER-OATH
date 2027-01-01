#include "Figures/UOHumanFigureComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "World/UOPlaceholderMaterial.h"

FVector FUOFigureMath::LimbCentre(const FVector& Pivot, float Length, float PitchDegrees)
{
	// Pitching a limb that hangs down swings its far end forward and then up.
	return Pivot + FRotator(PitchDegrees, 0.0f, 0.0f).RotateVector(FVector(0.0, 0.0, -Length * 0.5));
}

float FUOFigureMath::SwingDegrees(float Phase, float Speed)
{
	if (Speed < 10.0f)
	{
		return 0.0f;
	}
	// A longer stride when running, up to a limit.
	const float Reach = FMath::Clamp(Speed / 420.0f, 0.35f, 1.0f) * 38.0f;
	return FMath::Sin(Phase) * Reach;
}

UUOHumanFigureComponent::UUOHumanFigureComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UUOHumanFigureComponent::BeginPlay()
{
	Super::BeginPlay();
	BuildParts();
}

void UUOHumanFigureComponent::BuildParts()
{
	if (bBuilt || !GetOwner())
	{
		return;
	}

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (!Cube || !Sphere)
	{
		return;
	}
	bBuilt = true;

	const auto MakePart = [this](UStaticMesh* Mesh, const FVector& Centre, const FVector& Size, bool bShadow)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(GetOwner());
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetStaticMesh(Mesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(bShadow);
		// Far enough away, a person is not worth drawing.
		Part->SetCullDistance(14000.0f);
		Part->SetupAttachment(this);
		Part->SetRelativeLocation(Centre);
		Part->SetRelativeScale3D(Size / 100.0);
		Part->RegisterComponent();
		return Part;
	};

	// Hips and chest in one piece, a little wider at the shoulders than a leg's width would suggest.
	Torso = MakePart(Cube, FVector(0.0, 0.0, 119.0), FVector(23.0, 42.0, 62.0), true);
	Head = MakePart(Sphere, FVector(1.0, 0.0, 165.0), FVector(23.0, 21.0, 26.0), false);
	Hair = MakePart(Sphere, FVector(-3.0, 0.0, 172.0), FVector(23.0, 22.0, 15.0), false);
	LeftLeg = MakePart(Cube, FVector::ZeroVector, FVector(16.0, 15.0, FUOFigureMath::LegLength()), false);
	RightLeg = MakePart(Cube, FVector::ZeroVector, FVector(16.0, 15.0, FUOFigureMath::LegLength()), false);
	LeftArm = MakePart(Cube, FVector::ZeroVector, FVector(12.0, 11.0, FUOFigureMath::ArmLength()), false);
	RightArm = MakePart(Cube, FVector::ZeroVector, FVector(12.0, 11.0, FUOFigureMath::ArmLength()), false);

	ApplyColors();
	ApplyLimbs(0.0f);
	SetFigureVisible(bFigureVisible);

	// Only something that walks needs its limbs moved every frame.
	SetComponentTickEnabled(Cast<APawn>(GetOwner()) != nullptr);
}

void UUOHumanFigureComponent::ApplyColors()
{
	if (!bBuilt)
	{
		return;
	}
	UOPlaceholderMaterial::Tint(Torso, JacketColor);
	UOPlaceholderMaterial::Tint(LeftArm, JacketColor);
	UOPlaceholderMaterial::Tint(RightArm, JacketColor);
	UOPlaceholderMaterial::Tint(LeftLeg, TrouserColor);
	UOPlaceholderMaterial::Tint(RightLeg, TrouserColor);
	UOPlaceholderMaterial::Tint(Head, FLinearColor(0.76f, 0.6f, 0.5f));
	UOPlaceholderMaterial::Tint(Hair, FLinearColor(0.08f, 0.06f, 0.05f));
}

void UUOHumanFigureComponent::ApplyLimbs(float SwingNow)
{
	if (!bBuilt)
	{
		return;
	}
	LastSwing = SwingNow;

	const auto Place = [](UStaticMeshComponent* Limb, const FVector& Pivot, float Length, float PitchDegrees)
	{
		Limb->SetRelativeLocationAndRotation(FUOFigureMath::LimbCentre(Pivot, Length, PitchDegrees), FRotator(PitchDegrees, 0.0f, 0.0f));
	};

	const float Hip = FUOFigureMath::HipHeight();
	const float Shoulder = FUOFigureMath::ShoulderHeight();

	// Legs swing opposite to each other. Left is -Y, right is +Y.
	Place(LeftLeg, FVector(0.0, -11.0, Hip), FUOFigureMath::LegLength(), SwingNow);
	Place(RightLeg, FVector(0.0, 11.0, Hip), FUOFigureMath::LegLength(), -SwingNow);

	float LeftArmPitch = -SwingNow * 0.8f;
	float RightArmPitch = SwingNow * 0.8f;
	if (Pose == EUOFigurePose::HandsUp)
	{
		LeftArmPitch = 172.0f;
		RightArmPitch = 172.0f;
	}
	else if (Pose == EUOFigurePose::Aiming)
	{
		RightArmPitch = 88.0f;
	}
	Place(LeftArm, FVector(0.0, -27.0, Shoulder), FUOFigureMath::ArmLength(), LeftArmPitch);
	Place(RightArm, FVector(0.0, 27.0, Shoulder), FUOFigureMath::ArmLength(), RightArmPitch);
}

void UUOHumanFigureComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const AActor* FigureOwner = GetOwner();
	if (!bBuilt || !FigureOwner)
	{
		return;
	}

	const float Speed = static_cast<float>(FigureOwner->GetVelocity().Size2D());
	StridePhase = FMath::Fmod(StridePhase + Speed * DeltaTime / 26.0f, 2.0f * PI);
	const float SwingNow = FUOFigureMath::SwingDegrees(StridePhase, Speed);
	if (!FMath::IsNearlyEqual(SwingNow, LastSwing, 0.2f))
	{
		ApplyLimbs(SwingNow);
	}

	// Duck with a crouching character.
	const ACharacter* Walker = Cast<ACharacter>(FigureOwner);
	const UCharacterMovementComponent* Movement = Walker ? Walker->GetCharacterMovement() : nullptr;
	const bool bCrouched = Movement && Movement->IsCrouching();
	if (bCrouched != bWasCrouched)
	{
		bWasCrouched = bCrouched;
		SetRelativeScale3D(FVector(1.0, 1.0, bCrouched ? 0.68 : 1.0));
	}
}

void UUOHumanFigureComponent::SetJacketColor(const FLinearColor& Color)
{
	JacketColor = Color;
	ApplyColors();
}

void UUOHumanFigureComponent::SetTrouserColor(const FLinearColor& Color)
{
	TrouserColor = Color;
	ApplyColors();
}

void UUOHumanFigureComponent::SetPose(EUOFigurePose NewPose)
{
	if (Pose != NewPose)
	{
		Pose = NewPose;
		ApplyLimbs(LastSwing);
	}
}

void UUOHumanFigureComponent::SetFigureVisible(bool bShow)
{
	// Not called bVisible: the engine's scene component already has a member of that name.
	bFigureVisible = bShow;
	if (!bBuilt)
	{
		return;
	}
	UStaticMeshComponent* Parts[] = { Torso, Head, Hair, LeftLeg, RightLeg, LeftArm, RightArm };
	for (UStaticMeshComponent* Part : Parts)
	{
		if (Part)
		{
			Part->SetVisibility(bShow);
		}
	}
}
