#include "CoreMinimal.h"
#include "Core/UOGameTypes.h"
#include "Endings/UOCareerSummary.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOCareerSummaryTest,
	"UnderOath.Endings.CareerSummary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOCareerSummaryTest::RunTest(const FString& Parameters)
{
	FUOPersistentState State;
	State.Reset();

	// One mission played and rated, one filled in by "start at a mission".
	FUOMissionResult Played;
	Played.MissionId = TEXT("M01");
	Played.Earned = 90;
	Played.Total = 100;
	Played.Grade = TEXT("A");
	State.CompleteMission(Played);

	FUOMissionResult Skipped;
	Skipped.MissionId = TEXT("M02");
	Skipped.Grade = TEXT("-");
	State.CompleteMission(Skipped);

	State.AddDiscovery(TEXT("side_depot_done"));
	State.AddDiscovery(TEXT("side_bar_done"));
	State.AddDiscovery(TEXT("force_shot_surrendered"));

	const FUOCareerSummary Summary = FUOCareerSummary::Build(State);
	TestEqual(TEXT("Both missions count as completed"), Summary.MissionsCompleted, 2);
	TestEqual(TEXT("Only the played one is rated"), Summary.MissionsRated, 1);
	TestEqual(TEXT("Career points"), Summary.PointsEarned, 90);
	TestTrue(TEXT("A career grade is worked out"), Summary.CareerGrade == TEXT("A"));
	TestEqual(TEXT("Side jobs are counted"), Summary.SideJobsDone, 2);
	TestTrue(TEXT("Shooting a surrendered suspect is on file"), Summary.Marks.Num() == 1);
	TestTrue(TEXT("The detective has a name"), !Summary.DetectiveName.IsEmpty());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOCharacterOptionsTest,
	"UnderOath.State.CharacterOptions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOCharacterOptionsTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("There are names to choose from"), FUOCharacterOptions::NameCount() >= 4);
	TestTrue(TEXT("There are jackets to choose from"), FUOCharacterOptions::JacketCount() >= 4);
	TestEqual(TEXT("Going past the end wraps to the start"), FUOCharacterOptions::Wrap(FUOCharacterOptions::JacketCount(), FUOCharacterOptions::JacketCount()), 0);
	TestEqual(TEXT("Going before the start wraps to the end"), FUOCharacterOptions::Wrap(-1, FUOCharacterOptions::BuildCount()), FUOCharacterOptions::BuildCount() - 1);

	// A saved profile with a stale index must still be usable.
	TestFalse(TEXT("An out-of-range name still resolves"), FUOCharacterOptions::Name(9999).IsEmpty());
	TestTrue(TEXT("Every background gives a bonus"), FUOCharacterOptions::Background(-3).Bonus > 0);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
