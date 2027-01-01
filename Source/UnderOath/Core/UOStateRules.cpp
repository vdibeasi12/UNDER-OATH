#include "Core/UOStateRules.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

namespace
{
	bool RulesReadName(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field, FName& Out)
	{
		FString Text;
		if (Json.IsValid() && Json->TryGetStringField(Field, Text) && !Text.IsEmpty())
		{
			Out = FName(*Text);
			return true;
		}
		return false;
	}

	bool RulesReadOrgAndAmount(const TSharedPtr<FJsonObject>& Json, FName& OutOrg, int32& OutAmount, FString& OutError)
	{
		double Number = 0.0;
		if (!RulesReadName(Json, TEXT("org"), OutOrg) || !Json->TryGetNumberField(TEXT("amount"), Number))
		{
			OutError = TEXT("organization rules need \"org\" and a numeric \"amount\"");
			return false;
		}
		OutAmount = FMath::RoundToInt32(Number);
		return true;
	}

	bool RulesReadStatAndAmount(const TSharedPtr<FJsonObject>& Json, EUOReputationStat& OutStat, int32& OutAmount, FString& OutError)
	{
		FString StatName;
		if (!Json->TryGetStringField(TEXT("stat"), StatName) || !UOStateRules::ParseStat(StatName, OutStat))
		{
			OutError = FString::Printf(TEXT("unknown or missing \"stat\" (\"%s\")"), *StatName);
			return false;
		}
		double Number = 0.0;
		if (!Json->TryGetNumberField(TEXT("amount"), Number))
		{
			OutError = TEXT("missing numeric \"amount\"");
			return false;
		}
		OutAmount = FMath::RoundToInt32(Number);
		return true;
	}
}

TSharedPtr<FJsonObject> UOStateRules::AsObject(const TSharedPtr<FJsonValue>& Value)
{
	const TSharedPtr<FJsonObject>* Object = nullptr;
	if (Value.IsValid() && Value->TryGetObject(Object) && Object)
	{
		return *Object;
	}
	return TSharedPtr<FJsonObject>();
}

bool UOStateRules::ParseStat(const FString& Name, EUOReputationStat& Out)
{
	static const TCHAR* Names[] =
	{
		TEXT("PoliceIntegrity"),
		TEXT("CriminalInfluence"),
		TEXT("DepartmentTrust"),
		TEXT("PublicReputation"),
		TEXT("InternalAffairsSuspicion"),
		TEXT("UndercoverTrust"),
		TEXT("PartnerLoyalty"),
		TEXT("WitnessConfidence")
	};
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EUOReputationStat::Count), "Keep the name table in step with EUOReputationStat.");

	const int32 NameCount = static_cast<int32>(UE_ARRAY_COUNT(Names));
	for (int32 Index = 0; Index < NameCount; ++Index)
	{
		if (Name.Equals(Names[Index], ESearchCase::IgnoreCase))
		{
			Out = static_cast<EUOReputationStat>(Index);
			return true;
		}
	}
	return false;
}

bool FUOStateCondition::Evaluate(const FUOPersistentState& State) const
{
	switch (Type)
	{
	case EUOConditionType::Decision:      return State.HasChoice(Id, Choice);
	case EUOConditionType::NoDecision:    return State.GetChoice(Id).IsNone();
	case EUOConditionType::Discovery:     return State.HasDiscovery(Id);
	case EUOConditionType::NoDiscovery:   return !State.HasDiscovery(Id);
	case EUOConditionType::Evidence:      return State.HasEvidence(Id);
	case EUOConditionType::NoEvidence:    return !State.HasEvidence(Id);
	case EUOConditionType::MissionComplete:    return State.IsMissionComplete(Id);
	case EUOConditionType::MissionNotComplete: return !State.IsMissionComplete(Id);
	case EUOConditionType::OrgTrustMin:        return State.GetOrgTrust(Id) >= Amount;
	case EUOConditionType::OrgTrustMax:        return State.GetOrgTrust(Id) <= Amount;
	case EUOConditionType::ReputationMin: return State.GetReputation(Stat) >= Amount;
	case EUOConditionType::ReputationMax: return State.GetReputation(Stat) <= Amount;
	case EUOConditionType::GearOn:        return State.IsGearOn(Id);
	case EUOConditionType::GearOff:       return !State.IsGearOn(Id);
	case EUOConditionType::CashMin:       return State.Cash >= Amount;
	case EUOConditionType::OrgPressureMin: return State.GetOrgPressure(Id) >= Amount;
	default:                              return false;
	}
}

FUOStateCondition FUOStateCondition::Make(EUOConditionType InType, FName InId, FName InChoice)
{
	FUOStateCondition Condition;
	Condition.Type = InType;
	Condition.Id = InId;
	Condition.Choice = InChoice;
	return Condition;
}

bool FUOStateCondition::AllPass(const TArray<FUOStateCondition>& Conditions, const FUOPersistentState& State)
{
	for (const FUOStateCondition& Condition : Conditions)
	{
		if (!Condition.Evaluate(State))
		{
			return false;
		}
	}
	return true;
}

