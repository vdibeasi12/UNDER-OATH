#include "Investigation/UOSuspectCharacter.h"
#include "Figures/UOHumanFigureComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/UOGameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/UOPlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "UnderOath.h"
#include "World/UOPlaceholderMaterial.h"

namespace
{
	const float SuspectHalfHeight = 88.0f;
	const float SuspectRadius = 34.0f;
	const float SuspectWaypointReach = 150.0f;
}

AUOSuspectCharacter::AUOSuspectCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(SuspectRadius, SuspectHalfHeight);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0, 540.0, 0.0);
	Movement->MaxWalkSpeed = FleeSpeed;
	// This pawn has no controller; it is driven from Tick.
	Movement->bRunPhysicsWithNoController = true;

	GetMesh()->SetRelativeLocation(FVector(0.0, 0.0, -SuspectHalfHeight));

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

	BodyMesh->SetVisibility(false);
	HeadMesh->SetVisibility(false);
	Figure = CreateDefaultSubobject<UUOHumanFigureComponent>(TEXT("Figure"));
	Figure->SetupAttachment(GetMesh());
	Figure->SetJacketColor(FLinearColor(0.45f, 0.08f, 0.06f));

	DisplayName = FText::FromString(TEXT("Suspect"));
}

void AUOSuspectCharacter::BeginPlay()
{
	Super::BeginPlay();

	UOPlaceholderMaterial::Tint(BodyMesh, FLinearColor(0.45f, 0.08f, 0.06f));
	UOPlaceholderMaterial::Tint(HeadMesh, FLinearColor(0.78f, 0.62f, 0.5f));

	StartLocation = GetActorLocation();
	StartRotation = GetActorRotation();
	bStartCaptured = true;

	ResetFromState();
}

bool AUOSuspectCharacter::HasFlag(FName Flag) const
{
	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	return !Flag.IsNone() && GameInstance && GameInstance->GetState().HasDiscovery(Flag);
}

void AUOSuspectCharacter::SetFlag(FName Flag) const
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

void AUOSuspectCharacter::SetPresentInWorld(bool bPresent)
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

void AUOSuspectCharacter::ResetFromState()
{
	if (!bStartCaptured)
	{
		return;
	}

	WaypointIndex = 0;
	SetActorLocationAndRotation(StartLocation, StartRotation, false, nullptr, ETeleportType::TeleportPhysics);

	if (HasFlag(ResolvedDiscovery))
	{
		EnterState(EUOSuspectState::Gone);
	}
	else if (ActivateDiscovery.IsNone() || HasFlag(ActivateDiscovery))
	{
		// A save made mid-chase restarts the encounter from the beginning.
		EnterState(EUOSuspectState::Waiting);
	}
	else
	{
		EnterState(EUOSuspectState::Dormant);
	}
}

void AUOSuspectCharacter::EnterState(EUOSuspectState NewState)
{
	SuspectState = NewState;

	switch (NewState)
	{
	case EUOSuspectState::Dormant:
	case EUOSuspectState::Gone:
		SetPresentInWorld(false);
		break;
	case EUOSuspectState::Waiting:
		SetPresentInWorld(true);
		break;
	case EUOSuspectState::Fleeing:
	case EUOSuspectState::Hunting:
		GetCharacterMovement()->MaxWalkSpeed = FleeSpeed;
		break;
	case EUOSuspectState::Caught:
		GetCharacterMovement()->StopMovementImmediately();
		break;
	default:
		break;
	}
}

void AUOSuspectCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (SuspectState == EUOSuspectState::Gone)
	{
		return;
	}

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	AUOPlayerController* PlayerController = PlayerPawn ? Cast<AUOPlayerController>(PlayerPawn->GetController()) : nullptr;
	if (!PlayerPawn || !PlayerController)
	{
		return;
	}

	// Nothing moves while a menu, conversation or review screen is up.
	if (PlayerController->IsModalOpen())
	{
		return;
	}

	if (HasFlag(ResolvedDiscovery))
	{
		EnterState(EUOSuspectState::Gone);
		return;
	}

	const FVector PlayerLocation = PlayerPawn->GetActorLocation();
	const float Distance = static_cast<float>(FVector::Dist2D(PlayerLocation, GetActorLocation()));

	switch (SuspectState)
	{
	case EUOSuspectState::Dormant:
		if (ActivateDiscovery.IsNone() || HasFlag(ActivateDiscovery))
		{
			EnterState(EUOSuspectState::Waiting);
		}
		break;

	case EUOSuspectState::Waiting:
		if (Distance <= NoticeDistance)
		{
			EnterState(bHuntsPlayer ? EUOSuspectState::Hunting : EUOSuspectState::Fleeing);

			const FText DefaultTitle = FText::FromString(bHuntsPlayer ? TEXT("YOU'VE BEEN MADE") : TEXT("HE'S RUNNING"));
			const FText DefaultBody = bHuntsPlayer
				? FText::Format(FText::FromString(TEXT("{0} is coming for you. Sprint.")), DisplayName)
				: FText::Format(FText::FromString(TEXT("{0} bolts. Hold Shift or RB to sprint and run him down.")), DisplayName);
			PlayerController->ShowMessage(
				AlertTitle.IsEmpty() ? DefaultTitle : AlertTitle,
				AlertBody.IsEmpty() ? DefaultBody : AlertBody,
				7.0f);
			UE_LOG(LogUnderOath, Log, TEXT("Suspect %s started %s."), *GetName(), bHuntsPlayer ? TEXT("hunting") : TEXT("fleeing"));
		}
		break;

	case EUOSuspectState::Hunting:
		if (Distance <= CatchDistance)
		{
			SetFlag(CaughtDiscovery);
			SetFlag(ResolvedDiscovery);
			EnterState(EUOSuspectState::Gone);
			UE_LOG(LogUnderOath, Log, TEXT("Hunter %s reached the player."), *GetName());
			PlayerController->ShowMessage(
				HunterCaughtTitle.IsEmpty() ? FText::FromString(TEXT("THEY CAUGHT UP WITH YOU")) : HunterCaughtTitle,
				HunterCaughtBody.IsEmpty() ? FText::FromString(TEXT("You take a beating before they scatter.")) : HunterCaughtBody,
				10.0f);
		}
		else
		{
			FVector ToPlayer = PlayerLocation - GetActorLocation();
			ToPlayer.Z = 0.0;
			AddMovementInput(ToPlayer.GetSafeNormal(), 1.0f);
		}
		break;

	case EUOSuspectState::Fleeing:
		if (Distance <= CatchDistance)
		{
			EnterState(EUOSuspectState::Caught);
			SetFlag(CaughtDiscovery);
			UE_LOG(LogUnderOath, Log, TEXT("Suspect %s was caught."), *GetName());
			PlayerController->HideMessage();
			if (CaughtDialogueId.IsNone() || !PlayerController->StartDialogue(CaughtDialogueId))
			{
				PlayerController->ShowMessage(
					FText::FromString(TEXT("SUSPECT STOPPED")),
					FText::Format(FText::FromString(TEXT("{0} gives up. Press E to talk to him.")), DisplayName),
					8.0f);
			}
		}
		else
		{
			TickFleeing(PlayerLocation);
		}
		break;

	default:
		break;
	}
}

void AUOSuspectCharacter::TickFleeing(const FVector& PlayerLocation)
{
	if (!FleeWaypoints.IsValidIndex(WaypointIndex))
	{
		// Out of route: the suspect got away.
		SetFlag(EscapedDiscovery);
		SetFlag(ResolvedDiscovery);
		EnterState(EUOSuspectState::Gone);
		UE_LOG(LogUnderOath, Log, TEXT("Suspect %s escaped."), *GetName());

		const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
		if (AUOPlayerController* PlayerController = PlayerPawn ? Cast<AUOPlayerController>(PlayerPawn->GetController()) : nullptr)
		{
			PlayerController->ShowMessage(
				FText::FromString(TEXT("SUSPECT ESCAPED")),
				FText::Format(FText::FromString(TEXT("{0} is gone. You will have to work the case without him.")), DisplayName),
				9.0f);
		}
		return;
	}

	FVector ToWaypoint = FleeWaypoints[WaypointIndex] - GetActorLocation();
	ToWaypoint.Z = 0.0;
	if (ToWaypoint.SizeSquared() <= FMath::Square(SuspectWaypointReach))
	{
		++WaypointIndex;
		return;
	}

	AddMovementInput(ToWaypoint.GetSafeNormal(), 1.0f);
}

FText AUOSuspectCharacter::GetInteractionPrompt_Implementation() const
{
	return FText::Format(FText::FromString(TEXT("Talk to {0}")), DisplayName);
}

bool AUOSuspectCharacter::CanInteract_Implementation(AActor* Interactor) const
{
	// Only once run down; before that he will not stand still to chat.
	return SuspectState == EUOSuspectState::Caught && !HasFlag(ResolvedDiscovery);
}

void AUOSuspectCharacter::Interact_Implementation(AActor* Interactor)
{
	const APawn* Pawn = Cast<APawn>(Interactor);
	AUOPlayerController* PlayerController = Pawn ? Cast<AUOPlayerController>(Pawn->GetController()) : nullptr;
	if (PlayerController && !CaughtDialogueId.IsNone())
	{
		PlayerController->StartDialogue(CaughtDialogueId);
	}
}
