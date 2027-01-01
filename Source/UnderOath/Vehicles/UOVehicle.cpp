#include "Vehicles/UOVehicle.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Player/UOPlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "World/UOPlaceholderMaterial.h"

namespace
{
	const FVector VehicleHalfExtent(230.0, 95.0, 60.0);
	const float VehicleGroundClearance = 22.0f;
}

AUOVehicle::AUOVehicle()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	DisplayName = FText::FromString(TEXT("car"));

	Collision = CreateDefaultSubobject<UBoxComponent>(TEXT("Collision"));
	Collision->InitBoxExtent(VehicleHalfExtent);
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

	// Body, cabin, and a pale strip across the nose so the front is obvious.
	BodyMesh = MakePart(TEXT("Body"), FVector(0.0, 0.0, -15.0), FVector(460.0, 190.0, 70.0));
	CabinMesh = MakePart(TEXT("Cabin"), FVector(-30.0, 0.0, 45.0), FVector(230.0, 172.0, 55.0));
	NoseMesh = MakePart(TEXT("Nose"), FVector(226.0, 0.0, -5.0), FVector(12.0, 170.0, 22.0));

	// Two lights on the roof. Only the police car ever shows them, and only with the siren on.
	RedLight = MakePart(TEXT("RedLight"), FVector(-30.0, -45.0, 80.0), FVector(40.0, 60.0, 16.0));
	BlueLight = MakePart(TEXT("BlueLight"), FVector(-30.0, 45.0, 80.0), FVector(40.0, 60.0, 16.0));
	RedLight->SetVisibility(false);
	BlueLight->SetVisibility(false);
	RedLight->SetCastShadow(false);
	BlueLight->SetCastShadow(false);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetRelativeRotation(FRotator(-14.0, 0.0, 0.0));
	CameraBoom->TargetArmLength = 950.0f;
	CameraBoom->SocketOffset = FVector(0.0, 0.0, 160.0);
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = 6.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	AutoPossessAI = EAutoPossessAI::Disabled;
}

void AUOVehicle::BeginPlay()
{
	Super::BeginPlay();

	RideHeight = VehicleHalfExtent.Z + VehicleGroundClearance;
	FVector Location = GetActorLocation();
	Location.Z = RideHeight;
	SetActorLocation(Location);

	SetBodyColor(BodyColor);
}

void AUOVehicle::SetBodyColor(const FLinearColor& Color)
{
	BodyColor = Color;
	UOPlaceholderMaterial::Tint(BodyMesh, Color);
	UOPlaceholderMaterial::Tint(CabinMesh, FLinearColor(0.03f, 0.04f, 0.05f));
	UOPlaceholderMaterial::Tint(NoseMesh, FLinearColor(0.95f, 0.9f, 0.6f));
	UOPlaceholderMaterial::Tint(RedLight, FLinearColor(1.0f, 0.03f, 0.03f));
	UOPlaceholderMaterial::Tint(BlueLight, FLinearColor(0.05f, 0.15f, 1.0f));
}

bool FUOSirenMath::IsRedLit(double Seconds)
{
	// Four changes a second.
	return (static_cast<int64>(FMath::FloorToDouble(Seconds * 4.0)) % 2) == 0;
}

bool FUOSirenMath::TrafficYields(float DistanceToSiren)
{
	return DistanceToSiren <= 4500.0f;
}

bool AUOVehicle::IsPoliceCar() const
{
	return DisplayName.ToString().Contains(TEXT("police"));
}

void AUOVehicle::HandleSirenPressed()
{
	if (bSirenDown)
	{
		return;
	}
	bSirenDown = true;

	if (!IsPoliceCar())
	{
		return;
	}
	bSirenOn = !bSirenOn;
	if (!bSirenOn)
	{
		RedLight->SetVisibility(false);
		BlueLight->SetVisibility(false);
	}
	if (AUOPlayerController* PlayerController = Cast<AUOPlayerController>(Driver.Get()))
	{
		PlayerController->ShowMessage(
			FText::FromString(bSirenOn ? TEXT("LIGHTS AND SIREN ON") : TEXT("LIGHTS AND SIREN OFF")),
			FText::FromString(bSirenOn ? TEXT("Traffic will pull over for you, and anyone you are chasing loses their nerve faster. Everyone for a block knows a police car is coming.") : TEXT("Just another car again.")),
			4.0f);
	}
}