bool FUOStateCondition::Parse(const TSharedPtr<FJsonObject>& Json, FUOStateCondition& Out, FString& OutError)
{
	FString TypeName;
	if (!Json.IsValid() || !Json->TryGetStringField(TEXT("type"), TypeName))
	{
		OutError = TEXT("condition is missing \"type\"");
		return false;
	}

	if (TypeName == TEXT("decision"))
	{
		Out.Type = EUOConditionType::Decision;
		if (!RulesReadName(Json, TEXT("decision"), Out.Id) || !RulesReadName(Json, TEXT("choice"), Out.Choice))
		{
			OutError = TEXT("\"decision\" condition needs \"decision\" and \"choice\"");
			return false;
		}
		return true;
	}
	if (TypeName == TEXT("no_decision"))
	{
		Out.Type = EUOConditionType::NoDecision;
		if (!RulesReadName(Json, TEXT("decision"), Out.Id))
		{
			OutError = TEXT("\"no_decision\" condition needs \"decision\"");
			return false;
		}
		return true;
	}
	if (TypeName == TEXT("gear_on") || TypeName == TEXT("gear_off"))
	{
		Out.Type = TypeName == TEXT("gear_on") ? EUOConditionType::GearOn : EUOConditionType::GearOff;
		if (!RulesReadName(Json, TEXT("id"), Out.Id))
		{
			OutError = FString::Printf(TEXT("\"%s\" condition needs \"id\""), *TypeName);
			return false;
		}
		return true;
	}
	if (TypeName == TEXT("discovery") || TypeName == TEXT("no_discovery"))
	{
		Out.Type = TypeName == TEXT("discovery") ? EUOConditionType::Discovery : EUOConditionType::NoDiscovery;
		if (!RulesReadName(Json, TEXT("id"), Out.Id))
		{
			OutError = FString::Printf(TEXT("\"%s\" condition needs \"id\""), *TypeName);
			return false;
		}
		return true;
	}
	if (TypeName == TEXT("evidence") || TypeName == TEXT("no_evidence"))
	{
		Out.Type = TypeName == TEXT("evidence") ? EUOConditionType::Evidence : EUOConditionType::NoEvidence;
		if (!RulesReadName(Json, TEXT("id"), Out.Id))
		{
			OutError = FString::Printf(TEXT("\"%s\" condition needs \"id\""), *TypeName);
			return false;
		}
		return true;
	}
	if (TypeName == TEXT("mission_complete") || TypeName == TEXT("mission_not_complete"))
	{
		Out.Type = TypeName == TEXT("mission_complete") ? EUOConditionType::MissionComplete : EUOConditionType::MissionNotComplete;
		if (!RulesReadName(Json, TEXT("mission"), Out.Id))
		{
			OutError = FString::Printf(TEXT("\"%s\" condition needs \"mission\""), *TypeName);
			return false;
		}
		return true;
	}
	if (TypeName == TEXT("cash_min"))
	{
		double CashNumber = 0.0;
		if (!Json->TryGetNumberField(TEXT("amount"), CashNumber))
		{
			OutError = TEXT("\"cash_min\" condition needs a numeric \"amount\"");
			return false;
		}
		Out.Type = EUOConditionType::CashMin;
		Out.Amount = FMath::RoundToInt32(CashNumber);
		return true;
	}
	if (TypeName == TEXT("org_pressure_min"))
	{
		Out.Type = EUOConditionType::OrgPressureMin;
		return RulesReadOrgAndAmount(Json, Out.Id, Out.Amount, OutError);
	}
	if (TypeName == TEXT("org_trust_min") || TypeName == TEXT("org_trust_max"))
	{
		Out.Type = TypeName == TEXT("org_trust_min") ? EUOConditionType::OrgTrustMin : EUOConditionType::OrgTrustMax;
		return RulesReadOrgAndAmount(Json, Out.Id, Out.Amount, OutError);
	}
	if (TypeName == TEXT("reputation_min") || TypeName == TEXT("reputation_max"))
	{
		Out.Type = TypeName == TEXT("reputation_min") ? EUOConditionType::ReputationMin : EUOConditionType::ReputationMax;
		return RulesReadStatAndAmount(Json, Out.Stat, Out.Amount, OutError);
	}

	OutError = FString::Printf(TEXT("unknown condition type \"%s\""), *TypeName);
	return false;
}

