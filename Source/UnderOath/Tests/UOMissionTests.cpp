#include "CoreMinimal.h"
#include "Core/UODataFiles.h"
#include "Core/UOGameTypes.h"
#include "Misc/AutomationTest.h"
#include "Missions/UOMissionTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOMissionFlowTest,
	"UnderOath.Missions.ObjectivesAndRating",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOMissionFlowTest::RunTest(const FString& Parameters)
{
	const FString Json = TEXT(
		"{ \"id\": \"T01\", \"title\": \"Test Mission\", \"chapter\": 1, \"order\": 1,"
		"  \"objectives\": ["
		"    { \"id\": \"a\", \"text\": \"Do A\", \"complete\": [ { \"type\": \"discovery\", \"id\": \"did_a\" } ] },"
		"    { \"id\": \"b\", \"text\": \"Do B\", \"optional\": true, \"complete\": [ { \"type\": \"discovery\", \"id\": \"did_b\" } ] } ],"
		"  \"rating\": ["
		"    { \"label\": \"A done\", \"points\": 60, \"conditions\": [ { \"type\": \"discovery\", \"id\": \"did_a\" } ] },"
		"    { \"label\": \"B done\", \"points\": 40, \"conditions\": [ { \"type\": \"discovery\", \"id\": \"did_b\" } ] },"
		"    { \"label\": \"Cut a corner\", \"conduct\": true, \"conditions\": [ { \"type\": \"discovery\", \"id\": \"cut_corner\" } ] } ],"
		"  \"on_complete\": [ { \"type\": \"reputation\", \"stat\": \"DepartmentTrust\", \"amount\": 5 } ] }");

	FUOMissionDef Mission;
	FString Error;
	if (!TestTrue(TEXT("Mission parses"), FUOMissionDef::ParseJson(Json, Mission, Error)))
	{
		AddError(Error);
		return false;
	}

	FUOPersistentState State;
	TestTrue(TEXT("Mission with no requirements is available"), Mission.IsAvailable(State));
	TestFalse(TEXT("Not complete at the start"), Mission.AreRequiredObjectivesComplete(State));

	State.AddDiscovery(TEXT("did_a"));
	State.AddDiscovery(TEXT("cut_corner"));
	TestTrue(TEXT("Complete once the required objective is done, optional or not"), Mission.AreRequiredObjectivesComplete(State));

	const FUOMissionScore Score = Mission.Score(State);
	TestEqual(TEXT("Earned 60"), Score.Earned, 60);
	TestEqual(TEXT("Out of 100"), Score.Total, 100);
	TestEqual(TEXT("60 percent is a C"), Score.Grade, FString(TEXT("C")));
	TestEqual(TEXT("Conduct flag is reported"), Score.ConductFlags.Num(), 1);
	TestEqual(TEXT("Conduct does not change the points"), Score.Total, 100);

	State.AddDiscovery(TEXT("did_b"));
	TestEqual(TEXT("Full marks is an S even with a conduct flag"), Mission.Score(State).Grade, FString(TEXT("S")));

	FUOMissionResult Stored;
	Stored.MissionId = Mission.Id;
	Stored.Grade = TEXT("S");
	TestTrue(TEXT("Result is stored"), State.CompleteMission(Stored));
	TestFalse(TEXT("A mission cannot be completed twice"), State.CompleteMission(Stored));
	TestFalse(TEXT("A completed mission is no longer available"), Mission.IsAvailable(State));

	TestEqual(TEXT("Grade boundaries: 95"), FUOMissionDef::GradeFor(95, 100), FString(TEXT("S")));
	TestEqual(TEXT("Grade boundaries: 85"), FUOMissionDef::GradeFor(85, 100), FString(TEXT("A")));
	TestEqual(TEXT("Grade boundaries: 70"), FUOMissionDef::GradeFor(70, 100), FString(TEXT("B")));
	TestEqual(TEXT("Grade boundaries: 55"), FUOMissionDef::GradeFor(55, 100), FString(TEXT("C")));
	TestEqual(TEXT("Grade boundaries: 40"), FUOMissionDef::GradeFor(40, 100), FString(TEXT("D")));
	TestEqual(TEXT("Grade boundaries: 39"), FUOMissionDef::GradeFor(39, 100), FString(TEXT("F")));

	FUOMissionDef Bad;
	TestFalse(TEXT("A mission without objectives is rejected"), FUOMissionDef::ParseJson(TEXT("{ \"id\": \"x\", \"title\": \"T\" }"), Bad, Error));
	TestFalse(TEXT("An objective without conditions is rejected"), FUOMissionDef::ParseJson(
		TEXT("{ \"id\": \"x\", \"title\": \"T\", \"objectives\": [ { \"id\": \"o\", \"text\": \"O\" } ] }"), Bad, Error));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOBaseMissionFilesTest,
	"UnderOath.Missions.BaseGameFilesAreValid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOBaseMissionFilesTest::RunTest(const FString& Parameters)
{
	TArray<UODataFiles::FLoadedFile> Files;
	UODataFiles::LoadJsonFiles(TEXT("Missions"), Files);
	TestTrue(TEXT("At least one mission file exists"), Files.Num() > 0);

	bool bAnyAvailableAtStart = false;
	const FUOPersistentState FreshState;

	for (const UODataFiles::FLoadedFile& File : Files)
	{
		FUOMissionDef Mission;
		FString Error;
		if (!FUOMissionDef::ParseJson(File.Text, Mission, Error))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *File.Path, *Error));
			continue;
		}
		bAnyAvailableAtStart = bAnyAvailableAtStart || Mission.IsAvailable(FreshState);
		TestFalse(*FString::Printf(TEXT("%s is not complete on a fresh save"), *Mission.Id.ToString()), Mission.AreRequiredObjectivesComplete(FreshState));
	}

	TestTrue(TEXT("A new game starts with a mission available"), bAnyAvailableAtStart);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOMissionSkipTest,
	"UnderOath.Missions.StartAtAnyMission",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOMissionSkipTest::RunTest(const FString& Parameters)
{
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

	// Jumping to mission N must leave N available, unfinished, and every earlier
	// mission's objectives satisfied (so the skip matches a real play-through).
	for (int32 Target = 0; Target < Missions.Num(); ++Target)
	{
		FUOPersistentState State;
		for (int32 Index = 0; Index < Target; ++Index)
		{
			FUOStateEffect::ApplyAll(Missions[Index].SkipEffects, State);
			TestTrue(
				*FString::Printf(TEXT("Skip effects of %s satisfy its own objectives"), *Missions[Index].Id.ToString()),
				Missions[Index].AreRequiredObjectivesComplete(State));

			FUOMissionResult Result;
			Result.MissionId = Missions[Index].Id;
			State.CompleteMission(Result);
		}

		const FString Name = Missions[Target].Id.ToString();
		TestTrue(*FString::Printf(TEXT("%s is available after skipping to it"), *Name), Missions[Target].IsAvailable(State));
		TestFalse(*FString::Printf(TEXT("%s is not already finished after skipping to it"), *Name), Missions[Target].AreRequiredObjectivesComplete(State));
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
