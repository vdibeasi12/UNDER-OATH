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

/** Player options. Saved separately from game progress, so they apply to every save. */
USTRUCT(BlueprintType)
struct UNDEROATH_API FUOUserSettings
{
	GENERATED_BODY()

	static constexpr float MinSensitivity = 0.2f;
	static constexpr float MaxSensitivity = 3.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Under Oath|Settings")
	float MouseSensitivity = 1.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Under Oath|Settings")
	float StickSensitivity = 1.0f;

	UPROPERTY(BlueprintReadWrite, Category = "Under Oath|Settings")
	bool bInvertMouseY = false;

	UPROPERTY(BlueprintReadWrite, Category = "Under Oath|Settings")
	bool bInvertStickY = false;

	void Clamp()
	{
		MouseSensitivity = FMath::Clamp(MouseSensitivity, MinSensitivity, MaxSensitivity);
		StickSensitivity = FMath::Clamp(StickSensitivity, MinSensitivity, MaxSensitivity);
	}
};

/** The stored outcome of a finished mission. */
USTRUCT(BlueprintType)
struct UNDEROATH_API FUOMissionResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	FName MissionId;

	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	int32 Earned = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	int32 Total = 0;

	/** S, A, B, C, D or F. Performance only; conduct is tracked separately. */
	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	FString Grade;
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

	/** The player's standing with one criminal organization, 0 to 100. Unknown organizations read as 0. */
	int32 GetOrgTrust(FName OrgId) const;

	/** Adds Delta, clamps to [0,100], returns the new value. */
	int32 ModifyOrgTrust(FName OrgId, int32 Delta);

	bool IsMissionComplete(FName MissionId) const;

	/** Stores the result. A mission can only be completed once; a repeat returns false. */
	bool CompleteMission(const FUOMissionResult& Result);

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

	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	TArray<FUOMissionResult> CompletedMissions;

	/** Trust with each criminal organization, keyed by organization id. Independent of each other. */
	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	TMap<FName, int32> OrgTrust;

	/** Ids of collected evidence. Definitions live in the case library. */
	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	TArray<FName> Evidence;
};
