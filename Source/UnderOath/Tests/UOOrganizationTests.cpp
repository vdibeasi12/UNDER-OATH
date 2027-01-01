#include "CoreMinimal.h"
#include "Core/UODataFiles.h"
#include "Core/UOGameTypes.h"
#include "Core/UOStateRules.h"
#include "Misc/AutomationTest.h"
#include "Organizations/UOOrganizationTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOOrganizationTrustTest,
	"UnderOath.Organizations.TrustIsPerOrganization",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOOrganizationTrustTest::RunTest(const FString& Parameters)
{
	FUOPersistentState State;
	TestEqual(TEXT("Unknown organization reads as zero"), State.GetOrgTrust(TEXT("volkov")), 0);

	TestEqual(TEXT("Trust is added"), State.ModifyOrgTrust(TEXT("volkov"), 15), 15);
	TestEqual(TEXT("Another organization is untouched"), State.GetOrgTrust(TEXT("moretti")), 0);
	TestEqual(TEXT("Trust clamps at zero"), State.ModifyOrgTrust(TEXT("volkov"), -100), 0);
	TestEqual(TEXT("Trust clamps at 100"), State.ModifyOrgTrust(TEXT("moretti"), 500), 100);

	FUOStateCondition Minimum;
	Minimum.Type = EUOConditionType::OrgTrustMin;
	Minimum.Id = TEXT("volkov");
	Minimum.Amount = 10;
	TestFalse(TEXT("Minimum trust condition fails at zero"), Minimum.Evaluate(State));

	FUOStateEffect Gain;
	Gain.Type = EUOEffectType::OrgTrust;
	Gain.Id = TEXT("volkov");
	Gain.Amount = 12;
	Gain.Apply(State);
	TestTrue(TEXT("Minimum trust condition passes after the effect"), Minimum.Evaluate(State));

	State.Reset();
	TestEqual(TEXT("Reset clears organization trust"), State.GetOrgTrust(TEXT("moretti")), 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOOrganizationFilesTest,
	"UnderOath.Organizations.BaseGameFilesAreValid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOOrganizationFilesTest::RunTest(const FString& Parameters)
{
	TArray<UODataFiles::FLoadedFile> Files;
	UODataFiles::LoadJsonFiles(TEXT("Organizations"), Files);
	TestTrue(TEXT("At least five organization files exist"), Files.Num() >= 5);

	const FUOPersistentState FreshState;
	int32 KnownAtStart = 0;

	for (const UODataFiles::FLoadedFile& File : Files)
	{
		FUOOrganizationDef Org;
		FString Error;
		if (!FUOOrganizationDef::ParseJson(File.Text, Org, Error))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *File.Path, *Error));
			continue;
		}
		if (Org.IsKnown(FreshState))
		{
			++KnownAtStart;
		}
	}

	// The design says the player must uncover the syndicate through investigation.
	TestEqual(TEXT("No organization is revealed at the start of a new game"), KnownAtStart, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOFactionsTest,
	"UnderOath.Organizations.GangsAndFamilies",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOFactionsTest::RunTest(const FString& Parameters)
{
	FUOPersistentState State;
	TestEqual(TEXT("Pressure starts at zero"), State.GetOrgPressure(TEXT("iron_jackals")), 0);
	TestEqual(TEXT("Pressure is added"), State.ModifyOrgPressure(TEXT("iron_jackals"), 6), 6);
	TestEqual(TEXT("Pressure on one gang leaves another alone"), State.GetOrgPressure(TEXT("black_cobras")), 0);
	TestEqual(TEXT("Pressure stops at 100"), State.ModifyOrgPressure(TEXT("iron_jackals"), 500), 100);
	TestEqual(TEXT("Pressure stops at zero"), State.ModifyOrgPressure(TEXT("iron_jackals"), -500), 0);

	TArray<UODataFiles::FLoadedFile> Files;
	UODataFiles::LoadJsonFiles(TEXT("Organizations"), Files);
	TArray<FUOOrganizationDef> All;
	for (const UODataFiles::FLoadedFile& File : Files)
	{
		FUOOrganizationDef Org;
		FString Error;
		if (FUOOrganizationDef::ParseJson(File.Text, Org, Error))
		{
			All.Add(Org);
		}
	}

	const TArray<FName> KnownDistricts = { TEXT("core"), TEXT("downtown"), TEXT("suburbs"), TEXT("industrial"), TEXT("port"), TEXT("country"), TEXT("chinatown") };
	int32 Gangs = 0;
	TSet<FName> GangDistricts;
	for (const FUOOrganizationDef& Org : All)
	{
		for (const FName District : Org.Districts)
		{
			TestTrue(*FString::Printf(TEXT("%s works a district that exists"), *Org.Id.ToString()), KnownDistricts.Contains(District));
		}
		for (const FName Rival : Org.Rivals)
		{
			TestTrue(*FString::Printf(TEXT("%s has a rival that exists"), *Org.Id.ToString()),
				All.ContainsByPredicate([Rival](const FUOOrganizationDef& Other) { return Other.Id == Rival; }));
		}
		for (const FName Partner : Org.Partners)
		{
			TestTrue(*FString::Printf(TEXT("%s has a partner that exists"), *Org.Id.ToString()),
				All.ContainsByPredicate([Partner](const FUOOrganizationDef& Other) { return Other.Id == Partner; }));
			TestFalse(*FString::Printf(TEXT("%s is not both partner and subordinate of the same organization"), *Org.Id.ToString()), Partner == Org.Parent);
		}
		if (!Org.IsGang())
		{
			continue;
		}
		++Gangs;
		TestTrue(*FString::Printf(TEXT("%s has streets of its own"), *Org.Id.ToString()), Org.Districts.Num() > 0);
		TestFalse(*FString::Printf(TEXT("%s members have a name"), *Org.Id.ToString()), Org.MemberName.IsEmpty());
		// A gang may be independent. If it answers to someone, that someone must exist and not be another gang.
		const FName Parent = Org.Parent;
		if (!Parent.IsNone())
		{
			TestTrue(*FString::Printf(TEXT("%s answers to an organization that exists and is not a gang"), *Org.Id.ToString()),
				All.ContainsByPredicate([Parent](const FUOOrganizationDef& Other) { return Other.Id == Parent && !Other.IsGang(); }));
		}
		for (const FName District : Org.Districts)
		{
			// Two gangs may not claim the same district yet: the street would not know whose crime it was.
			TestFalse(*FString::Printf(TEXT("%s does not share a district with another gang"), *Org.Id.ToString()), GangDistricts.Contains(District));
			GangDistricts.Add(District);
		}
	}
	TestTrue(TEXT("There are at least three street gangs"), Gangs >= 3);

	TestTrue(TEXT("A gang nobody has leaned on is established"), FUOFactionRules::StatusFor(0) == EUOGangStatus::Established);
	TestTrue(TEXT("Thirty is under pressure"), FUOFactionRules::StatusFor(30) == EUOGangStatus::UnderPressure);
	TestTrue(TEXT("Sixty is leaderless"), FUOFactionRules::StatusFor(60) == EUOGangStatus::Leaderless);
	TestTrue(TEXT("Ninety is broken"), FUOFactionRules::StatusFor(90) == EUOGangStatus::Broken);
	TestFalse(TEXT("An established gang keeps its streets"), FUOFactionRules::RivalActs(EUOGangStatus::Established, true, 0));
	TestFalse(TEXT("A gang under pressure keeps its streets"), FUOFactionRules::RivalActs(EUOGangStatus::UnderPressure, true, 0));
	TestTrue(TEXT("A leaderless gang loses them some of the time"), FUOFactionRules::RivalActs(EUOGangStatus::Leaderless, true, 0) && !FUOFactionRules::RivalActs(EUOGangStatus::Leaderless, true, 1));
	TestTrue(TEXT("A broken gang has lost them"), FUOFactionRules::RivalActs(EUOGangStatus::Broken, true, 1));
	TestFalse(TEXT("Nobody moves in without a rival"), FUOFactionRules::RivalActs(EUOGangStatus::Broken, false, 0));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
