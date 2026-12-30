#include "Endings/UOCareerSummary.h"
#include "Missions/UOMissionTypes.h"

FUOCareerSummary FUOCareerSummary::Build(const FUOPersistentState& State)
{
	FUOCareerSummary Summary;
	Summary.DetectiveName = FUOCharacterOptions::Name(State.Profile.NameIndex);
	Summary.MissionsCompleted = State.CompletedMissions.Num();

	for (const FUOMissionResult& Result : State.CompletedMissions)
	{
		if (Result.Total > 0)
		{
			++Summary.MissionsRated;
			Summary.PointsEarned += Result.Earned;
			Summary.PointsPossible += Result.Total;
		}
	}
	Summary.CareerGrade = Summary.PointsPossible > 0 ? FUOMissionDef::GradeFor(Summary.PointsEarned, Summary.PointsPossible) : FString(TEXT("-"));

	const TCHAR* SideJobs[] = { TEXT("side_depot_done"), TEXT("side_motel_done"), TEXT("side_chopshop_done"), TEXT("side_bar_done"), TEXT("side_garage_done") };
	for (const TCHAR* Job : SideJobs)
	{
		if (State.HasDiscovery(Job))
		{
			++Summary.SideJobsDone;
		}
	}

	struct FFlagLine
	{
		const TCHAR* Flag;
		const TCHAR* Line;
	};

	const FFlagLine Good[] =
	{
		{ TEXT("force_made_arrest"), TEXT("Took armed suspects alive") },
		{ TEXT("m12_family_safe"), TEXT("Got an informant's family out of East Borough") },
		{ TEXT("m16_civilians_safe"), TEXT("Everyone got out of Lucky's Diner") },
		{ TEXT("m19_victim_saved"), TEXT("Stayed with the wounded until help came") },
		{ TEXT("harlan_arrested"), TEXT("Arrested the Commissioner") },
		{ TEXT("leak_arrested"), TEXT("Found the leak in the task force, with proof") },
		{ TEXT("families_arrested"), TEXT("Every family leader in custody") },
		{ TEXT("m24_witnesses_safe"), TEXT("The witnesses lived") },
		{ TEXT("m24_precinct_held"), TEXT("The precinct held") },
		{ TEXT("m22_kept_own_pages"), TEXT("Left the record complete, including your own pages") }
	};
	for (const FFlagLine& Entry : Good)
	{
		if (State.HasDiscovery(Entry.Flag))
		{
			Summary.Commendations.Add(Entry.Line);
		}
	}
	if (Summary.SideJobsDone > 0)
	{
		Summary.Commendations.Add(FString::Printf(TEXT("Cleared %d of 5 calls from the duty board"), Summary.SideJobsDone));
	}

	if (State.DispatchCallsAnswered > 0)
	{
		Summary.Commendations.Add(FString::Printf(TEXT("Answered %d radio calls out in the city"), State.DispatchCallsAnswered));
	}

	const FFlagLine Bad[] =
	{
		{ TEXT("force_shot_surrendered"), TEXT("Shot a suspect who had surrendered") },
		{ TEXT("m04_took_money"), TEXT("Took money from the Morettis") },
		{ TEXT("m13_tampered"), TEXT("Removed pages from an evidence record") },
		{ TEXT("m13_blamed_partner"), TEXT("Shifted blame onto your partner") },
		{ TEXT("m15_wrong"), TEXT("Accused an innocent officer") },
		{ TEXT("m16_civilians_hurt"), TEXT("Civilians were hurt while you secured evidence") },
		{ TEXT("m17_joined"), TEXT("Accepted a position from the Commissioner") },
		{ TEXT("m19_victim_dead"), TEXT("Left the wounded to go after the car") },
		{ TEXT("m22_destroyed"), TEXT("Destroyed evidence of your own conduct") },
		{ TEXT("m23_betrayed"), TEXT("Accepted the syndicate's offer") },
		{ TEXT("varela_controlled"), TEXT("Took control of a criminal financial network") },
		{ TEXT("families_controlled"), TEXT("Took control of organized crime in Blackridge") },
		{ TEXT("families_hit"), TEXT("Arranged a massacre") }
	};
	for (const FFlagLine& Entry : Bad)
	{
		if (State.HasDiscovery(Entry.Flag))
		{
			Summary.Marks.Add(Entry.Line);
		}
	}
	if (State.HasChoice(TEXT("M05_Eddie"), TEXT("Sold")))
	{
		Summary.Marks.Add(TEXT("Sold an informant"));
	}

	return Summary;
}
