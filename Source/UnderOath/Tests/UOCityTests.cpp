#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "World/UOCityBuilder.h"
#include "Vehicles/UOVehicle.h"
#include "World/UOAmbientLife.h"
#include "Core/UODataFiles.h"
#include "World/UOCityDirector.h"
#include "World/UODispatch.h"
#include "World/UOStashes.h"
#include "World/UOStores.h"
#include "World/UOFleeingCar.h"
#include "World/UOHelicopter.h"
#include "World/UOPlates.h"
#include "World/UOStreetCrime.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOCityRoadSplitTest,
	"UnderOath.City.RoadsSplitAtJunctions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOCityRoadSplitTest::RunTest(const FString& Parameters)
{
	// A crossroads: two roads that cross in the middle become four segments.
	TArray<FUORoad> Roads;
	FUORoad NorthSouth;
	NorthSouth.bAlongX = true;
	NorthSouth.Fixed = 0.0f;
	NorthSouth.Min = -1000.0f;
	NorthSouth.Max = 1000.0f;
	Roads.Add(NorthSouth);

	FUORoad EastWest;
	EastWest.bAlongX = false;
	EastWest.Fixed = 0.0f;
	EastWest.Min = -1000.0f;
	EastWest.Max = 1000.0f;
	Roads.Add(EastWest);

	TArray<FUORoadSegment> Segments;
	FUOCityBuilder::SplitIntoSegments(Roads, Segments);
	TestEqual(TEXT("A crossroads is four segments"), Segments.Num(), 4);

	// A T-junction: the side road ends on the main road, which is cut in two.
	Roads[1].Min = 0.0f;
	FUOCityBuilder::SplitIntoSegments(Roads, Segments);
	TestEqual(TEXT("A T-junction is three segments"), Segments.Num(), 3);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOCityLayoutTest,
	"UnderOath.City.LayoutIsConnected",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOCityLayoutTest::RunTest(const FString& Parameters)
{
	TArray<FUORoad> Roads;
	FUOCityBuilder::LayOutRoads(Roads);
	TArray<FUORoadSegment> Segments;
	FUOCityBuilder::SplitIntoSegments(Roads, Segments);

	TestTrue(TEXT("The city has a real road network"), Segments.Num() > 100);

	// Every road must be reachable from the precinct's street, or a district is cut off.
	const auto Key = [](const FVector2D& Point)
	{
		return FIntPoint(FMath::RoundToInt32(static_cast<float>(Point.X) / 100.0f), FMath::RoundToInt32(static_cast<float>(Point.Y) / 100.0f));
	};

	TMap<FIntPoint, TArray<int32>> Junctions;
	for (int32 Index = 0; Index < Segments.Num(); ++Index)
	{
		Junctions.FindOrAdd(Key(Segments[Index].A)).Add(Index);
		Junctions.FindOrAdd(Key(Segments[Index].B)).Add(Index);
	}

	TSet<int32> Reached;
	TArray<int32> Queue;
	Queue.Add(0);
	Reached.Add(0);
	while (Queue.Num() > 0)
	{
		const int32 Current = Queue.Pop();
		const FIntPoint Ends[] = { Key(Segments[Current].A), Key(Segments[Current].B) };
		for (const FIntPoint& End : Ends)
		{
			for (const int32 Next : Junctions.FindChecked(End))
			{
				if (!Reached.Contains(Next))
				{
					Reached.Add(Next);
					Queue.Add(Next);
				}
			}
		}
	}
	TestEqual(TEXT("Every road segment can be reached by road"), Reached.Num(), Segments.Num());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUODispatchDirectionTest,
	"UnderOath.City.DispatchDirections",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUODispatchDirectionTest::RunTest(const FString& Parameters)
{
	// X is north and Y is east, the same as the compass on the HUD.
	const FVector2D Here(0.0, 0.0);
	TestTrue(TEXT("+X is north"), AUODispatch::DirectionWord(Here, FVector2D(1000.0, 0.0)) == TEXT("north"));
	TestTrue(TEXT("+Y is east"), AUODispatch::DirectionWord(Here, FVector2D(0.0, 1000.0)) == TEXT("east"));
	TestTrue(TEXT("-X is south"), AUODispatch::DirectionWord(Here, FVector2D(-1000.0, 0.0)) == TEXT("south"));
	TestTrue(TEXT("-Y is west"), AUODispatch::DirectionWord(Here, FVector2D(0.0, -1000.0)) == TEXT("west"));
	TestTrue(TEXT("Diagonals are named"), AUODispatch::DirectionWord(Here, FVector2D(1000.0, -1000.0)) == TEXT("north-west"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOPursuitRulesTest,
	"UnderOath.City.PursuitRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOPursuitRulesTest::RunTest(const FString& Parameters)
{
	// At a crossroads with the detective to the south, the driver goes north.
	TArray<FVector2D> FarEnds;
	FarEnds.Add(FVector2D(0.0, 5000.0));
	FarEnds.Add(FVector2D(5000.0, 0.0));
	FarEnds.Add(FVector2D(0.0, -5000.0));
	TestEqual(TEXT("Driver turns away from the detective"), FUOPursuitMath::ChooseExit(FarEnds, FVector2D(-3000.0, 0.0)), 1);
	TestEqual(TEXT("No road means no choice"), FUOPursuitMath::ChooseExit(TArray<FVector2D>(), FVector2D::ZeroVector), static_cast<int32>(INDEX_NONE));

	TestTrue(TEXT("On their tail wears them down"), FUOPursuitMath::PressureRate(1000.0f, false) > 0.0f);
	TestTrue(TEXT("Boxing them in is faster"), FUOPursuitMath::PressureRate(1000.0f, true) > FUOPursuitMath::PressureRate(1000.0f, false));
	TestTrue(TEXT("Falling behind lets them recover"), FUOPursuitMath::PressureRate(9000.0f, false) < 0.0f);
	TestTrue(TEXT("A siren wears them down faster"), FUOPursuitMath::PressureRate(1000.0f, false, true) > FUOPursuitMath::PressureRate(1000.0f, false, false));
	TestTrue(TEXT("The roof lights take turns"), FUOSirenMath::IsRedLit(0.0) != FUOSirenMath::IsRedLit(0.25));
	TestTrue(TEXT("Traffic beside a siren pulls over"), FUOSirenMath::TrafficYields(1000.0f));
	TestFalse(TEXT("Traffic far from a siren carries on"), FUOSirenMath::TrafficYields(20000.0f));
	TestTrue(TEXT("A car on flat tyres is slower"), FUOPursuitMath::SpeedOnFlats(2000.0f) < 2000.0f);
	TestTrue(TEXT("But it still moves"), FUOPursuitMath::SpeedOnFlats(2000.0f) > 500.0f);
	TestFalse(TEXT("The helicopter does not fly for nothing"), FUOAirSupport::MayRequest(false, 10000.0f));
	TestTrue(TEXT("It flies for a live call"), FUOAirSupport::MayRequest(true, 10000.0f));
	TestFalse(TEXT("It does not come back straight away"), FUOAirSupport::MayRequest(true, 30.0f));
	TestTrue(TEXT("It circles at its orbit radius"), FMath::IsNearlyEqual(static_cast<float>(FVector2D::Distance(FUOAirSupport::OrbitPoint(FVector2D(500.0, -300.0), 7.0f), FVector2D(500.0, -300.0))), FUOAirSupport::OrbitRadius(), 1.0f));
	TestTrue(TEXT("In sight but not close holds steady"), FMath::IsNearlyZero(FUOPursuitMath::PressureRate(2500.0f, false)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUODistrictsTest,
	"UnderOath.City.Districts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUODistrictsTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("The precinct is in the core"), FUOCityBuilder::DistrictAt(FVector2D(0.0, 0.0)) == FName(TEXT("core")));
	TestTrue(TEXT("East is downtown"), FUOCityBuilder::DistrictAt(FVector2D(0.0, 29000.0)) == FName(TEXT("downtown")));
	TestTrue(TEXT("South is the suburbs"), FUOCityBuilder::DistrictAt(FVector2D(-23000.0, -1000.0)) == FName(TEXT("suburbs")));
	TestTrue(TEXT("North is the industrial zone"), FUOCityBuilder::DistrictAt(FVector2D(18000.0, -2000.0)) == FName(TEXT("industrial")));
	TestTrue(TEXT("Further north is the port"), FUOCityBuilder::DistrictAt(FVector2D(34000.0, -2000.0)) == FName(TEXT("port")));
	TestTrue(TEXT("West is the country"), FUOCityBuilder::DistrictAt(FVector2D(-1100.0, -45000.0)) == FName(TEXT("country")));

	// Every district has roads in it, so people who keep to one can always be placed somewhere.
	TArray<FUORoad> Roads;
	TArray<FUORoadSegment> Segments;
	FUOCityBuilder::LayOutRoads(Roads);
	FUOCityBuilder::SplitIntoSegments(Roads, Segments);
	TSet<FName> Found;
	for (const FUORoadSegment& Segment : Segments)
	{
		Found.Add(FUOCityBuilder::DistrictAt((Segment.A + Segment.B) * 0.5));
	}
	TestTrue(TEXT("North-east is Chinatown"), FUOCityBuilder::DistrictAt(FVector2D(19000.0, 16000.0)) == FName(TEXT("chinatown")));
	TestTrue(TEXT("Chinatown does not swallow downtown"), FUOCityBuilder::DistrictAt(FVector2D(13000.0, 16000.0)) == FName(TEXT("downtown")));
	TestTrue(TEXT("Chinatown does not swallow the industrial zone"), FUOCityBuilder::DistrictAt(FVector2D(18000.0, 5000.0)) == FName(TEXT("industrial")));
	TestEqual(TEXT("All seven districts have roads"), Found.Num(), 7);

	FUOPedestrianType Kind;
	FString Error;
	TestTrue(TEXT("A kind can be tied to districts"), FUOPedestrianType::ParseJson(TEXT("{\"id\":\"t\",\"name\":\"T\",\"districts\":[\"Downtown\",\"port\"],\"stands\":true}"), Kind, Error));
	TestEqual(TEXT("Both districts are read"), Kind.Districts.Num(), 2);
	TestTrue(TEXT("District names are not case sensitive"), Kind.Districts.Contains(FName(TEXT("downtown"))));
	TestTrue(TEXT("Standing is read"), Kind.bStands);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOCityPacingTest,
	"UnderOath.City.PacingAndStashes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOCityPacingTest::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("Nothing starts while something else is going on"), FUOCityPacing::MayStart(true, 1000.0f, false));
	TestFalse(TEXT("Not even something the detective asked for"), FUOCityPacing::MayStart(true, 1000.0f, true));
	TestFalse(TEXT("The city takes a breath after an incident"), FUOCityPacing::MayStart(false, 5.0f, false));
	TestTrue(TEXT("A requested call skips the breath"), FUOCityPacing::MayStart(false, 5.0f, true));
	TestTrue(TEXT("After the breath, the next thing may start"), FUOCityPacing::MayStart(false, FUOCityPacing::QuietGap() + 1.0f, false));

	// Every hidden thing has a conversation, and no two share an id or a spot.
	TArray<UODataFiles::FLoadedFile> Files;
	UODataFiles::LoadJsonFiles(TEXT("Dialogue"), Files);
	TSet<FString> Ids;
	TestTrue(TEXT("There are several things hidden in the city"), UOStashes::All().Num() >= 8);
	for (const FUOStash& Stash : UOStashes::All())
	{
		const FString Wanted = FString::Printf(TEXT("\"id\": \"stash_%s\""), Stash.Id);
		const bool bHasConversation = Files.ContainsByPredicate([&Wanted](const UODataFiles::FLoadedFile& File) { return File.Text.Contains(Wanted); });
		TestTrue(*FString::Printf(TEXT("stash_%s has a conversation"), Stash.Id), bHasConversation);
		TestFalse(*FString::Printf(TEXT("stash_%s is not listed twice"), Stash.Id), Ids.Contains(Stash.Id));
		Ids.Add(Stash.Id);
	}

	// Stores: each has a conversation, a door in one of its four walls, room to stand in, and ground of its own.
	const TArray<FUOStore>& Stores = UOStores::All();
	TestTrue(TEXT("There are several stores"), Stores.Num() >= 5);
	for (int32 Index = 0; Index < Stores.Num(); ++Index)
	{
		const FUOStore& Store = Stores[Index];
		const FString Wanted = FString::Printf(TEXT("\"id\": \"store_%s\""), Store.Id);
		TestTrue(*FString::Printf(TEXT("store_%s has a conversation"), Store.Id),
			Files.ContainsByPredicate([&Wanted](const UODataFiles::FLoadedFile& File) { return File.Text.Contains(Wanted); }));
		TestTrue(*FString::Printf(TEXT("store_%s has a door"), Store.Id), Store.DoorSide >= 0 && Store.DoorSide <= 3);
		TestTrue(*FString::Printf(TEXT("store_%s is big enough to walk into"), Store.Id), Store.X1 - Store.X0 >= 600.0 && Store.Y1 - Store.Y0 >= 600.0);

		const FVector2D Step = Store.Doorstep();
		TestTrue(*FString::Printf(TEXT("store_%s has its doorstep outside"), Store.Id), Step.X < Store.X0 || Step.X > Store.X1 || Step.Y < Store.Y0 || Step.Y > Store.Y1);
		const FVector2D Counter = Store.CounterSpot();
		TestTrue(*FString::Printf(TEXT("store_%s has its counter inside"), Store.Id), Counter.X > Store.X0 && Counter.X < Store.X1 && Counter.Y > Store.Y0 && Counter.Y < Store.Y1);

		for (int32 OtherIndex = Index + 1; OtherIndex < Stores.Num(); ++OtherIndex)
		{
			TestFalse(*FString::Printf(TEXT("store_%s does not stand on another store"), Store.Id), Store.Overlaps(Stores[OtherIndex]));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOPlatesTest,
	"UnderOath.City.PlateRecords",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOPlatesTest::RunTest(const FString& Parameters)
{
	const FUOPlateRecord First = FUOPlates::Lookup(12345);
	const FUOPlateRecord Again = FUOPlates::Lookup(12345);
	TestEqual(TEXT("The same car always has the same plate"), First.Plate, Again.Plate);
	TestEqual(TEXT("And the same owner"), First.Owner, Again.Owner);
	TestTrue(TEXT("And the same status"), First.Status == Again.Status);
	TestEqual(TEXT("A plate is three letters, a dash and four digits"), First.Plate.Len(), 8);
	TestTrue(TEXT("The dash is in the middle"), First.Plate[3] == TEXT('-'));
	TestTrue(TEXT("The report names the plate"), FUOPlates::Describe(First).Contains(First.Plate));

	// Nobody in traffic shares a name with someone in the story, and most cars are clean.
	const TCHAR* StoryNames[] = { TEXT("Reed"), TEXT("Harlan"), TEXT("Calloway"), TEXT("Kingsley"), TEXT("Vance"), TEXT("Chen"), TEXT("Hale"), TEXT("Moretti"), TEXT("Volkov"), TEXT("Varela"), TEXT("Marcus"), TEXT("Victor"), TEXT("Liang"), TEXT("Rourke"), TEXT("Whitlock"), TEXT("Brandt"), TEXT("Dana"), TEXT("Mitchell"), TEXT("Brooks"), TEXT("Mercer"), TEXT("Briggs") };
	int32 Stolen = 0;
	int32 Expired = 0;
	const int32 Sample = 2000;
	for (int32 Identity = 1; Identity <= Sample; ++Identity)
	{
		const FUOPlateRecord Record = FUOPlates::Lookup(Identity * 7919);
		Stolen += Record.Status == EUOPlateStatus::Stolen ? 1 : 0;
		Expired += Record.Status == EUOPlateStatus::Expired ? 1 : 0;
		for (const TCHAR* StoryName : StoryNames)
		{
			if (Record.Owner.Contains(StoryName))
			{
				AddError(FString::Printf(TEXT("A car is registered to %s, which clashes with the story."), *Record.Owner));
				return false;
			}
		}
	}
	TestTrue(TEXT("Some cars are stolen"), Stolen > Sample / 40);
	TestTrue(TEXT("But not many"), Stolen < Sample / 6);
	TestTrue(TEXT("Some have lapsed paperwork"), Expired > Sample / 30);
	TestTrue(TEXT("Most cars are clean"), Sample - Stolen - Expired > Sample * 7 / 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUORoadSafetyTest,
	"UnderOath.City.RoadSafety",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUORoadSafetyTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("A fast car on top of someone hits them"), FUORoadSafety::IsStruck(2000.0f, 100.0f));
	TestTrue(TEXT("Someone inside a wall is moved toward the road"), FUORoadSafety::NudgeTowardRoad(480.0f, 500.0f) < 480.0f);
	TestTrue(TEXT("But never onto the road itself"), FUORoadSafety::NudgeTowardRoad(260.0f, 500.0f) > 250.0f);
	TestTrue(TEXT("The kerb line is off the carriageway"), FUORoadSafety::KerbLine(500.0f) > 250.0f);
	TestFalse(TEXT("A crawling car does not"), FUORoadSafety::IsStruck(200.0f, 100.0f));
	TestFalse(TEXT("A fast car that misses does not"), FUORoadSafety::IsStruck(2000.0f, 400.0f));

	int32 Public = 0;
	int32 Affairs = 0;
	int32 Integrity = 0;
	FUORoadSafety::Penalty(false, Public, Affairs, Integrity);
	TestTrue(TEXT("Hitting someone costs public reputation"), Public < 0);
	TestTrue(TEXT("Hitting someone interests Internal Affairs"), Affairs > 0);
	TestTrue(TEXT("Hitting someone without a siren costs integrity"), Integrity < 0);

	int32 SirenPublic = 0;
	int32 SirenAffairs = 0;
	int32 SirenIntegrity = 0;
	FUORoadSafety::Penalty(true, SirenPublic, SirenAffairs, SirenIntegrity);
	TestTrue(TEXT("An emergency run is judged less harshly"), SirenPublic > Public && SirenAffairs < Affairs);
	TestTrue(TEXT("But it still costs"), SirenPublic < 0 && SirenAffairs > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOStreetCrimeTypesTest,
	"UnderOath.City.StreetCrimeTypes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOStreetCrimeTypesTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("There are several kinds of street crime"), AUOStreetCrime::NumTypes() >= 5);

	bool bAnyQuiet = false;
	bool bAnyAgainstPlayer = false;
	for (int32 Index = 0; Index < AUOStreetCrime::NumTypes(); ++Index)
	{
		const FUOStreetCrimeType& Type = AUOStreetCrime::GetType(Index);
		TestTrue(TEXT("Every kind has a title"), FString(Type.Title).Len() > 0);
		TestTrue(TEXT("Every kind says what the detective sees"), FString(Type.Seen).Len() > 0);
		TestTrue(TEXT("Every kind says how it ends"), FString(Type.Stopped).Len() > 0);
		TestTrue(TEXT("Every kind has between one and three offenders"), Type.Offenders >= 1 && Type.Offenders <= 3);
		TestTrue(TEXT("Stopping it is worth something"), Type.Reward > 0);
		bAnyQuiet = bAnyQuiet || !Type.bViolent;
		bAnyAgainstPlayer = bAnyAgainstPlayer || Type.bAgainstPlayer;
	}
	TestTrue(TEXT("Not every crime is a gunfight"), bAnyQuiet);
	TestTrue(TEXT("The detective can be the victim"), bAnyAgainstPlayer);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