void FUOStateEffect::Apply(FUOPersistentState& State) const
{
	switch (Type)
	{
	case EUOEffectType::Reputation:
		State.ModifyReputation(Stat, Amount);
		break;
	case EUOEffectType::Decision:
		State.RecordDecision(Mission, Id, Choice);
		break;
	case EUOEffectType::Discovery:
		State.AddDiscovery(Id);
		break;
	case EUOEffectType::Evidence:
		State.AddEvidence(Id);
		break;
	case EUOEffectType::OrgTrust:
		State.ModifyOrgTrust(Id, Amount);
		break;
	case EUOEffectType::GearOn:
		State.SetGear(Id, true);
		break;
	case EUOEffectType::GearOff:
		State.SetGear(Id, false);
		break;
	case EUOEffectType::Cash:
		State.ModifyCash(Amount);
		break;
	case EUOEffectType::OrgPressure:
		State.ModifyOrgPressure(Id, Amount);
		break;
	default:
		break;
	}
}

void FUOStateEffect::ApplyAll(const TArray<FUOStateEffect>& Effects, FUOPersistentState& State)
{
	for (const FUOStateEffect& Effect : Effects)
	{
		Effect.Apply(State);
	}
}

bool FUOStateEffect::Parse(const TSharedPtr<FJsonObject>& Json, FUOStateEffect& Out, FString& OutError)
{
	FString TypeName;
	if (!Json.IsValid() || !Json->TryGetStringField(TEXT("type"), TypeName))
	{
		OutError = TEXT("effect is missing \"type\"");
		return false;
	}

	if (TypeName == TEXT("reputation"))
	{
		Out.Type = EUOEffectType::Reputation;
		return RulesReadStatAndAmount(Json, Out.Stat, Out.Amount, OutError);
	}
	if (TypeName == TEXT("decision"))
	{
		Out.Type = EUOEffectType::Decision;
		RulesReadName(Json, TEXT("mission"), Out.Mission);
		if (!RulesReadName(Json, TEXT("decision"), Out.Id) || !RulesReadName(Json, TEXT("choice"), Out.Choice))
		{
			OutError = TEXT("\"decision\" effect needs \"decision\" and \"choice\"");
			return false;
		}
		return true;
	}
	if (TypeName == TEXT("gear_on") || TypeName == TEXT("gear_off"))
	{
		Out.Type = TypeName == TEXT("gear_on") ? EUOEffectType::GearOn : EUOEffectType::GearOff;
		if (!RulesReadName(Json, TEXT("id"), Out.Id))
		{
			OutError = FString::Printf(TEXT("\"%s\" effect needs \"id\""), *TypeName);
			return false;
		}
		return true;
	}
	if (TypeName == TEXT("discovery"))
	{
		Out.Type = EUOEffectType::Discovery;
		if (!RulesReadName(Json, TEXT("id"), Out.Id))
		{
			OutError = TEXT("\"discovery\" effect needs \"id\"");
			return false;
		}
		return true;
	}

	if (TypeName == TEXT("cash"))
	{
		double CashNumber = 0.0;
		if (!Json->TryGetNumberField(TEXT("amount"), CashNumber))
		{
			OutError = TEXT("\"cash\" effect needs a numeric \"amount\"");
			return false;
		}
		Out.Type = EUOEffectType::Cash;
		Out.Amount = FMath::RoundToInt32(CashNumber);
		return true;
	}
	if (TypeName == TEXT("org_pressure"))
	{
		Out.Type = EUOEffectType::OrgPressure;
		return RulesReadOrgAndAmount(Json, Out.Id, Out.Amount, OutError);
	}
	if (TypeName == TEXT("org_trust"))
	{
		Out.Type = EUOEffectType::OrgTrust;
		return RulesReadOrgAndAmount(Json, Out.Id, Out.Amount, OutError);
	}
	if (TypeName == TEXT("evidence"))
	{
		Out.Type = EUOEffectType::Evidence;
		if (!RulesReadName(Json, TEXT("id"), Out.Id))
		{
			OutError = TEXT("\"evidence\" effect needs \"id\"");
			return false;
		}
		return true;
	}

	OutError = FString::Printf(TEXT("unknown effect type \"%s\""), *TypeName);
	return false;
}

bool UOStateRules::ParseConditions(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field, TArray<FUOStateCondition>& Out, FString& OutError)
{
	const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
	if (!Json.IsValid() || !Json->TryGetArrayField(Field, Items) || !Items)
	{
		return true;
	}
	for (const TSharedPtr<FJsonValue>& Item : *Items)
	{
		FUOStateCondition Condition;
		const TSharedPtr<FJsonObject> Object = UOStateRules::AsObject(Item);
		if (!FUOStateCondition::Parse(Object, Condition, OutError))
		{
			return false;
		}
		Out.Add(Condition);
	}
	return true;
}

bool UOStateRules::ParseEffects(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field, TArray<FUOStateEffect>& Out, FString& OutError)
{
	const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
	if (!Json.IsValid() || !Json->TryGetArrayField(Field, Items) || !Items)
	{
		return true;
	}
	for (const TSharedPtr<FJsonValue>& Item : *Items)
	{
		FUOStateEffect Effect;
		const TSharedPtr<FJsonObject> Object = UOStateRules::AsObject(Item);
		if (!FUOStateEffect::Parse(Object, Effect, OutError))
		{
			return false;
		}
		Out.Add(Effect);
	}
	return true;
}
