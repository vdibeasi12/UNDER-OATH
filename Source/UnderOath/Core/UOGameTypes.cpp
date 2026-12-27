#include "Core/UOGameTypes.h"

namespace
{
	int32 StatIndex(EUOReputationStat Stat)
	{
		return static_cast<int32>(Stat);
	}

	int32 StatCount()
	{
		return static_cast<int32>(EUOReputationStat::Count);
	}

	int32 StartingValue(EUOReputationStat Stat)
	{
		switch (Stat)
		{
		case EUOReputationStat::PoliceIntegrity:          return 50;
		case EUOReputationStat::CriminalInfluence:        return 0;
		case EUOReputationStat::DepartmentTrust:          return 50;
		case EUOReputationStat::PublicReputation:         return 50;
		case EUOReputationStat::InternalAffairsSuspicion: return 0;
		case EUOReputationStat::UndercoverTrust:          return 0;
		case EUOReputationStat::PartnerLoyalty:           return 50;
		case EUOReputationStat::WitnessConfidence:        return 50;
		default:                                          return 0;
		}
	}
}

FUOPersistentState::FUOPersistentState()
{
	Reset();
}

void FUOPersistentState::Reset()
{
	Reputation.SetNum(StatCount());
	for (int32 Index = 0; Index < StatCount(); ++Index)
	{
		Reputation[Index] = StartingValue(static_cast<EUOReputationStat>(Index));
	}
	DecisionHistory.Reset();
	Discoveries.Reset();
	Evidence.Reset();
	CompletedMissions.Reset();
	OrgTrust.Reset();
}

void FUOPersistentState::EnsureValid()
{
	const int32 OldNum = Reputation.Num();
	if (OldNum != StatCount())
	{
		Reputation.SetNum(StatCount());
		for (int32 Index = OldNum; Index < StatCount(); ++Index)
		{
			Reputation[Index] = StartingValue(static_cast<EUOReputationStat>(Index));
		}
	}
	for (int32& Value : Reputation)
	{
		Value = FMath::Clamp(Value, MinReputation, MaxReputation);
	}
}

int32 FUOPersistentState::GetReputation(EUOReputationStat Stat) const
{
	const int32 Index = StatIndex(Stat);
	return Reputation.IsValidIndex(Index) ? Reputation[Index] : 0;
}

int32 FUOPersistentState::ModifyReputation(EUOReputationStat Stat, int32 Delta)
{
	const int32 Index = StatIndex(Stat);
	if (!Reputation.IsValidIndex(Index))
	{
		return 0;
	}
	Reputation[Index] = FMath::Clamp(Reputation[Index] + Delta, MinReputation, MaxReputation);
	return Reputation[Index];
}

bool FUOPersistentState::AddDiscovery(FName DiscoveryId)
{
	if (DiscoveryId.IsNone() || Discoveries.Contains(DiscoveryId))
	{
		return false;
	}
	Discoveries.Add(DiscoveryId);
	return true;
}

bool FUOPersistentState::HasDiscovery(FName DiscoveryId) const
{
	return Discoveries.Contains(DiscoveryId);
}

bool FUOPersistentState::AddEvidence(FName EvidenceId)
{
	if (EvidenceId.IsNone() || Evidence.Contains(EvidenceId))
	{
		return false;
	}
	Evidence.Add(EvidenceId);
	return true;
}

bool FUOPersistentState::HasEvidence(FName EvidenceId) const
{
	return Evidence.Contains(EvidenceId);
}

int32 FUOPersistentState::GetOrgTrust(FName OrgId) const
{
	const int32* Found = OrgTrust.Find(OrgId);
	return Found ? *Found : 0;
}

int32 FUOPersistentState::ModifyOrgTrust(FName OrgId, int32 Delta)
{
	if (OrgId.IsNone())
	{
		return 0;
	}
	const int32 NewValue = FMath::Clamp(GetOrgTrust(OrgId) + Delta, MinReputation, MaxReputation);
	OrgTrust.Add(OrgId, NewValue);
	return NewValue;
}

bool FUOPersistentState::IsMissionComplete(FName MissionId) const
{
	for (const FUOMissionResult& Result : CompletedMissions)
	{
		if (Result.MissionId == MissionId)
		{
			return true;
		}
	}
	return false;
}

bool FUOPersistentState::CompleteMission(const FUOMissionResult& Result)
{
	if (Result.MissionId.IsNone() || IsMissionComplete(Result.MissionId))
	{
		return false;
	}
	CompletedMissions.Add(Result);
	return true;
}

bool FUOPersistentState::RecordDecision(FName MissionId, FName DecisionId, FName ChoiceId)
{
	if (DecisionId.IsNone() || ChoiceId.IsNone() || !GetChoice(DecisionId).IsNone())
	{
		return false;
	}
	FUODecisionRecord Record;
	Record.MissionId = MissionId;
	Record.DecisionId = DecisionId;
	Record.ChoiceId = ChoiceId;
	DecisionHistory.Add(Record);
	return true;
}

FName FUOPersistentState::GetChoice(FName DecisionId) const
{
	for (const FUODecisionRecord& Record : DecisionHistory)
	{
		if (Record.DecisionId == DecisionId)
		{
			return Record.ChoiceId;
		}
	}
	return NAME_None;
}

bool FUOPersistentState::HasChoice(FName DecisionId, FName ChoiceId) const
{
	return !ChoiceId.IsNone() && GetChoice(DecisionId) == ChoiceId;
}
