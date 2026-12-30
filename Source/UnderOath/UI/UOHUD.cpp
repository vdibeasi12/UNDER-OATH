#include "UI/UOHUD.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Player/UOPlayerController.h"
#include "UI/SUOCaseFilePanel.h"
#include "UI/SUODialoguePanel.h"
#include "UI/SUOHudOverlay.h"
#include "UI/SUOMainMenu.h"
#include "UI/SUOMissionResultPanel.h"

void AUOHUD::BeginPlay()
{
	Super::BeginPlay();
	EnsureWidgets();
}

void AUOHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UGameViewportClient* Viewport = World->GetGameViewport())
		{
			if (Overlay.IsValid())
			{
				Viewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
			}
			if (Menu.IsValid())
			{
				Viewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
			}
			if (DialoguePanel.IsValid())
			{
				Viewport->RemoveViewportWidgetContent(DialoguePanel.ToSharedRef());
			}
			if (CaseFilePanel.IsValid())
			{
				Viewport->RemoveViewportWidgetContent(CaseFilePanel.ToSharedRef());
			}
			if (MissionResultPanel.IsValid())
			{
				Viewport->RemoveViewportWidgetContent(MissionResultPanel.ToSharedRef());
			}
		}
	}
	Overlay.Reset();
	Menu.Reset();
	DialoguePanel.Reset();
	CaseFilePanel.Reset();
	MissionResultPanel.Reset();

	Super::EndPlay(EndPlayReason);
}

void AUOHUD::EnsureWidgets()
{
	if (Overlay.IsValid() && Menu.IsValid() && DialoguePanel.IsValid() && CaseFilePanel.IsValid() && MissionResultPanel.IsValid())
	{
		return;
	}

	UWorld* World = GetWorld();
	UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
	if (!Viewport)
	{
		return;
	}

	if (!Overlay.IsValid())
	{
		SAssignNew(Overlay, SUOHudOverlay).OwnerController(TWeakObjectPtr<APlayerController>(GetOwningPlayerController()));
		Viewport->AddViewportWidgetContent(Overlay.ToSharedRef(), 0);
	}

	if (!DialoguePanel.IsValid())
	{
		TWeakObjectPtr<AUOPlayerController> PanelOwner = Cast<AUOPlayerController>(GetOwningPlayerController());
		SAssignNew(DialoguePanel, SUODialoguePanel).OwnerController(PanelOwner);
		DialoguePanel->SetVisibility(EVisibility::Collapsed);
		Viewport->AddViewportWidgetContent(DialoguePanel.ToSharedRef(), 5);
	}

	if (!CaseFilePanel.IsValid())
	{
		TWeakObjectPtr<AUOPlayerController> CaseFileOwner = Cast<AUOPlayerController>(GetOwningPlayerController());
		SAssignNew(CaseFilePanel, SUOCaseFilePanel).OwnerController(CaseFileOwner);
		CaseFilePanel->SetVisibility(EVisibility::Collapsed);
		Viewport->AddViewportWidgetContent(CaseFilePanel.ToSharedRef(), 6);
	}

	if (!MissionResultPanel.IsValid())
	{
		TWeakObjectPtr<AUOPlayerController> ResultOwner = Cast<AUOPlayerController>(GetOwningPlayerController());
		SAssignNew(MissionResultPanel, SUOMissionResultPanel).OwnerController(ResultOwner);
		MissionResultPanel->SetVisibility(EVisibility::Collapsed);
		Viewport->AddViewportWidgetContent(MissionResultPanel.ToSharedRef(), 7);
	}

	if (!Menu.IsValid())
	{
		TWeakObjectPtr<AUOPlayerController> MenuOwner = Cast<AUOPlayerController>(GetOwningPlayerController());
		SAssignNew(Menu, SUOMainMenu).OwnerController(MenuOwner);
		Menu->SetVisibility(EVisibility::Collapsed);
		Viewport->AddViewportWidgetContent(Menu.ToSharedRef(), 10);
	}
}

