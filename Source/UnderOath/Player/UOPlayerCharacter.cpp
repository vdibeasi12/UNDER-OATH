#include "Player/UOPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "World/UOPlaceholderMaterial.h"
#include "Core/UOGameTypes.h"
#include "Combat/UOCombatComponent.h"
#include "Figures/UOHumanFigureComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/UOGameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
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
#include "UnderOath.h"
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

	// The old cylinder and ball stay as data but are no longer drawn: the figure replaces them.
	BodyMesh->SetVisibility(false);
	HeadMesh->SetVisibility(false);
	Figure = CreateDefaultSubobject<UUOHumanFigureComponent>(TEXT("Figure"));
	Figure->SetupAttachment(GetMesh());

	// Small block on the chest so the facing direction is readable.
	FacingMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FacingMarker"));
	FacingMarker->SetupAttachment(GetMesh());
	FacingMarker->SetStaticMesh(CubeFinder.Object);
	// A badge on the chest, so the front of the detective is obvious from any distance.
	FacingMarker->SetRelativeScale3D(FVector(0.03, 0.08, 0.09));
	FacingMarker->SetRelativeLocation(FVector(12.5, -10.0, 136.0));
	FacingMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Combat = CreateDefaultSubobject<UUOCombatComponent>(TEXT("Combat"));

	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(GetMesh());
	WeaponMesh->SetStaticMesh(CubeFinder.Object);
	WeaponMesh->SetRelativeScale3D(FVector(0.4, 0.06, 0.08));
	WeaponMesh->SetRelativeLocation(FVector(70.0, 27.0, 150.0));
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->SetVisibility(false);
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
	LookStickAction = MakeAction(TEXT("IA_LookStick"), EInputActionValueType::Axis2D);
	JumpAction = MakeAction(TEXT("IA_Jump"), EInputActionValueType::Boolean);
	SprintAction = MakeAction(TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	WalkAction = MakeAction(TEXT("IA_Walk"), EInputActionValueType::Boolean);
	CrouchAction = MakeAction(TEXT("IA_Crouch"), EInputActionValueType::Boolean);
	InteractAction = MakeAction(TEXT("IA_Interact"), EInputActionValueType::Boolean);
	PauseAction = MakeAction(TEXT("IA_Pause"), EInputActionValueType::Boolean);
	WeaponAction = MakeAction(TEXT("IA_Weapon"), EInputActionValueType::Boolean);
	AimAction = MakeAction(TEXT("IA_Aim"), EInputActionValueType::Boolean);
	FireAction = MakeAction(TEXT("IA_Fire"), EInputActionValueType::Boolean);
	ReloadAction = MakeAction(TEXT("IA_Reload"), EInputActionValueType::Boolean);
	SwitchWeaponAction = MakeAction(TEXT("IA_SwitchWeapon"), EInputActionValueType::Boolean);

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

	// Look: mouse Y is negated so moving the mouse up looks up.
	{
		FEnhancedActionKeyMapping& Mouse = Context->MapKey(LookAction, EKeys::Mouse2D);
		AddNegate(Mouse, false, true);
	}
	// The stick direction is handled in HandleLookStick, together with the invert setting.
	Context->MapKey(LookStickAction, EKeys::Gamepad_Right2D);

	Context->MapKey(JumpAction, EKeys::SpaceBar);
	Context->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	Context->MapKey(SprintAction, EKeys::LeftShift);
	Context->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
	Context->MapKey(SprintAction, EKeys::Gamepad_RightShoulder);
	Context->MapKey(SprintAction, EKeys::Gamepad_RightTrigger);
	Context->MapKey(WalkAction, EKeys::LeftAlt);
	Context->MapKey(CrouchAction, EKeys::C);
	Context->MapKey(CrouchAction, EKeys::LeftControl);
	Context->MapKey(CrouchAction, EKeys::Gamepad_FaceButton_Right);
	Context->MapKey(InteractAction, EKeys::E);
	Context->MapKey(InteractAction, EKeys::Gamepad_FaceButton_Left);
	Context->MapKey(PauseAction, EKeys::Tab);
	Context->MapKey(PauseAction, EKeys::Escape);
	Context->MapKey(PauseAction, EKeys::Gamepad_Special_Right);

	// Weapon: draw or holster, hold to aim, fire while aiming, reload.
	Context->MapKey(WeaponAction, EKeys::Q);
	Context->MapKey(WeaponAction, EKeys::Gamepad_FaceButton_Top);
	Context->MapKey(AimAction, EKeys::RightMouseButton);
	Context->MapKey(AimAction, EKeys::Gamepad_LeftTrigger);
	Context->MapKey(FireAction, EKeys::LeftMouseButton);
	Context->MapKey(FireAction, EKeys::Gamepad_RightTrigger);
	Context->MapKey(ReloadAction, EKeys::R);
	Context->MapKey(ReloadAction, EKeys::Gamepad_DPad_Left);
	Context->MapKey(SwitchWeaponAction, EKeys::F);
	Context->MapKey(SwitchWeaponAction, EKeys::Gamepad_DPad_Right);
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
	Input->BindAction(LookStickAction, ETriggerEvent::Triggered, this, &AUOPlayerCharacter::HandleLookStick);

	const ETriggerEvent PressEvents[] = { ETriggerEvent::Started, ETriggerEvent::Triggered };
	const ETriggerEvent ReleaseEvents[] = { ETriggerEvent::Completed, ETriggerEvent::Canceled };

	for (const ETriggerEvent Event : PressEvents)
	{
		Input->BindAction(JumpAction, Event, this, &AUOPlayerCharacter::HandleJumpStarted);
		Input->BindAction(SprintAction, Event, this, &AUOPlayerCharacter::HandleSprintStarted);
		Input->BindAction(WalkAction, Event, this, &AUOPlayerCharacter::HandleWalkStarted);
		Input->BindAction(CrouchAction, Event, this, &AUOPlayerCharacter::HandleCrouchPressed);
		Input->BindAction(InteractAction, Event, this, &AUOPlayerCharacter::HandleInteractPressed);
		Input->BindAction(PauseAction, Event, this, &AUOPlayerCharacter::HandlePausePressed);
		Input->BindAction(WeaponAction, Event, this, &AUOPlayerCharacter::HandleWeaponPressed);
		Input->BindAction(AimAction, Event, this, &AUOPlayerCharacter::HandleAimStarted);
		Input->BindAction(FireAction, Event, this, &AUOPlayerCharacter::HandleFirePressed);
	}
	Input->BindAction(ReloadAction, ETriggerEvent::Started, this, &AUOPlayerCharacter::HandleReloadPressed);
	Input->BindAction(SwitchWeaponAction, ETriggerEvent::Started, this, &AUOPlayerCharacter::HandleSwitchWeaponPressed);
	for (const ETriggerEvent Event : ReleaseEvents)
	{
		Input->BindAction(JumpAction, Event, this, &AUOPlayerCharacter::HandleJumpCompleted);
		Input->BindAction(SprintAction, Event, this, &AUOPlayerCharacter::HandleSprintCompleted);
		Input->BindAction(WalkAction, Event, this, &AUOPlayerCharacter::HandleWalkCompleted);
		Input->BindAction(CrouchAction, Event, this, &AUOPlayerCharacter::HandleCrouchReleased);
		Input->BindAction(InteractAction, Event, this, &AUOPlayerCharacter::HandleInteractReleased);
		Input->BindAction(PauseAction, Event, this, &AUOPlayerCharacter::HandlePauseReleased);
		Input->BindAction(WeaponAction, Event, this, &AUOPlayerCharacter::HandleWeaponReleased);
		Input->BindAction(AimAction, Event, this, &AUOPlayerCharacter::HandleAimCompleted);
		Input->BindAction(FireAction, Event, this, &AUOPlayerCharacter::HandleFireReleased);
	}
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

void AUOPlayerCharacter::HandleWeaponPressed()
{
	if (bWeaponDown || !Combat)
	{
		return;
	}
	bWeaponDown = true;

	Combat->SetWeaponDrawn(!Combat->IsWeaponDrawn());
	ApplyAimPose();
}

void AUOPlayerCharacter::HandleWeaponReleased()
{
	bWeaponDown = false;
}

void AUOPlayerCharacter::HandleAimStarted()
{
	if (Combat && Combat->IsWeaponDrawn() && !Combat->IsAiming())
	{
		Combat->SetAiming(true);
		ApplyAimPose();
	}
}

void AUOPlayerCharacter::HandleAimCompleted()
{
	if (Combat)
	{
		Combat->SetAiming(false);
		ApplyAimPose();
	}
}

void AUOPlayerCharacter::HandleFirePressed()
{
	// One shot per press.
	if (bFireDown)
	{
		return;
	}
	bFireDown = true;

	if (Combat)
	{
		Combat->TryFire();
	}
}

void AUOPlayerCharacter::HandleFireReleased()
{
	bFireDown = false;
}

void AUOPlayerCharacter::HandleReloadPressed()
{
	if (Combat)
	{
		Combat->StartReload();
	}
}

void AUOPlayerCharacter::HandleSwitchWeaponPressed()
{
	// Only with a weapon already in hand, so the key does nothing surprising in the street.
	if (Combat && Combat->IsWeaponDrawn())
	{
		Combat->CycleWeapon();
	}
}

void AUOPlayerCharacter::ApplyProfile(const FUOCharacterProfile& Profile)
{
	UOPlaceholderMaterial::Tint(BodyMesh, FUOCharacterOptions::JacketColor(Profile.Jacket));
	if (Figure)
	{
		Figure->SetJacketColor(FUOCharacterOptions::JacketColor(Profile.Jacket));
	}
	UOPlaceholderMaterial::Tint(HeadMesh, FLinearColor(0.75f, 0.6f, 0.5f));
	UOPlaceholderMaterial::Tint(FacingMarker, FLinearColor(0.83f, 0.66f, 0.26f));
	UOPlaceholderMaterial::Tint(WeaponMesh, FLinearColor(0.02f, 0.02f, 0.02f));

	// The body hangs off the mesh component, whose origin is at the feet, so scaling it keeps the feet on the floor.
	const FVector2D Scale = FUOCharacterOptions::BuildScale(Profile.Build);
	GetMesh()->SetRelativeScale3D(FVector(Scale.X, Scale.X, Scale.Y));
}

void AUOPlayerCharacter::HolsterWeapon()
{
	if (Combat)
	{
		Combat->SetWeaponDrawn(false);
	}
	ApplyAimPose();
}

void AUOPlayerCharacter::ApplyAimPose()
{
	const bool bDrawn = Combat && Combat->IsWeaponDrawn();
	const bool bAiming = Combat && Combat->IsAiming();

	if (WeaponMesh)
	{
		WeaponMesh->SetVisibility(bDrawn);
	}
	if (Figure)
	{
		Figure->SetPose(bDrawn ? EUOFigurePose::Aiming : EUOFigurePose::Standing);
	}

	// While aiming the body turns with the camera and the camera pulls in over the shoulder.
	bUseControllerRotationYaw = bAiming;
	GetCharacterMovement()->bOrientRotationToMovement = !bAiming;
	if (CameraBoom)
	{
		CameraBoom->TargetArmLength = bAiming ? 210.0f : 380.0f;
		CameraBoom->SocketOffset = bAiming ? FVector(0.0, 70.0, 70.0) : FVector(0.0, 55.0, 65.0);
	}
	UpdateMoveSpeed();
}

void AUOPlayerCharacter::ResetInputState()
{
	bWeaponDown = false;
	bFireDown = false;
	if (Combat && Combat->IsAiming())
	{
		Combat->SetAiming(false);
		ApplyAimPose();
	}
	bPauseDown = false;
	bInteractDown = false;
	bCrouchDown = false;
	bJumpDown = false;
	bSprinting = false;
	bWalking = false;
	StopJumping();
	UpdateMoveSpeed();
}

void AUOPlayerCharacter::BlockInteractBriefly(float Seconds)
{
	if (const UWorld* World = GetWorld())
	{
		InteractBlockedUntil = World->GetTimeSeconds() + Seconds;
	}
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
	if (Combat && Combat->IsAiming())
	{
		// No running with the weapon up.
		Speed = FMath::Min(Speed, WalkSpeed * 1.4f);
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
	// Mouse. The mapping already negates Y so that mouse-up looks up.
	FUOUserSettings Settings;
	if (const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>())
	{
		Settings = GameInstance->GetUserSettings();
	}

	const FVector2D Axis = Value.Get<FVector2D>() * Settings.MouseSensitivity;
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Settings.bInvertMouseY ? -Axis.Y : Axis.Y);
}

void AUOPlayerCharacter::HandleLookStick(const FInputActionValue& Value)
{
	// Controller stick. Scaled by frame time so turning speed does not depend on frame rate.
	FUOUserSettings Settings;
	if (const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>())
	{
		Settings = GameInstance->GetUserSettings();
	}

	// Ignore tiny values so a slightly off-centre stick does not drift the camera.
	const FVector2D RawAxis = Value.Get<FVector2D>();
	if (RawAxis.SizeSquared() < 0.04)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const float DeltaSeconds = World ? World->GetDeltaSeconds() : 0.0f;
	const FVector2D Axis = RawAxis * (StickTurnRate * Settings.StickSensitivity * DeltaSeconds);

	// Confirmed in play on the owner's controller: the raw stick value looks the
	// wrong way, so it is negated unless the player turns "invert" on.
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Settings.bInvertStickY ? Axis.Y : -Axis.Y);
}

