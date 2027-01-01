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

/** Who the detective is: chosen on the character page before a new game, and saved with it. */
USTRUCT(BlueprintType)
struct UNDEROATH_API FUOCharacterProfile
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Under Oath|Character")
	int32 NameIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Under Oath|Character")
	int32 Jacket = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Under Oath|Character")
	int32 Build = 1;

	UPROPERTY(BlueprintReadWrite, Category = "Under Oath|Character")
	int32 Background = 0;
};

/** The choices offered on the character page. One table, so the menu, the game and the tests agree. */
struct UNDEROATH_API FUOCharacterOptions
{
	struct FBackground
	{
		const TCHAR* Name;
		const TCHAR* Description;
		EUOReputationStat Stat;
		int32 Bonus;
	};

	static int32 NameCount();
	static int32 JacketCount();
	static int32 BuildCount();
	static int32 BackgroundCount();

	/** Each of these accepts any index and wraps it into range. */
	static FString Name(int32 Index);
	static FString JacketName(int32 Index);
	static FLinearColor JacketColor(int32 Index);
	static FString BuildName(int32 Index);
	/** X is width, Y is height, as multipliers. */
	static FVector2D BuildScale(int32 Index);
	static const FBackground& Background(int32 Index);

	static int32 Wrap(int32 Index, int32 Count);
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

	/** Dollars in the detective's pocket. Never below zero. Returns the new amount. */
	int32 ModifyCash(int32 Delta);

	/** What a detective starts with, and what each finished mission pays. */
	static int32 StartingCash() { return 150; }
	static int32 MissionPay() { return 250; }

	/** Gear the detective carries that can be switched on and off: "radio", "wire". Also short-lived requests such as "dispatch_request". */
	bool IsGearOn(FName GearId) const;

	void SetGear(FName GearId, bool bOn);

	/** Returns true if the evidence was not already held. */
	bool AddEvidence(FName EvidenceId);

	bool HasEvidence(FName EvidenceId) const;

	/** The player's standing with one criminal organization, 0 to 100. Unknown organizations read as 0. */
	int32 GetOrgTrust(FName OrgId) const;

	/** Adds Delta, clamps to [0,100], returns the new value. */
	int32 ModifyOrgTrust(FName OrgId, int32 Delta);

	/** How hard the police have been leaning on an organization, 0 to 100. Raised by stopping its crimes and arresting its people. */
	int32 GetOrgPressure(FName OrgId) const;

	int32 ModifyOrgPressure(FName OrgId, int32 Delta);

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

	/** Dollars in the detective's pocket: pay, and whatever else they pick up. */
	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	int32 Cash = 150;

	/** Gear that is switched on. The police radio starts on; the wire starts off. */
	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	TArray<FName> ActiveGear;

	/** False in saves from before gear existed, so the radio can be given its starting state once. */
	UPROPERTY()
	bool bGearSetUp = false;

	/** Radio calls answered out in the city. Not part of the story, but part of the career. */
	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	int32 DispatchCallsAnswered = 0;

	/** Not cleared by Reset: a new game keeps whoever was chosen on the character page. */
	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	FUOCharacterProfile Profile;

	/** Trust with each criminal organization, keyed by organization id. Independent of each other. */
	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	TMap<FName, int32> OrgTrust;

	/** Police pressure on each organization, keyed by organization id. */
	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	TMap<FName, int32> OrgPressure;

	/** Ids of collected evidence. Definitions live in the case library. */
	UPROPERTY(BlueprintReadOnly, Category = "Under Oath|State")
	TArray<FName> Evidence;
};
