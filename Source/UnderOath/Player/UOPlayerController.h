#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UOPlayerController.generated.h"

class AUOHUD;
struct FUODialogue;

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

	/**
	 * Starts a conversation from the dialogue library. Returns false if the
	 * id is unknown, in which case nothing changes.
	 */
	bool StartDialogue(FName DialogueId);

	/** Index into the responses currently on screen. */
	void SelectDialogueResponse(int32 VisibleIndex);

	void EndDialogue();
	bool IsInDialogue() const { return ActiveDialogue != nullptr; }

	/** Opens the terminal screen: cases, collected evidence and the service record. */
	void OpenCaseFile();
	void CloseCaseFile();
	bool IsCaseFileOpen() const { return bCaseFileOpen; }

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
	void PresentDialogueNode(FName NodeId);
	void ReleasePawnInput();
	void RestoreGameInput();
	void RefreshWorldFromState();

	bool bCaseFileOpen = false;

	/** Points into the dialogue library, which outlives any conversation. */
	const FUODialogue* ActiveDialogue = nullptr;
	FName ActiveDialogueNode;
	/** Indices into the active node's choices that passed their conditions. */
	TArray<int32> VisibleChoiceIndices;

	bool bMenuOpen = false;
	bool bPendingMainMenu = false;
	int32 LastDiscoveryCount = -1;
	FTimerHandle MessageTimer;
};
