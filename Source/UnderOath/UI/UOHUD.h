#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "UOHUD.generated.h"

class SUOCaseFilePanel;
class SUODialoguePanel;
struct FUOCaseView;
struct FUOOrgView;
struct FUOStatView;
class SUOHudOverlay;
class SUOMainMenu;
class SUOMissionResultPanel;
struct FUOEndingView;
struct FUOMissionResultView;
class SWidget;

/**
 * Hosts the Slate widgets: the in-game overlay and the main/pause menu.
 * Widgets are written in Slate so Phase 1 needs no widget blueprint assets.
 */
UCLASS()
class UNDEROATH_API AUOHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void ShowMenu(bool bPauseMode, bool bHasSave);
	void HideMenu();
	TSharedPtr<SWidget> GetMenuWidget();

	void ShowDialogue(const FText& Speaker, const FText& Body, const TArray<FText>& Responses);
	void HideDialogue();
	TSharedPtr<SWidget> GetDialogueWidget();

	void ShowCaseFile(const TArray<FUOCaseView>& Cases, const TArray<FUOStatView>& Stats, const TArray<FUOOrgView>& Organizations, int32 DecisionCount);
	void HideCaseFile();
	TSharedPtr<SWidget> GetCaseFileWidget();

	void ShowMissionResult(const FUOMissionResultView& View);
	/** Swaps the open review screen over to the ending. */
	void ShowEnding(const FUOEndingView& View);
	void HideMissionResult();
	TSharedPtr<SWidget> GetMissionResultWidget();

	void SetPrompt(const FText& Text);
	void SetObjective(const FText& Text);
	void ShowMessage(const FText& Title, const FText& Body);
	void HideMessage();

private:
	void EnsureWidgets();

	TSharedPtr<SUOHudOverlay> Overlay;
	TSharedPtr<SUOMainMenu> Menu;
	TSharedPtr<SUODialoguePanel> DialoguePanel;
	TSharedPtr<SUOCaseFilePanel> CaseFilePanel;
	TSharedPtr<SUOMissionResultPanel> MissionResultPanel;
};
