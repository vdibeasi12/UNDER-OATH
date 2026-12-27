#pragma once

#include "CoreMinimal.h"
#include "UOGameTypes.generated.h"

/**
 * The eight independent reputation variables from the design brief.
 * There is deliberately no single good-versus-evil meter.
 */
UENUM(BlueprintType)
enum class EUOReputationStat : uint8
{
	PoliceIntegrity,
	CriminalInfluence,
	DepartmentTrust,
	PublicReputation,
	InternalAffairsSuspicion,
	UndercoverTrust,
	PartnerLoyalty,
	WitnessConfidence,
	Count UMETA(Hidden)
};

/** One entry in the permanent decision history. */
USTRUCT(BlueprintType)
struct UNDEROATH_API FUODecisionRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	FName MissionId;

	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	FName DecisionId;

	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	FName ChoiceId;
};

/**
 * Central persistent game state. Everything that must survive between
 * missions and across save/load lives here. Systems read and write this
 * through UUOGameInstance; they do not keep their own copies.
 */
USTRUCT(BlueprintType)
struct UNDEROATH_API FUOPersistentState
{
	GENERATED_BODY()

	static constexpr int32 MinReputation = 0;
	static constexpr int32 MaxReputation = 100;

	FUOPersistentState();

	/** Restore new-game values. */
	void Reset();

	/** Repair array sizes after loading data written by an older build. */
	void EnsureValid();

	int32 GetReputation(EUOReputationStat Stat) const;

	/** Adds Delta, clamps to [0,100], returns the new value. */
	int32 ModifyReputation(EUOReputationStat Stat, int32 Delta);

	/** Returns true if the id was new. */
	bool AddDiscovery(FName DiscoveryId);

	bool HasDiscovery(FName DiscoveryId) const;

	/** Returns true if the evidence was not already held. */
	bool AddEvidence(FName EvidenceId);

	bool HasEvidence(FName EvidenceId) const;

	/** Appends to the history. A decision id can only be recorded once; a repeat is ignored and returns false. */
	bool RecordDecision(FName MissionId, FName DecisionId, FName ChoiceId);

	/** Returns the recorded choice for a decision, or NAME_None. */
	FName GetChoice(FName DecisionId) const;

	bool HasChoice(FName DecisionId, FName ChoiceId) const;

	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	TArray<int32> Reputation;

	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	TArray<FUODecisionRecord> DecisionHistory;

	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	TArray<FName> Discoveries;

	/** Ids of collected evidence. Definitions live in the case library. */
	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	TArray<FName> Evidence;
};
