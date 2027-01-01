#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UOPlayerController.generated.h"

class AUOHUD;
struct FUOMissionDef;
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

	/**
	 * Starts a new game at the given mission (0 = the first). Earlier missions
	 * are marked complete using their skip effects, as if played by the book.
	 */
	void StartAtMission(int32 MissionIndex);

	/** Mission titles in story order, for the mission list on the main menu. */
	void GetMissionTitles(TArray<FText>& OutTitles) const;
	/** Loads the most recently written slot. */
	bool ContinueGame();
	bool LoadGameFromSlot(int32 SlotIndex);
	/** Slot index as defined by UUOGameInstance (manual slots, then the autosave slot). */
	bool SaveCurrentGame(int32 SlotIndex);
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

	void CloseMissionResult();

	/** True while any full-screen or modal UI has taken input from the pawn. */
	/** Puts the player behind the wheel. The on-foot body is hidden and rides along. */
	void EnterVehicle(class AUOVehicle* Vehicle);

	/** Puts the player back on foot beside the car. Safe to call when not driving. */
	void ExitVehicle();

	bool IsDriving() const { return DrivenVehicle != nullptr; }

	/** Called by a cover zone each time it updates, so the HUD can show the meter. */
	void ReportCover(const FText& ZoneName, float Suspicion);

	/** True while the detective is somewhere under a cover identity. Fills in the zone and the meter, 0 to 100. */
	bool GetCover(FText& OutZoneName, float& OutSuspicion) const;

	/** The detective's health and weapon, whether they are on foot or in a car. */
	class UUOCombatComponent* GetPlayerCombat() const;

	/** The detective has been shot down: back to the precinct, and every fight starts over. */
	void HandlePlayerDowned();

	/** True when the last thing the player touched was a controller. Prompts are worded to match. */
	bool IsUsingGamepad() const { return bUsingGamepad; }

	/** Where the current objective can be advanced, if anywhere. Updated a few times a second. */
	bool GetWaypoint(FVector& OutLocation, FText& OutLabel) const;

	bool IsModalOpen() const { return bMenuOpen || bCaseFileOpen || bMissionResultOpen || IsInDialogue(); }

	/** Shows a titled line of text on the HUD for Duration seconds. */
	UFUNCTION(BlueprintCallable, Category = "Under Oath|HUD")
	void ShowMessage(const FText& Title, const FText& Body, float Duration = 8.0f);

	UFUNCTION(BlueprintCallable, Category = "Under Oath|HUD")
	void HideMessage();

private:
	AUOHUD* GetUOHUD() const;
	void ShowMenuInternal(bool bPauseMode);
	void UpdateMissions(bool bForce);
	void CompleteMission(const FUOMissionDef& Mission);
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
	bool bMissionResultOpen = false;
	void UpdateWaypoint(const struct FUOMissionDef* Active);
	void UpdateInputDevice();

	bool bUsingGamepad = false;

	FText CoverZoneName;
	float CoverSuspicion = 0.0f;
	double CoverReportedAt = -100.0;

	UPROPERTY(Transient)
	TObjectPtr<class AUOVehicle> DrivenVehicle;

	/** The detective's own body while they are in a car. */
	UPROPERTY(Transient)
	TObjectPtr<APawn> OnFootPawn;

	bool bHasWaypoint = false;
	FVector WaypointLocation = FVector::ZeroVector;
	FText WaypointLabel;

	/** A tall thin marker in the world over the current waypoint. */
	UPROPERTY(Transient)
	TObjectPtr<class AStaticMeshActor> WaypointBeacon;

	/** Set when the last mission completes; the ending is shown when its result screen closes. */
	bool bEndingPending = false;
	float MissionCheckCountdown = 0.0f;

	/** Rings the phone when someone is calling: the phone conversation would open on something other than its home screen. */
	void UpdatePhoneRinging(float DeltaSeconds);

	/** The call that last rang, so each one rings once and then only reminds now and again. */
	FName LastRungCall;
	float PhoneCheckCountdown = 4.0f;
	float PhoneReminderCountdown = 0.0f;

	/** Carries out whatever was asked of the police computer: a plate check, or the state of the current call. */
	void UpdateComputerRequests();

	/** Hidden finds counted so far, so a new one can be announced. -1 until first counted. */
	int32 StashesCounted = -1;
	FString LastObjectiveText;
	FTimerHandle MessageTimer;

	/** While this is in the future, no other message may replace the one on screen. Used when the detective is shot down. */
	double MessageLockedUntil = 0.0;
};
