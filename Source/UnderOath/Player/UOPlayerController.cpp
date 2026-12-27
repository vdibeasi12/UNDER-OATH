#include "Player/UOPlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Core/UOGameInstance.h"
#include "Core/UOGameMode.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interaction/UOInteractionComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/UOPlayerCharacter.h"
#include "TimerManager.h"
#include "UI/UOHUD.h"
#include "UnderOath.h"
#include "Widgets/SWidget.h"

AUOPlayerController::AUOPlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AUOPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	if (PlayerCameraManager)
	{
		PlayerCameraManager->ViewPitchMin = -70.0f;
		PlayerCameraManager->ViewPitchMax = 55.0f;
	}

	// The HUD actor may not have begun play yet, so the menu is opened from Tick.
	bPendingMainMenu = true;
}

void AUOPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!IsLocalController())
	{
		return;
	}

	if (bPendingMainMenu && GetUOHUD())
	{
		bPendingMainMenu = false;
		OpenMainMenu();
	}

	if (!bMenuOpen)
	{
		RefreshPrompt();
		RefreshObjective(false);
	}
}

AUOHUD* AUOPlayerController::GetUOHUD() const
{
	return Cast<AUOHUD>(GetHUD());
}

void AUOPlayerController::ShowMenuInternal(bool bPauseMode)
{
	AUOHUD* HUD = GetUOHUD();
	if (!HUD)
	{
		return;
	}

	bMenuOpen = true;
	HUD->SetPrompt(FText::GetEmpty());
	HUD->ShowMenu(bPauseMode, HasSaveGame());

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(HUD->GetMenuWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;

	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->DisableInput(this);
	}
}

void AUOPlayerController::OpenMainMenu()
{
	ShowMenuInternal(false);
}

void AUOPlayerController::OpenPauseMenu()
{
	if (!bMenuOpen)
	{
		ShowMenuInternal(true);
	}
}

void AUOPlayerController::CloseMenu()
{
	if (AUOHUD* HUD = GetUOHUD())
	{
		HUD->HideMenu();
	}

	bMenuOpen = false;
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;

	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->EnableInput(this);
	}

	RefreshObjective(true);
}

void AUOPlayerController::StartNewGame()
{
	if (UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>())
	{
		GameInstance->StartNewGame();
	}

	FTransform Start(FRotator::ZeroRotator, FVector(0.0, 0.0, 120.0));
	if (const AUOGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AUOGameMode>() : nullptr)
	{
		Start = GameMode->GetPlayerStartTransform();
	}

	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->TeleportTo(Start.GetLocation(), Start.Rotator(), false, true);
	}
	SetControlRotation(Start.Rotator());

	CloseMenu();

	ShowMessage(
		FText::FromString(TEXT("BLACKRIDGE POLICE DEPARTMENT - 14TH PRECINCT")),
		FText::FromString(TEXT("First day on the Organized Crime Task Force. Head inside and get to know the building. Press E to interact.")),
		10.0f);
}

bool AUOPlayerController::ContinueGame()
{
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	if (!GameInstance)
	{
		return false;
	}

	FTransform PlayerTransform;
	FRotator SavedControlRotation;
	if (!GameInstance->LoadFromSlot(PlayerTransform, SavedControlRotation))
	{
		return false;
	}

	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->TeleportTo(PlayerTransform.GetLocation(), PlayerTransform.Rotator(), false, true);
	}
	SetControlRotation(SavedControlRotation);

	CloseMenu();
	return true;
}

bool AUOPlayerController::SaveCurrentGame()
{
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const APawn* ControlledPawn = GetPawn();
	if (!GameInstance || !ControlledPawn)
	{
		return false;
	}
	return GameInstance->SaveToSlot(ControlledPawn->GetActorTransform(), GetControlRotation());
}

bool AUOPlayerController::HasSaveGame() const
{
	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	return GameInstance && GameInstance->HasSaveGame();
}

void AUOPlayerController::QuitToDesktop()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void AUOPlayerController::ShowMessage(const FText& Title, const FText& Body, float Duration)
{
	if (AUOHUD* HUD = GetUOHUD())
	{
		HUD->ShowMessage(Title, Body);
	}
	else
	{
		UE_LOG(LogUnderOath, Warning, TEXT("ShowMessage: no HUD to show '%s' on."), *Title.ToString());
	}

	GetWorldTimerManager().ClearTimer(MessageTimer);
	if (Duration > 0.0f)
	{
		GetWorldTimerManager().SetTimer(MessageTimer, this, &AUOPlayerController::HideMessage, Duration, false);
	}
}

void AUOPlayerController::HideMessage()
{
	GetWorldTimerManager().ClearTimer(MessageTimer);
	if (AUOHUD* HUD = GetUOHUD())
	{
		HUD->HideMessage();
	}
}

void AUOPlayerController::RefreshPrompt()
{
	AUOHUD* HUD = GetUOHUD();
	if (!HUD)
	{
		return;
	}

	FText PromptText;
	if (const AUOPlayerCharacter* PlayerCharacter = Cast<AUOPlayerCharacter>(GetPawn()))
	{
		if (const UUOInteractionComponent* Interaction = PlayerCharacter->GetInteractionComponent())
		{
			const FText Verb = Interaction->GetFocusedPrompt();
			if (!Verb.IsEmpty())
			{
				PromptText = FText::Format(FText::FromString(TEXT("[E]  {0}")), Verb);
			}
		}
	}
	HUD->SetPrompt(PromptText);
}

void AUOPlayerController::RefreshObjective(bool bForce)
{
	AUOHUD* HUD = GetUOHUD();
	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	if (!HUD || !GameInstance)
	{
		return;
	}

	const int32 Found = GameInstance->GetState().Discoveries.Num();
	if (!bForce && Found == LastDiscoveryCount)
	{
		return;
	}
	LastDiscoveryCount = Found;

	int32 Total = 0;
	if (const AUOGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AUOGameMode>() : nullptr)
	{
		Total = GameMode->GetPointOfInterestCount();
	}

	if (Total > 0 && Found >= Total)
	{
		HUD->SetObjective(FText::FromString(TEXT("Orientation complete. You have seen everything in this build.")));
	}
	else
	{
		HUD->SetObjective(FText::Format(
			FText::FromString(TEXT("First day: get to know the precinct and the block ({0}/{1})")),
			FText::AsNumber(Found),
			FText::AsNumber(Total)));
	}
}
