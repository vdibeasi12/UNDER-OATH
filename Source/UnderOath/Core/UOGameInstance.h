#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Core/UOGameTypes.h"
#include "UOGameInstance.generated.h"

/**
 * Owns the central persistent game state and the save/load entry points.
 * Lives for the whole application run, so state survives level travel.
 */
UCLASS()
class UNDEROATH_API UUOGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	static FString GetDefaultSaveSlot();

	/** Reset state to new-game values. Does not touch the save file. */
	UFUNCTION(BlueprintCallable, Category = "Under Oath|State")
	void StartNewGame();

	UFUNCTION(BlueprintPure, Category = "Under Oath|Save")
	bool HasSaveGame() const;

	bool SaveToSlot(const FTransform& PlayerTransform, const FRotator& ControlRotation);

	bool LoadFromSlot(FTransform& OutPlayerTransform, FRotator& OutControlRotation);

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

private:
	UPROPERTY()
	FUOPersistentState State;
};