void AUOVehicle::HandleSirenReleased()
{
	bSirenDown = false;
}

void AUOVehicle::ClearInput()
{
	DriveInput = FVector2D::ZeroVector;
	AccelerateInput = 0.0f;
	ReverseInput = 0.0f;
	bHandbrake = false;
	bExitDown = false;
	bPauseDown = false;
}

void AUOVehicle::StopDead()
{
	Speed = 0.0f;
}

int32 AUOVehicle::GetSpeedMph() const
{
	// 1 cm/s is 0.02237 mph.
	return FMath::RoundToInt32(FMath::Abs(Speed) * 0.02237f);
}

void AUOVehicle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const bool bHasDriver = Driver.IsValid();

	if (bSirenOn)
	{
		const bool bRed = FUOSirenMath::IsRedLit(GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0);
		RedLight->SetVisibility(bRed);
		BlueLight->SetVisibility(!bRed);
	}
	const float Throttle = bHasDriver ? FMath::Clamp(static_cast<float>(DriveInput.Y) + AccelerateInput - ReverseInput, -1.0f, 1.0f) : 0.0f;
	const float Steer = bHasDriver ? FMath::Clamp(static_cast<float>(DriveInput.X), -1.0f, 1.0f) : 0.0f;

	// Speed.
	if (bHandbrake || !bHasDriver)
	{
		Speed = FMath::FInterpConstantTo(Speed, 0.0f, DeltaSeconds, BrakeDeceleration * 1.3f);
	}
	else if (Throttle > 0.05f)
	{
		const float Rate = Speed < 0.0f ? BrakeDeceleration : Acceleration * Throttle;
		Speed = FMath::Min(Speed + Rate * DeltaSeconds, MaxSpeed);
	}
	else if (Throttle < -0.05f)
	{
		const float Rate = Speed > 0.0f ? BrakeDeceleration : Acceleration * 0.7f * -Throttle;
		Speed = FMath::Max(Speed - Rate * DeltaSeconds, -MaxReverseSpeed);
	}
	else
	{
		Speed = FMath::FInterpConstantTo(Speed, 0.0f, DeltaSeconds, CoastDeceleration);
	}

	// A parked car with nobody in it costs nothing.
	if (!bHasDriver && FMath::IsNearlyZero(Speed, 1.0f))
	{
		Speed = 0.0f;
		SetActorTickEnabled(false);
		return;
	}

	// Steering only bites when the car is rolling, and reverses when backing up.
	if (FMath::Abs(Speed) > 15.0f && !FMath::IsNearlyZero(Steer))
	{
		const float Grip = FMath::Clamp(FMath::Abs(Speed) / 650.0f, 0.2f, 1.0f);
		const float HighSpeedEase = FMath::GetMappedRangeValueClamped(FVector2f(1200.0f, MaxSpeed), FVector2f(1.0f, 0.55f), FMath::Abs(Speed));
		const float YawDelta = Steer * TurnRate * Grip * HighSpeedEase * DeltaSeconds * (Speed < 0.0f ? -1.0f : 1.0f);
		AddActorWorldRotation(FRotator(0.0f, YawDelta, 0.0f));
	}

	// Move with a sweep so walls, props and other cars stop the car.
	if (!FMath::IsNearlyZero(Speed))
	{
		const FVector Forward = GetActorForwardVector();
		const FVector Delta = Forward * (Speed * DeltaSeconds);

		FHitResult Hit;
		AddActorWorldOffset(Delta, true, &Hit);
		if (Hit.bBlockingHit)
		{
			const FVector TravelDirection = Speed >= 0.0f ? Forward : -Forward;
			const float HeadOn = static_cast<float>(FVector::DotProduct(TravelDirection, -Hit.ImpactNormal));

			if (HeadOn > 0.75f)
			{
				// Straight into something: stop with a small bounce.
				Speed *= -0.12f;
			}
			else
			{
				// A glancing hit: slide along it and lose speed.
				const FVector Remaining = Delta * (1.0f - Hit.Time);
				const FVector Slide = FVector::VectorPlaneProject(Remaining, Hit.ImpactNormal);
				AddActorWorldOffset(FVector(Slide.X, Slide.Y, 0.0), true);
				Speed *= 0.82f;
			}
		}

		FVector Location = GetActorLocation();
		if (!FMath::IsNearlyEqual(static_cast<float>(Location.Z), RideHeight, 0.5f))
		{
			Location.Z = RideHeight;
			SetActorLocation(Location);
		}
	}
}

