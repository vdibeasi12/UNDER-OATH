#pragma once

#include "CoreMinimal.h"
#include "Framework/SlateDelegates.h"
#include "Input/Reply.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class AUOPlayerController;
class STextBlock;
class SVerticalBox;

/**
 * Main menu and pause menu in one widget. SetMode switches which buttons show.
 * Entries for systems that do not exist yet are visible but disabled and
 * labelled with the phase that delivers them.
 */
class SUOMainMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SUOMainMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AUOPlayerController>, OwnerController)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetMode(bool bInPauseMode, bool bInHasSave);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	TSharedRef<SWidget> MakeButton(const FText& Label, const FOnClicked& OnClicked, const TAttribute<EVisibility>& InVisibility, const TAttribute<bool>& InEnabled);

	EVisibility GetMainOnlyVisibility() const;
	EVisibility GetPauseOnlyVisibility() const;
	EVisibility GetCreditsVisibility() const;
	bool CanContinue() const;

	FReply OnNewGame();
	FReply OnContinue();
	FReply OnResume();
	FReply OnSave();
	FReply OnQuitToMainMenu();
	FReply OnCredits();
	FReply OnExit();
	FReply OnJumpToMission(int32 MissionIndex);
	void RebuildMissionList();

	void SetStatus(const FText& Text);

	TWeakObjectPtr<AUOPlayerController> OwnerController;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<SVerticalBox> MissionBox;
	int32 MissionCount = 0;
	bool bPauseMode = false;
	bool bHasSave = false;
	bool bShowCredits = false;
};
