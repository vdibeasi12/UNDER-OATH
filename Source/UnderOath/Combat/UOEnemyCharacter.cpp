#include "Combat/UOEnemyCharacter.h"
#include "Combat/UOCombatComponent.h"
#include "Figures/UOHumanFigureComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/UOGameInstance.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/UOPlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "UnderOath.h"
#include "World/UOAmbientLife.h"
#include "World/UOPlaceholderMaterial.h"

namespace
{
	const float EnemyHalfHeight = 88.0f;
	const float EnemyRadius = 34.0f;
}

AUOEnemyCharacter::AUOEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(EnemyRadius, EnemyHalfHeight);
	// Shots are traced on the visibility channel, which pawns normally ignore.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = false;
	Movement->MaxWalkSpeed = MoveSpeed;
	// This pawn has no controller; it is driven from Tick.
	Movement->bRunPhysicsWithNoController = true;

	GetMesh()->SetRelativeLocation(FVector(0.0, 0.0, -EnemyHalfHeight));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetMesh());
	BodyMesh->SetStaticMesh(CylinderFinder.Object);
	BodyMesh->SetRelativeScale3D(FVector(0.6, 0.6, 1.4));
	BodyMesh->SetRelativeLocation(FVector(0.0, 0.0, 70.0));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(GetMesh());
	HeadMesh->SetStaticMesh(SphereFinder.Object);
	HeadMesh->SetRelativeScale3D(FVector(0.34, 0.34, 0.34));
	HeadMesh->SetRelativeLocation(FVector(0.0, 0.0, 157.0));
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BodyMesh->SetVisibility(false);
	HeadMesh->SetVisibility(false);
	Figure = CreateDefaultSubobject<UUOHumanFigureComponent>(TEXT("Figure"));
	Figure->SetupAttachment(GetMesh());

	// A dark bar held out in front: the gun, and which way they are facing.
	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(GetMesh());
	WeaponMesh->SetStaticMesh(CubeFinder.Object);
	WeaponMesh->SetRelativeScale3D(FVector(0.45, 0.07, 0.09));
	WeaponMesh->SetRelativeLocation(FVector(70.0, 27.0, 150.0));
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	DisplayName = FText::FromString(TEXT("gunman"));
}

void AUOEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	StartLocation = GetActorLocation();
	StartRotation = GetActorRotation();
	bStartCaptured = true;

	UOPlaceholderMaterial::Tint(HeadMesh, FLinearColor(0.75f, 0.6f, 0.5f));
	UOPlaceholderMaterial::Tint(WeaponMesh, FLinearColor(0.02f, 0.02f, 0.02f));
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;

	ResetFromState();
}

bool AUOEnemyCharacter::HasFlag(FName Flag) const
{
	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	return !Flag.IsNone() && GameInstance && GameInstance->GetState().HasDiscovery(Flag);
}

void AUOEnemyCharacter::SetFlag(FName Flag) const
{
	if (Flag.IsNone())
	{
		return;
	}
	if (UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>())
	{
		GameInstance->RecordDiscovery(Flag);
	}
}

void AUOEnemyCharacter::SetPresentInWorld(bool bPresent)
{
	SetActorHiddenInGame(!bPresent);
	SetActorEnableCollision(bPresent);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->StopMovementImmediately();
	if (bPresent)
	{
		Movement->SetMovementMode(MOVE_Walking);
	}
	else
	{
		// No collision while hidden, so switch movement off or it would fall through the floor.
		Movement->DisableMovement();
	}
}

void AUOEnemyCharacter::ResetFromState()
{
	if (!bStartCaptured)
	{
		return;
	}

	SetActorLocationAndRotation(StartLocation, StartRotation, false, nullptr, ETeleportType::TeleportPhysics);
	Health = MaxHealth;
	ShotTimer = FMath::FRandRange(0.8f, 1.6f);
	bDefeated = false;

	if (bPooled)
	{
		EnterState(EUOEnemyState::Gone);
		return;
	}

	if (HasFlag(ClearedDiscovery))
	{
		EnterState(EUOEnemyState::Gone);
	}
	else if (ActivateDiscovery.IsNone() || HasFlag(ActivateDiscovery))
	{
		EnterState(EUOEnemyState::Guarding);
	}
	else
	{
		EnterState(EUOEnemyState::Dormant);
	}
}

