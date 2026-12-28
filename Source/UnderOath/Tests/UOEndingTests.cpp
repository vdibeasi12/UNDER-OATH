#include "CoreMinimal.h"
#include "Core/UODataFiles.h"
#include "Core/UOGameTypes.h"
#include "Core/UOStateRules.h"
#include "Endings/UOEndingTypes.h"
#include "Misc/AutomationTest.h"
#include "Missions/UOMissionTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	void EndingTestLoad(TArray<FUOEndingDef>& OutEndings, FAutomationTestBase& Test)
	{
		TArray<UODataFiles::FLoadedFile> Files;
		UODataFiles::LoadJsonFiles(TEXT("Endings"), Files);
		for (const UODataFiles::FLoadedFile& File : Files)
		{
			FUOEndingDef Ending;
			FString Error;
			if (!FUOEndingDef::ParseJson(File.Text, Ending, Error))
			{
				Test.AddError(FString::Printf(TEXT("%s: %s"), *File.Path, *Error));
				continue;
			}
			OutEndings.Add(MoveTemp(Ending));
		}
		OutEndings.StableSort([](const FUOEndingDef& A, const FUOEndingDef& B) { return A.Order < B.Order; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOEndingFilesTest,
	"UnderOath.Endings.BaseGameFilesAreValid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOEndingFilesTest::RunTest(const FString& Parameters)
{
	TArray<FUOEndingDef> Endings;
	EndingTestLoad(Endings, *this);

	TestEqual(TEXT("The design calls for seven endings"), Endings.Num(), 7);

	int32 Fallbacks = 0;
	for (const FUOEndingDef& Ending : Endings)
	{
		if (Ending.Routes.Num() == 0)
		{
			++Fallbacks;
		}
		TestFalse(*FString::Printf(TEXT("%s has text"), *Ending.Id.ToString()), Ending.Text.IsEmpty());
	}
	TestEqual(TEXT("Exactly one ending is the fallback"), Fallbacks, 1);
	if (Endings.Num() > 0)
	{
		TestEqual(TEXT("The fallback is checked last"), Endings.Last().Routes.Num(), 0);
	}

	// Whatever the player did, some ending applies.
	const FUOPersistentState FreshState;
	TestNotNull(TEXT("An untouched state still earns an ending"), FUOEndingDef::Choose(Endings, FreshState));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOEndingRoutesTest,
	"UnderOath.Endings.DependOnTheWholeCampaign",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOEndingRoutesTest::RunTest(const FString& Parameters)
{
	TArray<FUOEndingDef> Endings;
	EndingTestLoad(Endings, *this);

	// Play the campaign the way "start at a mission" fills it in: the by-the-book path.
	TArray<UODataFiles::FLoadedFile> Files;
	UODataFiles::LoadJsonFiles(TEXT("Missions"), Files);
	TArray<FUOMissionDef> Missions;
	for (const UODataFiles::FLoadedFile& File : Files)
	{
		FUOMissionDef Mission;
		FString Error;
		if (FUOMissionDef::ParseJson(File.Text, Mission, Error))
		{
			Missions.Add(MoveTemp(Mission));
		}
	}
	Missions.StableSort([](const FUOMissionDef& A, const FUOMissionDef& B)
	{
		return A.Chapter != B.Chapter ? A.Chapter < B.Chapter : A.Order < B.Order;
	});

	FUOPersistentState State;
	for (const FUOMissionDef& Mission : Missions)
	{
		FUOStateEffect::ApplyAll(Mission.SkipEffects, State);
		FUOMissionResult Result;
		Result.MissionId = Mission.Id;
		State.CompleteMission(Result);
	}

	const FUOEndingDef* Honest = FUOEndingDef::Choose(Endings, State);
	if (TestNotNull(TEXT("The by-the-book path earns an ending"), Honest))
	{
		TestTrue(TEXT("The by-the-book path earns The Good Detective"), Honest->Id == TEXT("good_detective"));
	}

	// The same final choice with a tampered evidence record from Chapter 3 ends differently.
	FUOPersistentState Tampered = State;
	Tampered.AddDiscovery(TEXT("m13_tampered"));
	const FUOEndingDef* Fallen = FUOEndingDef::Choose(Endings, Tampered);
	if (TestNotNull(TEXT("The tampered path earns an ending"), Fallen))
	{
		TestTrue(TEXT("An old act of corruption changes the ending"), Fallen->Id == TEXT("fallen_badge"));
	}

	// Losing the precinct in Mission 24 also changes it, with the same final choice.
	FUOPersistentState Lost = State;
	Lost.Discoveries.Remove(FName(TEXT("m24_precinct_held")));
	Lost.AddDiscovery(TEXT("m24_precinct_lost"));
	const FUOEndingDef* Outplayed = FUOEndingDef::Choose(Endings, Lost);
	if (TestNotNull(TEXT("The lost-precinct path earns an ending"), Outplayed))
	{
		TestTrue(TEXT("Losing the precinct changes the ending"), Outplayed->Id == TEXT("mastermind"));
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