void AUOVehicle::BuildInputAssets()
{
	if (MappingContext)
	{
		return;
	}

	const auto MakeAction = [this](const TCHAR* Name, EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(this, FName(Name));
		Action->ValueType = ValueType;
		return Action;
	};

	DriveAction = MakeAction(TEXT("IA_Drive"), EInputActionValueType::Axis2D);
	AccelerateAction = MakeAction(TEXT("IA_Accelerate"), EInputActionValueType::Axis1D);
	ReverseAction = MakeAction(TEXT("IA_Reverse"), EInputActionValueType::Axis1D);
	HandbrakeAction = MakeAction(TEXT("IA_Handbrake"), EInputActionValueType::Boolean);
	ExitAction = MakeAction(TEXT("IA_ExitVehicle"), EInputActionValueType::Boolean);
	SirenAction = MakeAction(TEXT("IA_Siren"), EInputActionValueType::Boolean);
	PauseAction = MakeAction(TEXT("IA_VehiclePause"), EInputActionValueType::Boolean);

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Vehicle"));
	UInputMappingContext* Context = MappingContext;

	const auto AddSwizzle = [Context](FEnhancedActionKeyMapping& Mapping)
	{
		UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Context);
		Swizzle->Order = EInputAxisSwizzle::YXZ;
		Mapping.Modifiers.Add(Swizzle);
	};
	const auto AddNegate = [Context](FEnhancedActionKeyMapping& Mapping, bool bX, bool bY)
	{
		UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Context);
		Negate->bX = bX;
		Negate->bY = bY;
		Negate->bZ = false;
		Mapping.Modifiers.Add(Negate);
	};

	// Drive: X = steer right, Y = throttle forward.
	const FKey ForwardKeys[] = { EKeys::W, EKeys::Up };
	const FKey BackKeys[] = { EKeys::S, EKeys::Down };
	const FKey LeftKeys[] = { EKeys::A, EKeys::Left };
	const FKey RightKeys[] = { EKeys::D, EKeys::Right };
	for (const FKey& Key : ForwardKeys)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(DriveAction, Key);
		AddSwizzle(Mapping);
	}
	for (const FKey& Key : BackKeys)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(DriveAction, Key);
		AddSwizzle(Mapping);
		AddNegate(Mapping, false, true);
	}
	for (const FKey& Key : LeftKeys)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(DriveAction, Key);
		AddNegate(Mapping, true, false);
	}
	for (const FKey& Key : RightKeys)
	{
		Context->MapKey(DriveAction, Key);
	}
	Context->MapKey(DriveAction, EKeys::Gamepad_Left2D);

	Context->MapKey(AccelerateAction, EKeys::Gamepad_RightTriggerAxis);
	Context->MapKey(ReverseAction, EKeys::Gamepad_LeftTriggerAxis);
	Context->MapKey(HandbrakeAction, EKeys::SpaceBar);
	Context->MapKey(HandbrakeAction, EKeys::Gamepad_FaceButton_Bottom);
	Context->MapKey(SirenAction, EKeys::H);
	Context->MapKey(SirenAction, EKeys::Gamepad_RightShoulder);
	Context->MapKey(ExitAction, EKeys::E);
	Context->MapKey(ExitAction, EKeys::Gamepad_FaceButton_Left);
	Context->MapKey(ExitAction, EKeys::Gamepad_FaceButton_Top);
	Context->MapKey(PauseAction, EKeys::Tab);
	Context->MapKey(PauseAction, EKeys::Escape);
	Context->MapKey(PauseAction, EKeys::Gamepad_Special_Right);
}

