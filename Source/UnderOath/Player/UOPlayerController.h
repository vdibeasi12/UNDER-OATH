#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UOPlayerController.generated.h"

class AUOHUD;

/**
 * Owns the flow between the menu and gameplay, and is the one place that
 * gameplay code calls to put text on the HUD.
 */
UCLASS()
class UNDEROATH_API AUOPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AUOPlayerController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void OpenMainMenu();
	void OpenPauseMenu();
	void CloseMenu();
	bool IsMenuOpen() const { return bMenuOpen; }

	void StartNewGame();
	bool ContinueGame();
	bool SaveCurrentGame();
	bool HasSaveGame() const;
	void QuitToDesktop();

	/** Shows a titled line of text on the HUD for Duration seconds. */
	UFUNCTION(BlueprintCallable, Category = "Under Oath|HUD")
	void ShowMessage(const FText& Title, const FText& Body, float Duration = 8.0f);

	UFUNCTION(BlueprintCallable, Category = "Under Oath|HUD")
	void HideMessage();

private:
	AUOHUD* GetUOHUD() const;
	void ShowMenuInternal(bool bPauseMode);
	void RefreshObjective(bool bForce);
	void RefreshPrompt();

	bool bMenuOpen = false;
	bool bPendingMainMenu = false;
	int32 LastDiscoveryCount = -1;
	FTimerHandle MessageTimer;
};
