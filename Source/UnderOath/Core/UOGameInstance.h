#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Core/UOGameTypes.h"
#include "UOGameInstance.generated.h"

/** What the load screen shows for one save slot. */
struct FUOSaveSlotInfo
{
	bool bExists = false;
	FString Summary;
	FDateTime SavedAtUtc;
};

/**
 * Owns the central persistent game state, the save slots and the player's
 * options. Lives for the whole application run, so state survives level travel.
 */
UCLASS()
class UNDEROATH_API UUOGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** Slots 0..2 are the player's manual saves. */
	static constexpr int32 ManualSlotCount = 3;
	/** Written automatically when a mission completes. */
	static constexpr int32 AutoSlotIndex = 3;
	static constexpr int32 TotalSlotCount = 4;

	static FString GetSlotName(int32 SlotIndex);

	virtual void Init() override;

	/** Reset state to new-game values. Does not touch any save file. */
	UFUNCTION(BlueprintCallable, Category = "Under Oath|State")
	void StartNewGame();

	/** True if any slot holds a save. */
	UFUNCTION(BlueprintPure, Category = "Under Oath|Save")
	bool HasSaveGame() const;

	bool SaveToSlot(int32 SlotIndex, const FTransform& PlayerTransform, const FRotator& ControlRotation, const FString& Summary);

	bool LoadFromSlot(int32 SlotIndex, FTransform& OutPlayerTransform, FRotator& OutControlRotation);

	/** Reads the slot from disk. Call when a menu opens, not every frame. */
	FUOSaveSlotInfo GetSlotInfo(int32 SlotIndex) const;

	/** The slot saved most recently, or INDEX_NONE if there are no saves. */
	int32 FindMostRecentSlot() const;

	UFUNCTION(BlueprintCallable, Category = "Under Oath|State")
	bool RecordDiscovery(FName DiscoveryId);

	UFUNCTION(BlueprintCallable, Category = "Under Oath|State")
	bool RecordDecision(FName MissionId, FName DecisionId, FName ChoiceId);

	UFUNCTION(BlueprintCallable, Category = "Under Oath|State")
	int32 ModifyReputation(EUOReputationStat Stat, int32 Delta);

	UFUNCTION(BlueprintPure, Category = "Under Oath|State")
	int32 GetReputation(EUOReputationStat Stat) const;

	const FUOPersistentState& GetState() const { return State; }

	/** For rule-driven systems (dialogue effects, later missions) that change several things at once. */
	FUOPersistentState& GetMutableState() { return State; }

	const FUOUserSettings& GetUserSettings() const { return UserSettings; }
	FUOUserSettings& GetMutableUserSettings() { return UserSettings; }

	/** Writes the options to disk. Call after changing them. */
	void SaveUserSettings();

	/** The detective the next new game will start with. Saved with the options. */
	const FUOCharacterProfile& GetPendingProfile() const { return PendingProfile; }
	FUOCharacterProfile& GetMutablePendingProfile() { return PendingProfile; }

private:
	UPROPERTY()
	FUOPersistentState State;

	UPROPERTY()
	FUOUserSettings UserSettings;

	UPROPERTY()
	FUOCharacterProfile PendingProfile;
};