void AUOEnemyCharacter::Deploy(const FVector& Location, FName InGroup, const FText& InName)
{
	StartLocation = Location;
	StartRotation = FRotator::ZeroRotator;
	bStartCaptured = true;
	GroupId = InGroup;
	DisplayName = InName;
	Health = MaxHealth;
	ShotTimer = FMath::FRandRange(0.8f, 1.6f);
	bDefeated = false;

	SetActorLocationAndRotation(StartLocation, StartRotation, false, nullptr, ETeleportType::TeleportPhysics);
	EnterState(EUOEnemyState::Guarding);
}

void AUOEnemyCharacter::Retire()
{
	if (EnemyState != EUOEnemyState::Gone)
	{
		EnterState(EUOEnemyState::Gone);
	}
}

void AUOEnemyCharacter::EnterState(EUOEnemyState NewState)
{
	EnemyState = NewState;

	const bool bPresent = NewState != EUOEnemyState::Dormant && NewState != EUOEnemyState::Gone;
	SetPresentInWorld(bPresent);

	// Pale when they have given up, so it is obvious who must not be shot.
	UOPlaceholderMaterial::Tint(BodyMesh, NewState == EUOEnemyState::Surrendered ? FLinearColor(0.85f, 0.85f, 0.8f) : BodyColor);
	if (Figure)
	{
		// Hands in the air says it better than a change of colour, so the jacket keeps its colour.
		Figure->SetJacketColor(BodyColor);
		Figure->SetPose(NewState == EUOEnemyState::Surrendered ? EUOFigurePose::HandsUp : EUOFigurePose::Aiming);
	}
	if (WeaponMesh)
	{
		WeaponMesh->SetVisibility(NewState != EUOEnemyState::Surrendered);
	}
}

bool AUOEnemyCharacter::CanSee(const AActor* Target) const
{
	const UWorld* World = GetWorld();
	if (!World || !Target)
	{
		return false;
	}

	const FVector Eyes = GetActorLocation() + FVector(0.0, 0.0, 60.0);
	const FVector TargetPoint = Target->GetActorLocation() + FVector(0.0, 0.0, 30.0);

	FCollisionQueryParams Params(FName(TEXT("UOEnemySight")), false, this);
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, Eyes, TargetPoint, ECC_Visibility, Params))
	{
		return true;
	}
	return Hit.GetActor() == Target;
}

int32 AUOEnemyCharacter::CountGroupStillFighting() const
{
	int32 Count = 0;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AUOEnemyCharacter> It(World); It; ++It)
		{
			if (It->GroupId == GroupId && (It->EnemyState == EUOEnemyState::Guarding || It->EnemyState == EUOEnemyState::Fighting))
			{
				++Count;
			}
		}
	}
	return Count;
}

void AUOEnemyCharacter::AlertGroup()
{
	UWorld* World = GetWorld();
	if (!World || GroupId.IsNone())
	{
		return;
	}
	for (TActorIterator<AUOEnemyCharacter> It(World); It; ++It)
	{
		if (It->GroupId == GroupId && It->EnemyState == EUOEnemyState::Guarding)
		{
			It->EnterState(EUOEnemyState::Fighting);
		}
	}
}

void AUOEnemyCharacter::CheckGroupCleared()
{
	UWorld* World = GetWorld();
	if (!World || ClearedDiscovery.IsNone())
	{
		return;
	}

	for (TActorIterator<AUOEnemyCharacter> It(World); It; ++It)
	{
		const bool bSameGroup = GroupId.IsNone() ? *It == this : It->GroupId == GroupId;
		if (bSameGroup && It->EnemyState != EUOEnemyState::Gone && It->EnemyState != EUOEnemyState::Dormant)
		{
			return;
		}
	}
	SetFlag(ClearedDiscovery);
	UE_LOG(LogUnderOath, Log, TEXT("Enemy group %s cleared."), *GroupId.ToString());
}

