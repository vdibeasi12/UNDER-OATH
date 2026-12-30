#pragma once

#include "CoreMinimal.h"
#include "Core/UOGameTypes.h"

/**
 * The detective's whole career, boiled down for the ending screen.
 * Worked out from the persistent state alone, so it can be tested without a world.
 */
struct UNDEROATH_API FUOCareerSummary
{
	FString DetectiveName;
	int32 MissionsCompleted = 0;
	/** Missions that were actually played and rated, not filled in by "start at a mission". */
	int32 MissionsRated = 0;
	int32 PointsEarned = 0;
	int32 PointsPossible = 0;
	/** S to F across every rated mission, or "-" if none were rated. */
	FString CareerGrade;
	int32 SideJobsDone = 0;
	/** Things to be proud of. */
	TArray<FString> Commendations;
	/** Things on the file. */
	TArray<FString> Marks;

	static FUOCareerSummary Build(const FUOPersistentState& State);
};