void AUOPlayerCharacter::HandleJumpStarted()
{
	if (bJumpDown)
	{
		return;
	}
	bJumpDown = true;

	if (bIsCrouched)
	{
		UnCrouch();
		return;
	}
	Jump();
}

void AUOPlayerCharacter::HandleJumpCompleted()
{
	bJumpDown = false;
	StopJumping();
}

void AUOPlayerCharacter::HandleSprintStarted()
{
	if (bSprinting)
	{
		return;
	}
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
	if (bWalking)
	{
		return;
	}
	bWalking = true;
	UpdateMoveSpeed();
}

void AUOPlayerCharacter::HandleWalkCompleted()
{
	bWalking = false;
	UpdateMoveSpeed();
}

void AUOPlayerCharacter::HandleCrouchPressed()
{
	if (bCrouchDown)
	{
		return;
	}
	bCrouchDown = true;

	if (bIsCrouched)
	{
		UnCrouch();
	}
	else if (GetCharacterMovement()->IsMovingOnGround())
	{
		Crouch();
	}
}

void AUOPlayerCharacter::HandleCrouchReleased()
{
	bCrouchDown = false;
}

void AUOPlayerCharacter::HandleInteractPressed()
{
	if (bInteractDown)
	{
		return;
	}
	bInteractDown = true;

	const UWorld* World = GetWorld();
	if (World && World->GetTimeSeconds() < InteractBlockedUntil)
	{
		return;
	}

	const bool bUsed = Interaction && Interaction->TryInteract();
	UE_LOG(LogUnderOath, Log, TEXT("Interact pressed: %s"), bUsed ? TEXT("used the focused object") : TEXT("nothing in reach"));
}

void AUOPlayerCharacter::HandleInteractReleased()
{
	bInteractDown = false;
}

void AUOPlayerCharacter::HandlePausePressed()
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

void AUOPlayerCharacter::HandlePauseReleased()
{
	bPauseDown = false;
}
