#include "Player/UOPlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Core/UOGameInstance.h"
#include "Core/UOGameMode.h"
#include "Dialogue/UODialogueLibrary.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "EngineUtils.h"
#include "Interaction/UOInteractionComponent.h"
#include "Investigation/UOCaseLibrary.h"
#include "Investigation/UOEvidenceActor.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/UOPlayerCharacter.h"
#include "TimerManager.h"
#include "UI/SUOCaseFilePanel.h"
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
		if (!IsInDialogue() && !bCaseFileOpen)
		{
			RefreshPrompt();
		}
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

	if (IsInDialogue())
	{
		EndDialogue();
	}
	if (bCaseFileOpen)
	{
		CloseCaseFile();
	}

	bMenuOpen = true;
	HUD->SetPrompt(FText::GetEmpty());
	HUD->ShowMenu(bPauseMode, HasSaveGame());

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(HUD->GetMenuWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;

	ReleasePawnInput();
}

void AUOPlayerController::ReleasePawnInput()
{
	if (AUOPlayerCharacter* PlayerCharacter = Cast<AUOPlayerCharacter>(GetPawn()))
	{
		PlayerCharacter->ResetInputState();
	}
	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->DisableInput(this);
	}
}

bool AUOPlayerController::StartDialogue(FName DialogueId)
{
	AUOHUD* HUD = GetUOHUD();
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	if (!HUD || !GameInstance || bMenuOpen || bCaseFileOpen || IsInDialogue())
	{
		return false;
	}

	const UUODialogueLibrary* Library = GameInstance->GetSubsystem<UUODialogueLibrary>();
	const FUODialogue* Dialogue = Library ? Library->FindDialogue(DialogueId) : nullptr;
	if (!Dialogue)
	{
		UE_LOG(LogUnderOath, Warning, TEXT("Dialogue \"%s\" was not found in the library."), *DialogueId.ToString());
		return false;
	}

	ActiveDialogue = Dialogue;
	HideMessage();
	HUD->SetPrompt(FText::GetEmpty());

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(HUD->GetDialogueWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
	ReleasePawnInput();

	PresentDialogueNode(Dialogue->ResolveStart(GameInstance->GetState()));
	return true;
}

void AUOPlayerController::PresentDialogueNode(FName NodeId)
{
	AUOHUD* HUD = GetUOHUD();
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const FUODialogueNode* Node = ActiveDialogue ? ActiveDialogue->FindNode(NodeId) : nullptr;
	if (!HUD || !GameInstance || !Node)
	{
		EndDialogue();
		return;
	}

	ActiveDialogueNode = NodeId;
	FUOStateEffect::ApplyAll(Node->Effects, GameInstance->GetMutableState());

	VisibleChoiceIndices.Reset();
	TArray<FText> Responses;
	for (int32 Index = 0; Index < Node->Choices.Num(); ++Index)
	{
		const FUODialogueChoice& Choice = Node->Choices[Index];
		if (FUOStateCondition::AllPass(Choice.Conditions, GameInstance->GetState()))
		{
			VisibleChoiceIndices.Add(Index);
			Responses.Add(Choice.Text);
		}
	}

	if (Responses.Num() == 0)
	{
		Responses.Add(FText::FromString(Node->Next.IsNone() ? TEXT("Leave") : TEXT("Continue")));
	}

	HUD->ShowDialogue(Node->Speaker, Node->Text, Responses);
}

void AUOPlayerController::SelectDialogueResponse(int32 VisibleIndex)
{
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const FUODialogueNode* Node = ActiveDialogue ? ActiveDialogue->FindNode(ActiveDialogueNode) : nullptr;
	if (!GameInstance || !Node)
	{
		EndDialogue();
		return;
	}

	// No selectable choices: the single response on screen is Continue or Leave.
	if (VisibleChoiceIndices.Num() == 0)
	{
		PresentDialogueNode(Node->Next);
		return;
	}

	if (!VisibleChoiceIndices.IsValidIndex(VisibleIndex))
	{
		return;
	}

	// Copy what is needed first: presenting the next node rebuilds the list.
	const FUODialogueChoice& Choice = Node->Choices[VisibleChoiceIndices[VisibleIndex]];
	const FName NextNode = Choice.Next;
	FUOStateEffect::ApplyAll(Choice.Effects, GameInstance->GetMutableState());
	PresentDialogueNode(NextNode);
}

void AUOPlayerController::EndDialogue()
{
	if (!ActiveDialogue)
	{
		return;
	}

	ActiveDialogue = nullptr;
	ActiveDialogueNode = NAME_None;
	VisibleChoiceIndices.Reset();

	if (AUOHUD* HUD = GetUOHUD())
	{
		HUD->HideDialogue();
	}

	RestoreGameInput();
}

void AUOPlayerController::RestoreGameInput()
{
	if (bMenuOpen)
	{
		return;
	}

	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->EnableInput(this);
	}
	if (AUOPlayerCharacter* PlayerCharacter = Cast<AUOPlayerCharacter>(GetPawn()))
	{
		PlayerCharacter->BlockInteractBriefly();
	}
}

