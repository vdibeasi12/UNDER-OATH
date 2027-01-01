#pragma once

#include "CoreMinimal.h"
#include "Core/UOGameTypes.h"

class FJsonObject;
class FJsonValue;

/**
 * Conditions and effects over the persistent state. These are the building
 * blocks that data files (dialogue now, missions later) use to read and
 * change the game state, so base content and mods never need C++.
 *
 * JSON forms:
 *   Conditions
 *     { "type": "decision",       "decision": "M01_Attitude", "choice": "ByTheBook" }
 *     { "type": "no_decision",    "decision": "M01_Attitude" }
 *     { "type": "discovery",      "id": "captain_reed" }
 *     { "type": "no_discovery",   "id": "captain_reed" }
 *     { "type": "evidence",       "id": "ev_cut_padlock" }
 *     { "type": "no_evidence",    "id": "ev_cut_padlock" }
 *     { "type": "mission_complete",     "mission": "M01" }
 *     { "type": "mission_not_complete", "mission": "M01" }
 *     { "type": "org_trust_min",  "org": "volkov", "amount": 20 }
 *     { "type": "org_trust_max",  "org": "volkov", "amount": 10 }
 *     { "type": "reputation_min", "stat": "PoliceIntegrity", "amount": 60 }
 *     { "type": "reputation_max", "stat": "PoliceIntegrity", "amount": 40 }
 *     { "type": "gear_on",        "id": "wire" }
 *     { "type": "gear_off",       "id": "radio" }
 *     { "type": "cash_min",       "amount": 20 }
 *     { "type": "org_pressure_min", "org": "iron_jackals", "amount": 30 }
 *   Effects
 *     { "type": "reputation", "stat": "DepartmentTrust", "amount": 5 }
 *     { "type": "decision",   "mission": "M01", "decision": "M01_Attitude", "choice": "ByTheBook" }
 *     { "type": "discovery",  "id": "captain_reed" }
 *     { "type": "evidence",   "id": "ev_guard_statement" }
 *     { "type": "org_trust",  "org": "volkov", "amount": 15 }
 *     { "type": "gear_on",    "id": "wire" }
 *     { "type": "gear_off",   "id": "wire" }
 *     { "type": "cash",       "amount": -20 }
 *     { "type": "org_pressure", "org": "iron_jackals", "amount": 5 }
 */

enum class EUOConditionType : uint8
{
	Decision,
	NoDecision,
	Discovery,
	NoDiscovery,
	Evidence,
	NoEvidence,
	MissionComplete,
	MissionNotComplete,
	OrgTrustMin,
	OrgTrustMax,
	ReputationMin,
	ReputationMax,
	GearOn,
	GearOff,
	CashMin,
	OrgPressureMin
};

struct UNDEROATH_API FUOStateCondition
{
	EUOConditionType Type = EUOConditionType::Discovery;
	FName Id;
	FName Choice;
	EUOReputationStat Stat = EUOReputationStat::PoliceIntegrity;
	int32 Amount = 0;

	bool Evaluate(const FUOPersistentState& State) const;

	/** For code that needs a condition without a data file. Choice is only used by Decision. */
	static FUOStateCondition Make(EUOConditionType InType, FName InId, FName InChoice = NAME_None);

	static bool AllPass(const TArray<FUOStateCondition>& Conditions, const FUOPersistentState& State);
	static bool Parse(const TSharedPtr<FJsonObject>& Json, FUOStateCondition& Out, FString& OutError);
};

enum class EUOEffectType : uint8
{
	Reputation,
	Decision,
	Discovery,
	Evidence,
	OrgTrust,
	GearOn,
	GearOff,
	Cash,
	OrgPressure
};

struct UNDEROATH_API FUOStateEffect
{
	EUOEffectType Type = EUOEffectType::Discovery;
	FName Mission;
	FName Id;
	FName Choice;
	EUOReputationStat Stat = EUOReputationStat::PoliceIntegrity;
	int32 Amount = 0;

	void Apply(FUOPersistentState& State) const;

	static void ApplyAll(const TArray<FUOStateEffect>& Effects, FUOPersistentState& State);
	static bool Parse(const TSharedPtr<FJsonObject>& Json, FUOStateEffect& Out, FString& OutError);
};

namespace UOStateRules
{
	/** Reads an optional array field of conditions. A missing field is fine. */
	UNDEROATH_API bool ParseConditions(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field, TArray<FUOStateCondition>& Out, FString& OutError);

	/** Reads an optional array field of effects. A missing field is fine. */
	UNDEROATH_API bool ParseEffects(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field, TArray<FUOStateEffect>& Out, FString& OutError);

	/** Returns the value as an object, or an invalid pointer if it is not one. */
	UNDEROATH_API TSharedPtr<FJsonObject> AsObject(const TSharedPtr<FJsonValue>& Value);

	/** Accepts the stat names from EUOReputationStat, for example "PoliceIntegrity". */
	UNDEROATH_API bool ParseStat(const FString& Name, EUOReputationStat& Out);
}