void AUOVehicle::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	BuildInputAssets();

	if (const APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			// Priority 1: while driving, these keys win over the on-foot mapping.
			Subsystem->RemoveMappingContext(MappingContext);
			Subsystem->AddMappingContext(MappingContext, 1);
		}
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		return;
	}

	const ETriggerEvent ValueEvents[] = { ETriggerEvent::Triggered, ETriggerEvent::Completed, ETriggerEvent::Canceled };
	for (const ETriggerEvent Event : ValueEvents)
	{
		Input->BindAction(DriveAction, Event, this, &AUOVehicle::HandleDrive);
		Input->BindAction(AccelerateAction, Event, this, &AUOVehicle::HandleAccelerate);
		Input->BindAction(ReverseAction, Event, this, &AUOVehicle::HandleReverse);
	}

	const ETriggerEvent PressEvents[] = { ETriggerEvent::Started, ETriggerEvent::Triggered };
	const ETriggerEvent ReleaseEvents[] = { ETriggerEvent::Completed, ETriggerEvent::Canceled };
	for (const ETriggerEvent Event : PressEvents)
	{
		Input->BindAction(HandbrakeAction, Event, this, &AUOVehicle::HandleHandbrakeOn);
		Input->BindAction(ExitAction, Event, this, &AUOVehicle::HandleExitPressed);
		Input->BindAction(SirenAction, Event, this, &AUOVehicle::HandleSirenPressed);
		Input->BindAction(PauseAction, Event, this, &AUOVehicle::HandlePausePressed);
	}
	for (const ETriggerEvent Event : ReleaseEvents)
	{
		Input->BindAction(HandbrakeAction, Event, this, &AUOVehicle::HandleHandbrakeOff);
		Input->BindAction(ExitAction, Event, this, &AUOVehicle::HandleExitReleased);
		Input->BindAction(SirenAction, Event, this, &AUOVehicle::HandleSirenReleased);
		Input->BindAction(PauseAction, Event, this, &AUOVehicle::HandlePauseReleased);
	}
}

void AUOVehicle::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	Driver = Cast<APlayerController>(NewController);
	ClearInput();
	// The key that opened the door is still held; do not let it close it again.
	bExitDown = true;
	EnteredAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	SetActorTickEnabled(true);
}

void AUOVehicle::UnPossessed()
{
	if (const APlayerController* PlayerController = Driver.Get())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (MappingContext)
			{
				Subsystem->RemoveMappingContext(MappingContext);
			}
		}
	}
	Driver.Reset();
	ClearInput();

	// Nobody leaves the siren going when they get out.
	bSirenOn = false;
	bSirenDown = false;
	RedLight->SetVisibility(false);
	BlueLight->SetVisibility(false);

	Super::UnPossessed();
}

void AUOVehicle::HandleDrive(const FInputActionValue& Value)
{
	DriveInput = Value.Get<FVector2D>();
}

void AUOVehicle::HandleAccelerate(const FInputActionValue& Value)
{
	AccelerateInput = Value.Get<float>();
}

void AUOVehicle::HandleReverse(const FInputActionValue& Value)
{
	ReverseInput = Value.Get<float>();
}

void AUOVehicle::HandleHandbrakeOn()
{
	bHandbrake = true;
}

void AUOVehicle::HandleHandbrakeOff()
{
	bHandbrake = false;
}

void AUOVehicle::HandleExitPressed()
{
	if (bExitDown)
	{
		return;
	}
	bExitDown = true;

	const UWorld* World = GetWorld();
	if (World && World->GetTimeSeconds() < EnteredAt + 0.6)
	{
		return;
	}

	if (AUOPlayerController* PlayerController = Cast<AUOPlayerController>(GetController()))
	{
		PlayerController->ExitVehicle();
	}
}

void AUOVehicle::HandleExitReleased()
{
	bExitDown = false;
}

void AUOVehicle::HandlePausePressed()
{
	if (bPauseDown)
	{
		return;
	}
	bPauseDown = true;

	if (AUOPlayerController* PlayerController = Cast<AUOPlayerController>(GetController()))
	{
		PlayerController->OpenPauseMenu();
	}
}

void AUOVehicle::HandlePauseReleased()
{
	bPauseDown = false;
}

FText AUOVehicle::GetInteractionPrompt_Implementation() const
{
	return FText::FromString(FString::Printf(TEXT("Drive the %s"), *DisplayName.ToString()));
}

bool AUOVehicle::CanInteract_Implementation(AActor* Interactor) const
{
	return !Driver.IsValid() && FMath::Abs(Speed) < 50.0f;
}

void AUOVehicle::Interact_Implementation(AActor* Interactor)
{
	const APawn* InteractingPawn = Cast<APawn>(Interactor);
	AUOPlayerController* PlayerController = InteractingPawn ? Cast<AUOPlayerController>(InteractingPawn->GetController()) : nullptr;
	if (PlayerController)
	{
		PlayerController->EnterVehicle(this);
	}
}
