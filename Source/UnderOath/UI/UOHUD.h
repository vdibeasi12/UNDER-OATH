#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "UOHUD.generated.h"

class SUOHudOverlay;
class SUOMainMenu;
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

	void SetPrompt(const FText& Text);
	void SetObjective(const FText& Text);
	void ShowMessage(const FText& Title, const FText& Body);
	void HideMessage();

private:
	void EnsureWidgets();

	TSharedPtr<SUOHudOverlay> Overlay;
	TSharedPtr<SUOMainMenu> Menu;
};