void AUOHUD::ShowMenu(bool bPauseMode, bool bHasSave)
{
	EnsureWidgets();
	if (Menu.IsValid())
	{
		Menu->SetMode(bPauseMode, bHasSave);
		Menu->SetVisibility(EVisibility::Visible);
	}
	if (Overlay.IsValid())
	{
		Overlay->SetVisibility(EVisibility::Collapsed);
	}
}

void AUOHUD::HideMenu()
{
	if (Menu.IsValid())
	{
		Menu->SetVisibility(EVisibility::Collapsed);
	}
	if (Overlay.IsValid())
	{
		Overlay->SetVisibility(EVisibility::HitTestInvisible);
	}
}

void AUOHUD::ShowDialogue(const FText& Speaker, const FText& Body, const TArray<FText>& Responses)
{
	EnsureWidgets();
	if (DialoguePanel.IsValid())
	{
		DialoguePanel->SetView(Speaker, Body, Responses);
		DialoguePanel->SetVisibility(EVisibility::Visible);
	}
}

void AUOHUD::HideDialogue()
{
	if (DialoguePanel.IsValid())
	{
		DialoguePanel->SetVisibility(EVisibility::Collapsed);
	}
}

TSharedPtr<SWidget> AUOHUD::GetDialogueWidget()
{
	EnsureWidgets();
	return DialoguePanel;
}

void AUOHUD::ShowCaseFile(const TArray<FUOCaseView>& Cases, const TArray<FUOStatView>& Stats, const TArray<FUOOrgView>& Organizations, int32 DecisionCount)
{
	EnsureWidgets();
	if (CaseFilePanel.IsValid())
	{
		CaseFilePanel->SetContent(Cases, Stats, Organizations, DecisionCount);
		CaseFilePanel->SetVisibility(EVisibility::Visible);
	}
	if (Overlay.IsValid())
	{
		Overlay->SetVisibility(EVisibility::Collapsed);
	}
}

void AUOHUD::HideCaseFile()
{
	if (CaseFilePanel.IsValid())
	{
		CaseFilePanel->SetVisibility(EVisibility::Collapsed);
	}
	if (Overlay.IsValid() && (!Menu.IsValid() || Menu->GetVisibility() != EVisibility::Visible))
	{
		Overlay->SetVisibility(EVisibility::HitTestInvisible);
	}
}

TSharedPtr<SWidget> AUOHUD::GetCaseFileWidget()
{
	EnsureWidgets();
	return CaseFilePanel;
}

void AUOHUD::ShowMissionResult(const FUOMissionResultView& View)
{
	EnsureWidgets();
	if (MissionResultPanel.IsValid())
	{
		MissionResultPanel->SetResult(View);
		MissionResultPanel->SetVisibility(EVisibility::Visible);
	}
}

void AUOHUD::ShowEnding(const FUOEndingView& View)
{
	EnsureWidgets();
	if (MissionResultPanel.IsValid())
	{
		MissionResultPanel->SetEnding(View);
		MissionResultPanel->SetVisibility(EVisibility::Visible);
	}
}

void AUOHUD::HideMissionResult()
{
	if (MissionResultPanel.IsValid())
	{
		MissionResultPanel->SetVisibility(EVisibility::Collapsed);
	}
}

TSharedPtr<SWidget> AUOHUD::GetMissionResultWidget()
{
	EnsureWidgets();
	return MissionResultPanel;
}

TSharedPtr<SWidget> AUOHUD::GetMenuWidget()
{
	EnsureWidgets();
	return Menu;
}

void AUOHUD::SetPrompt(const FText& Text)
{
	EnsureWidgets();
	if (Overlay.IsValid())
	{
		Overlay->SetPrompt(Text);
	}
}

void AUOHUD::SetObjective(const FText& Text)
{
	EnsureWidgets();
	if (Overlay.IsValid())
	{
		Overlay->SetObjective(Text);
	}
}

void AUOHUD::ShowMessage(const FText& Title, const FText& Body)
{
	EnsureWidgets();
	if (Overlay.IsValid())
	{
		Overlay->ShowMessage(Title, Body);
	}
}

void AUOHUD::HideMessage()
{
	if (Overlay.IsValid())
	{
		Overlay->HideMessage();
	}
}