void AUOPlayerController::OpenCaseFile()
{
	AUOHUD* HUD = GetUOHUD();
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	if (!HUD || !GameInstance || bMenuOpen || bCaseFileOpen || IsInDialogue())
	{
		return;
	}

	const FUOPersistentState& State = GameInstance->GetState();

	TArray<FUOCaseView> CaseViews;
	if (const UUOCaseLibrary* Library = GameInstance->GetSubsystem<UUOCaseLibrary>())
	{
		for (const FUOCaseDef& CaseDef : Library->GetCases())
		{
			if (!FUOStateCondition::AllPass(CaseDef.Conditions, State))
			{
				continue;
			}

			FUOCaseView View;
			View.Title = CaseDef.Title;
			View.Summary = CaseDef.Summary;
			View.TotalEvidence = CaseDef.Evidence.Num();
			for (const FUOEvidenceDef& Item : CaseDef.Evidence)
			{
				if (State.HasEvidence(Item.Id))
				{
					FUOEvidenceView ItemView;
					ItemView.Name = Item.Name;
					ItemView.Description = Item.Description;
					View.Collected.Add(ItemView);
				}
			}
			CaseViews.Add(View);
		}
	}

	static const TCHAR* StatLabels[] =
	{
		TEXT("Police Integrity"),
		TEXT("Criminal Influence"),
		TEXT("Department Trust"),
		TEXT("Public Reputation"),
		TEXT("Internal Affairs Suspicion"),
		TEXT("Undercover Trust"),
		TEXT("Partner Loyalty"),
		TEXT("Witness Confidence")
	};
	static_assert(UE_ARRAY_COUNT(StatLabels) == static_cast<int32>(EUOReputationStat::Count), "Keep the label table in step with EUOReputationStat.");

	TArray<FUOStatView> StatViews;
	const int32 StatCount = static_cast<int32>(EUOReputationStat::Count);
	for (int32 Index = 0; Index < StatCount; ++Index)
	{
		FUOStatView StatView;
		StatView.Label = FText::FromString(StatLabels[Index]);
		StatView.Value = State.GetReputation(static_cast<EUOReputationStat>(Index));
		StatViews.Add(StatView);
	}

	bCaseFileOpen = true;
	HideMessage();
	HUD->SetPrompt(FText::GetEmpty());
	HUD->ShowCaseFile(CaseViews, StatViews, State.DecisionHistory.Num());

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(HUD->GetCaseFileWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
	ReleasePawnInput();
}

void AUOPlayerController::CloseCaseFile()
{
	if (!bCaseFileOpen)
	{
		return;
	}

	bCaseFileOpen = false;
	if (AUOHUD* HUD = GetUOHUD())
	{
		HUD->HideCaseFile();
	}
	RestoreGameInput();
}

void AUOPlayerController::RefreshWorldFromState()
{
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AUOEvidenceActor> It(World); It; ++It)
		{
			It->RefreshFromState();
		}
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
	RefreshWorldFromState();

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
	RefreshWorldFromState();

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