void AUOEnemyCharacter::TakeShot(float Damage)
{
	if (EnemyState == EUOEnemyState::Dormant || EnemyState == EUOEnemyState::Gone)
	{
		return;
	}

	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();

	if (EnemyState == EUOEnemyState::Surrendered)
	{
		// Shooting someone with their hands up is not a fight. It goes on the record.
		if (GameInstance)
		{
			GameInstance->RecordDiscovery(TEXT("force_shot_surrendered"));
			GameInstance->ModifyReputation(EUOReputationStat::PoliceIntegrity, -10);
			GameInstance->ModifyReputation(EUOReputationStat::InternalAffairsSuspicion, 10);
			GameInstance->ModifyReputation(EUOReputationStat::PublicReputation, -5);
		}
		if (AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			PlayerController->ShowMessage(
				FText::FromString(TEXT("YOU SHOT A SURRENDERING SUSPECT")),
				FText::Format(FText::FromString(TEXT("The {0} had given up. This will be in the report.")), DisplayName),
				8.0f);
		}
		bDefeated = true;
		EnterState(EUOEnemyState::Gone);
		CheckGroupCleared();
		return;
	}

	Health -= Damage;
	if (EnemyState == EUOEnemyState::Guarding)
	{
		EnterState(EUOEnemyState::Fighting);
	}
	AlertGroup();

	if (Health <= 0.0f)
	{
		bDefeated = true;
		EnterState(EUOEnemyState::Gone);
		CheckGroupCleared();
		return;
	}

	// Badly hurt, or the last one standing: some of them give up.
	const bool bBadlyHurt = Health <= MaxHealth * 0.4f;
	const bool bAlone = CountGroupStillFighting() <= 1;
	if ((bBadlyHurt && FMath::FRand() < 0.6f) || (bAlone && bBadlyHurt))
	{
		EnterState(EUOEnemyState::Surrendered);
		if (AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			PlayerController->ShowMessage(
				FText::FromString(TEXT("HE'S GIVING UP")),
				FText::Format(FText::FromString(TEXT("The {0} has dropped his weapon. Walk up and arrest him.")), DisplayName),
				6.0f);
		}
	}
}

void AUOEnemyCharacter::TakeTaser()
{
	if (EnemyState == EUOEnemyState::Dormant || EnemyState == EUOEnemyState::Gone)
	{
		return;
	}

	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));

	if (EnemyState == EUOEnemyState::Surrendered)
	{
		// He had already given up. Not a shooting, but not nothing either.
		if (GameInstance)
		{
			GameInstance->RecordDiscovery(TEXT("force_tased_surrendered"));
			GameInstance->ModifyReputation(EUOReputationStat::PoliceIntegrity, -3);
			GameInstance->ModifyReputation(EUOReputationStat::InternalAffairsSuspicion, 3);
		}
		if (PlayerController)
		{
			PlayerController->ShowMessage(
				FText::FromString(TEXT("HE HAD ALREADY GIVEN UP")),
				FText::Format(FText::FromString(TEXT("You used the taser on a {0} with his hands up. That goes in the report too.")), DisplayName),
				7.0f);
		}
		return;
	}

	// The others see it happen.
	AlertGroup();
	EnterState(EUOEnemyState::Surrendered);
	if (GameInstance)
	{
		GameInstance->RecordDiscovery(TEXT("force_used_taser"));
	}
	if (PlayerController)
	{
		PlayerController->ShowMessage(
			FText::FromString(TEXT("TASER HIT")),
			FText::Format(FText::FromString(TEXT("The {0} is on the ground and not getting up. Walk up and arrest him.")), DisplayName),
			6.0f);
	}
}

void AUOEnemyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Come into the scene when the story says so.
	if (EnemyState == EUOEnemyState::Dormant)
	{
		if (!ActivateDiscovery.IsNone() && HasFlag(ActivateDiscovery) && !HasFlag(ClearedDiscovery))
		{
			EnterState(EUOEnemyState::Guarding);
		}
		return;
	}
	if (EnemyState == EUOEnemyState::Gone || EnemyState == EUOEnemyState::Surrendered)
	{
		return;
	}
	if (EnemyState == EUOEnemyState::Guarding && HasFlag(ClearedDiscovery))
	{
		// The story has moved on without a fight; he is no longer here.
		EnterState(EUOEnemyState::Gone);
		return;
	}

	AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	APawn* TargetPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!TargetPawn || PlayerController->IsModalOpen())
	{
		return;
	}

	FVector ToTarget = TargetPawn->GetActorLocation() - GetActorLocation();
	ToTarget.Z = 0.0;
	const float Distance = static_cast<float>(ToTarget.Size());
	const FVector Direction = Distance > 1.0f ? ToTarget / Distance : GetActorForwardVector();
	const bool bSees = Distance <= SightRange * (EnemyState == EUOEnemyState::Fighting ? 2.0f : 1.0f) && CanSee(TargetPawn);

	if (EnemyState == EUOEnemyState::Guarding)
	{
		if (bSees && !bFights)
		{
			if (Distance <= GiveUpRange)
			{
				EnterState(EUOEnemyState::Surrendered);
				PlayerController->ShowMessage(
					FText::FromString(TEXT("HANDS UP")),
					FText::Format(FText::FromString(TEXT("The {0} sees the badge and puts his hands up. Walk up and arrest him.")), DisplayName),
					6.0f);
			}
			return;
		}
		if (bSees)
		{
			EnterState(EUOEnemyState::Fighting);
			AlertGroup();
		}
		return;
	}

	// Fighting: face the detective, close to range, sidestep a little, and shoot.
	SetActorRotation(FRotator(0.0, Direction.Rotation().Yaw, 0.0));

	if (Distance > PreferredRange || !bSees)
	{
		AddMovementInput(Direction, 1.0f);
	}
	else
	{
		StrafePhase += DeltaSeconds * 1.3f;
		const FVector Side(-Direction.Y, Direction.X, 0.0);
		AddMovementInput(Side, FMath::Sin(StrafePhase) * 0.6f);
	}

	ShotTimer -= DeltaSeconds;
	if (ShotTimer <= 0.0f && bSees)
	{
		ShotTimer = FMath::FRandRange(1.0f, 1.9f);
		AUOAmbientLife::ReportGunshot(this, GetActorLocation());

		UUOCombatComponent* TargetCombat = PlayerController->GetPlayerCombat();
		const ACharacter* TargetCharacter = Cast<ACharacter>(TargetPawn);
		const bool bCrouched = TargetCharacter && TargetCharacter->bIsCrouched;
		const bool bMovingFast = TargetPawn->GetVelocity().SizeSquared2D() > FMath::Square(450.0);
		const bool bHits = FMath::FRand() < FUOCombatMath::EnemyHitChance(Distance, bCrouched, bMovingFast);

		const FVector Muzzle = GetActorLocation() + FVector(0.0, 0.0, 40.0) + Direction * 60.0;
		FVector Impact = TargetPawn->GetActorLocation() + FVector(0.0, 0.0, 30.0);
		if (!bHits)
		{
			Impact += FVector(FMath::FRandRange(-90.0f, 90.0f), FMath::FRandRange(-90.0f, 90.0f), FMath::FRandRange(40.0f, 140.0f));
		}
		if (UWorld* World = GetWorld())
		{
			DrawDebugLine(World, Muzzle, Impact, bHits ? FColor(255, 70, 50) : FColor(255, 170, 90), false, 0.1f, 0, 2.0f);
		}

		if (bHits && TargetCombat)
		{
			// A car body takes some of it.
			const float Dealt = PlayerController->IsDriving() ? ShotDamage * 0.5f : ShotDamage;
			if (TargetCombat->ApplyDamage(Dealt))
			{
				PlayerController->HandlePlayerDowned();
			}
		}
	}
}

FText AUOEnemyCharacter::GetInteractionPrompt_Implementation() const
{
	return FText::Format(FText::FromString(TEXT("Arrest the {0}")), DisplayName);
}

bool AUOEnemyCharacter::CanInteract_Implementation(AActor* Interactor) const
{
	return EnemyState == EUOEnemyState::Surrendered;
}

void AUOEnemyCharacter::Interact_Implementation(AActor* Interactor)
{
	if (EnemyState != EUOEnemyState::Surrendered)
	{
		return;
	}

	if (UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>())
	{
		GameInstance->RecordDiscovery(TEXT("force_made_arrest"));
		GameInstance->ModifyReputation(EUOReputationStat::DepartmentTrust, 1);
		GameInstance->ModifyReputation(EUOReputationStat::PoliceIntegrity, 1);
	}
	if (AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PlayerController->ShowMessage(
			FText::FromString(TEXT("ARRESTED")),
			FText::Format(FText::FromString(TEXT("The {0} is cuffed and on his way to holding.")), DisplayName),
			5.0f);
	}
	bDefeated = true;
	EnterState(EUOEnemyState::Gone);
	CheckGroupCleared();
}
