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
	OrgPressure.Reset();
	DispatchCallsAnswered = 0;
	Cash = StartingCash();
	ActiveGear.Reset();
	ActiveGear.Add(FName(TEXT("radio")));
	bGearSetUp = true;
}

void FUOPersistentState::EnsureValid()
{
	if (!bGearSetUp)
	{
		ActiveGear.AddUnique(FName(TEXT("radio")));
		bGearSetUp = true;
	}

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

int32 FUOPersistentState::ModifyCash(int32 Delta)
{
	Cash = FMath::Clamp(Cash + Delta, 0, 9999999);
	return Cash;
}

bool FUOPersistentState::IsGearOn(FName GearId) const
{
	return ActiveGear.Contains(GearId);
}

void FUOPersistentState::SetGear(FName GearId, bool bOn)
{
	if (GearId.IsNone())
	{
		return;
	}
	if (bOn)
	{
		ActiveGear.AddUnique(GearId);
	}
	else
	{
		ActiveGear.Remove(GearId);
	}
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

int32 FUOPersistentState::GetOrgPressure(FName OrgId) const
{
	const int32* Found = OrgPressure.Find(OrgId);
	return Found ? *Found : 0;
}

int32 FUOPersistentState::ModifyOrgPressure(FName OrgId, int32 Delta)
{
	if (OrgId.IsNone())
	{
		return 0;
	}
	const int32 NewValue = FMath::Clamp(GetOrgPressure(OrgId) + Delta, 0, 100);
	OrgPressure.Add(OrgId, NewValue);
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

namespace
{
	const TCHAR* CharacterNames[] =
	{
		TEXT("Sam Ellison"), TEXT("Jordan Pryce"), TEXT("Casey Navarro"), TEXT("Morgan Whitlock"),
		TEXT("Riley Okonjo"), TEXT("Dana Kowalski"), TEXT("Taylor Voss"), TEXT("Jamie Castellano")
	};

	struct FCharacterJacket
	{
		const TCHAR* Name;
		FLinearColor Color;
	};
	const FCharacterJacket CharacterJackets[] =
	{
		{ TEXT("Charcoal overcoat"), FLinearColor(0.07f, 0.08f, 0.1f) },
		{ TEXT("Brown leather"), FLinearColor(0.25f, 0.13f, 0.06f) },
		{ TEXT("Navy windbreaker"), FLinearColor(0.05f, 0.1f, 0.25f) },
		{ TEXT("Olive field jacket"), FLinearColor(0.18f, 0.22f, 0.1f) },
		{ TEXT("Grey suit"), FLinearColor(0.35f, 0.36f, 0.38f) },
		{ TEXT("Burgundy bomber"), FLinearColor(0.3f, 0.05f, 0.08f) }
	};

	struct FCharacterBuild
	{
		const TCHAR* Name;
		FVector2D Scale;
	};
	const FCharacterBuild CharacterBuilds[] =
	{
		{ TEXT("Slight"), FVector2D(0.9, 0.96) },
		{ TEXT("Average"), FVector2D(1.0, 1.0) },
		{ TEXT("Heavy-set"), FVector2D(1.15, 1.0) },
		{ TEXT("Tall"), FVector2D(1.0, 1.06) }
	};

	const FUOCharacterOptions::FBackground CharacterBackgrounds[] =
	{
		{ TEXT("Ten years on patrol"), TEXT("You came up through the uniform. The department knows your name."), EUOReputationStat::DepartmentTrust, 6 },
		{ TEXT("Top of the academy"), TEXT("By the book, because you helped rewrite the book."), EUOReputationStat::PoliceIntegrity, 6 },
		{ TEXT("Grew up on these streets"), TEXT("People here talk to you because you are one of them."), EUOReputationStat::WitnessConfidence, 6 },
		{ TEXT("Transfer from vice"), TEXT("You have worked under another name before."), EUOReputationStat::UndercoverTrust, 6 }
	};
}

int32 FUOCharacterOptions::Wrap(int32 Index, int32 Count)
{
	return Count > 0 ? ((Index % Count) + Count) % Count : 0;
}

int32 FUOCharacterOptions::NameCount() { return static_cast<int32>(UE_ARRAY_COUNT(CharacterNames)); }
int32 FUOCharacterOptions::JacketCount() { return static_cast<int32>(UE_ARRAY_COUNT(CharacterJackets)); }
int32 FUOCharacterOptions::BuildCount() { return static_cast<int32>(UE_ARRAY_COUNT(CharacterBuilds)); }
int32 FUOCharacterOptions::BackgroundCount() { return static_cast<int32>(UE_ARRAY_COUNT(CharacterBackgrounds)); }

FString FUOCharacterOptions::Name(int32 Index) { return CharacterNames[Wrap(Index, NameCount())]; }
FString FUOCharacterOptions::JacketName(int32 Index) { return CharacterJackets[Wrap(Index, JacketCount())].Name; }
FLinearColor FUOCharacterOptions::JacketColor(int32 Index) { return CharacterJackets[Wrap(Index, JacketCount())].Color; }
FString FUOCharacterOptions::BuildName(int32 Index) { return CharacterBuilds[Wrap(Index, BuildCount())].Name; }
FVector2D FUOCharacterOptions::BuildScale(int32 Index) { return CharacterBuilds[Wrap(Index, BuildCount())].Scale; }
const FUOCharacterOptions::FBackground& FUOCharacterOptions::Background(int32 Index) { return CharacterBackgrounds[Wrap(Index, BackgroundCount())]; }
