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

#endif // WITH_DEV_AUTOMATION_TESTS
