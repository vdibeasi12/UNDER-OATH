#pragma once

#include "CoreMinimal.h"
#include "Framework/SlateDelegates.h"
#include "Input/Reply.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class AUOPlayerController;
class STextBlock;
class SVerticalBox;

enum class EUOMenuPage : uint8
{
	Root,
	Load,
	Save,
	Settings,
	Character
};

/**
 * Main menu and pause menu in one widget, with pages for loading, saving and
 * options. Buttons never take keyboard focus, so the widget itself always
 * receives keys and controller buttons.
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
	static constexpr int32 SettingsRowCount = 4;

	TSharedRef<SWidget> MakeButton(const FText& Label, const FOnClicked& OnClicked, bool bEnabled = true);
	TSharedRef<SWidget> MakeNote(const FText& Text);

	void ShowPage(EUOMenuPage NewPage);
	void RebuildPage();
	void BuildRootPage();
	void BuildSlotPage(bool bSaving);
	void BuildSettingsPage();
	void BuildCharacterPage();
	FText DescribeCharacter(int32 Row) const;
	void AdjustCharacter(int32 Row, int32 Direction);
	FReply OnAdjustCharacter(int32 Row, int32 Direction);
	void BuildMissionList();
	void BuildControlsGuide();

	FText DescribeSlot(int32 SlotIndex) const;
	FText DescribeSetting(int32 Row) const;
	void AdjustSetting(int32 Row, int32 Direction);

	FReply OnNewGame();
	FReply OnContinue();
	FReply OnResume();
	FReply OnQuitToMainMenu();
	FReply OnCredits();
	FReply OnExit();
	FReply OnOpenPage(EUOMenuPage NewPage);
	FReply OnLoadSlot(int32 SlotIndex);
	FReply OnSaveSlot(int32 SlotIndex);
	FReply OnAdjustSetting(int32 Row, int32 Direction);
	FReply OnJumpToMission(int32 MissionIndex);

	void SetStatus(const FText& Text);

	TWeakObjectPtr<AUOPlayerController> OwnerController;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<SVerticalBox> PageBox;
	TSharedPtr<SVerticalBox> SideBox;
	EUOMenuPage Page = EUOMenuPage::Root;
	int32 MissionCount = 0;
	int32 SelectedSettingsRow = 0;
	bool bPauseMode = false;
	bool bHasSave = false;
	bool bShowCredits = false;
};
