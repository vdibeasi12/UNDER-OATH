#include "Player/UOPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Interaction/UOInteractionComponent.h"
#include "Player/UOPlayerController.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const float StandingHalfHeight = 88.0f;
	const float CrouchedHalfHeight = 56.0f;
	const float CapsuleRadius = 34.0f;
}

AUOPlayerCharacter::AUOPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(CapsuleRadius, StandingHalfHeight);

	// The camera turns with the mouse; the body turns toward movement.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0, 540.0, 0.0);
	Movement->MaxWalkSpeed = RunSpeed;
	Movement->MaxWalkSpeedCrouched = 160.0f;
	Movement->JumpZVelocity = 420.0f;
	Movement->AirControl = 0.3f;
	Movement->BrakingDecelerationWalking = 1800.0f;
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
	Movement->SetCrouchedHalfHeight(CrouchedHalfHeight);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 380.0f;
	CameraBoom->SocketOffset = FVector(0.0, 55.0, 65.0);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	Interaction = CreateDefaultSubobject<UUOInteractionComponent>(TEXT("Interaction"));

	// Placeholder body. It hangs off the (empty) skeletal mesh component so
	// ACharacter keeps it on the floor when the capsule shrinks for crouch.
	// The mesh component origin is at the feet.
	GetMesh()->SetRelativeLocation(FVector(0.0, 0.0, -StandingHalfHeight));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetMesh());
	BodyMesh->SetStaticMesh(CylinderFinder.Object);
	BodyMesh->SetRelativeScale3D(FVector(0.58, 0.58, 1.4));
	BodyMesh->SetRelativeLocation(FVector(0.0, 0.0, 70.0));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(GetMesh());
	HeadMesh->SetStaticMesh(SphereFinder.Object);
	HeadMesh->SetRelativeScale3D(FVector(0.34, 0.34, 0.34));
	HeadMesh->SetRelativeLocation(FVector(0.0, 0.0, 157.0));
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Small block on the chest so the facing direction is readable.
	FacingMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FacingMarker"));
	FacingMarker->SetupAttachment(GetMesh());
	FacingMarker->SetStaticMesh(CubeFinder.Object);
	FacingMarker->SetRelativeScale3D(FVector(0.12, 0.3, 0.12));
	FacingMarker->SetRelativeLocation(FVector(30.0, 0.0, 120.0));
	FacingMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AUOPlayerCharacter::BuildInputAssets()
{
	if (MappingContext)
	{
		return;
	}

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(this, FName(Name));
		Action->ValueType = ValueType;
		return Action;
	};

	MoveAction = MakeAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	LookAction = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	JumpAction = MakeAction(TEXT("IA_Jump"), EInputActionValueType::Boolean);
	SprintAction = MakeAction(TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	WalkAction = MakeAction(TEXT("IA_Walk"), EInputActionValueType::Boolean);
	CrouchAction = MakeAction(TEXT("IA_Crouch"), EInputActionValueType::Boolean);
	InteractAction = MakeAction(TEXT("IA_Interact"), EInputActionValueType::Boolean);
	PauseAction = MakeAction(TEXT("IA_Pause"), EInputActionValueType::Boolean);

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Default"));
	UInputMappingContext* Context = MappingContext;

	auto AddSwizzle = [Context](FEnhancedActionKeyMapping& Mapping)
	{
		// Routes a 1D key onto the Y axis of the 2D action value.
		UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Context);
		Swizzle->Order = EInputAxisSwizzle::YXZ;
		Mapping.Modifiers.Add(Swizzle);
	};
	auto AddNegate = [Context](FEnhancedActionKeyMapping& Mapping, bool bX, bool bY)
	{
		UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Context);
		Negate->bX = bX;
		Negate->bY = bY;
		Negate->bZ = false;
		Mapping.Modifiers.Add(Negate);
	};

	// Move: X = right, Y = forward.
	{
		FEnhancedActionKeyMapping& Forward = Context->MapKey(MoveAction, EKeys::W);
		AddSwizzle(Forward);
	}
	{
		FEnhancedActionKeyMapping& Back = Context->MapKey(MoveAction, EKeys::S);
		AddSwizzle(Back);
		AddNegate(Back, false, true);
	}
	{
		FEnhancedActionKeyMapping& Left = Context->MapKey(MoveAction, EKeys::A);
		AddNegate(Left, true, false);
	}
	Context->MapKey(MoveAction, EKeys::D);
	Context->MapKey(MoveAction, EKeys::Gamepad_Left2D);

	// Look: mouse Y is negated, matching the stock third-person template.
	{
		FEnhancedActionKeyMapping& Mouse = Context->MapKey(LookAction, EKeys::Mouse2D);
		AddNegate(Mouse, false, true);
	}
	{
		FEnhancedActionKeyMapping& Stick = Context->MapKey(LookAction, EKeys::Gamepad_Right2D);
		AddNegate(Stick, false, true);
	}

	Context->MapKey(JumpAction, EKeys::SpaceBar);
	Context->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	Context->MapKey(SprintAction, EKeys::LeftShift);
	Context->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
	Context->MapKey(WalkAction, EKeys::LeftAlt);
	Context->MapKey(CrouchAction, EKeys::C);
	Context->MapKey(CrouchAction, EKeys::LeftControl);
	Context->MapKey(CrouchAction, EKeys::Gamepad_FaceButton_Right);
	Context->MapKey(InteractAction, EKeys::E);
	Context->MapKey(InteractAction, EKeys::Gamepad_FaceButton_Left);
	Context->MapKey(PauseAction, EKeys::Tab);
	Context->MapKey(PauseAction, EKeys::Escape);
	Context->MapKey(PauseAction, EKeys::Gamepad_Special_Right);
}

void AUOPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	BuildInputAssets();

	if (const APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->RemoveMappingContext(MappingContext);
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!ensureMsgf(Input, TEXT("Enhanced Input component missing. Check DefaultInput.ini.")))
	{
		return;
	}

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AUOPlayerCharacter::HandleMove);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AUOPlayerCharacter::HandleLook);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &AUOPlayerCharacter::HandleJumpStarted);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &AUOPlayerCharacter::HandleJumpCompleted);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &AUOPlayerCharacter::HandleSprintStarted);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &AUOPlayerCharacter::HandleSprintCompleted);
	Input->BindAction(WalkAction, ETriggerEvent::Started, this, &AUOPlayerCharacter::HandleWalkStarted);
	Input->BindAction(WalkAction, ETriggerEvent::Completed, this, &AUOPlayerCharacter::HandleWalkCompleted);
	Input->BindAction(CrouchAction, ETriggerEvent::Started, this, &AUOPlayerCharacter::HandleCrouchToggle);
	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &AUOPlayerCharacter::HandleInteract);
	Input->BindAction(PauseAction, ETriggerEvent::Started, this, &AUOPlayerCharacter::HandlePause);
}

void AUOPlayerCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	GetMesh()->SetRelativeScale3D(FVector(1.0, 1.0, 0.66));
	UpdateMoveSpeed();
}

void AUOPlayerCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	GetMesh()->SetRelativeScale3D(FVector(1.0, 1.0, 1.0));
	UpdateMoveSpeed();
}

void AUOPlayerCharacter::UpdateMoveSpeed()
{
	float Speed = RunSpeed;
	if (bWalking)
	{
		Speed = WalkSpeed;
	}
	else if (bSprinting && !bIsCrouched)
	{
		Speed = SprintSpeed;
	}
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

void AUOPlayerCharacter::HandleMove(const FInputActionValue& Value)
{
	if (!Controller)
	{
		return;
	}

	const FVector2D Axis = Value.Get<FVector2D>();
	const FRotator YawRotation(0.0, Controller->GetControlRotation().Yaw, 0.0);
	const FRotationMatrix YawMatrix(YawRotation);

	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);
}

void AUOPlayerCharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(bInvertLookY ? -Axis.Y : Axis.Y);
}

void AUOPlayerCharacter::HandleJumpStarted()
{
	if (bIsCrouched)
	{
		UnCrouch();
		return;
	}
	Jump();
}

void AUOPlayerCharacter::HandleJumpCompleted()
{
	StopJumping();
}

void AUOPlayerCharacter::HandleSprintStarted()
{
	bSprinting = true;
	UpdateMoveSpeed();
}

void AUOPlayerCharacter::HandleSprintCompleted()
{
	bSprinting = false;
	UpdateMoveSpeed();
}

void AUOPlayerCharacter::HandleWalkStarted()
{
	bWalking = true;
	UpdateMoveSpeed();
}

void AUOPlayerCharacter::HandleWalkCompleted()
{
	bWalking = false;
	UpdateMoveSpeed();
}

void AUOPlayerCharacter::HandleCrouchToggle()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else if (GetCharacterMovement()->IsMovingOnGround())
	{
		Crouch();
	}
}

void AUOPlayerCharacter::HandleInteract()
{
	if (Interaction)
	{
		Interaction->TryInteract();
	}
}

void AUOPlayerCharacter::HandlePause()
{
	if (AUOPlayerController* PlayerController = Cast<AUOPlayerController>(GetController()))
	{
		PlayerController->OpenPauseMenu();
	}
}
