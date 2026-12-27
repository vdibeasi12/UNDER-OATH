#pragma once

#include "CoreMinimal.h"
#include "Core/UOStateRules.h"

/** One line on the objective list. Complete when all its conditions pass. */
struct UNDEROATH_API FUOObjectiveDef
{
	FName Id;
	FText Text;
	bool bOptional = false;
	TArray<FUOStateCondition> Complete;

	bool IsComplete(const FUOPersistentState& State) const;
};

/**
 * One line of the mission review.
 * Performance lines add up to the S-F rating. Conduct lines never change the
 * rating; a conduct line whose conditions pass is listed as a flag on the
 * review. This keeps "did the job get done" apart from "how was it done".
 */
struct UNDEROATH_API FUORatingLineDef
{
	FText Label;
	int32 Points = 0;
	bool bConduct = false;
	TArray<FUOStateCondition> Conditions;
};

struct UNDEROATH_API FUOMissionScore
{
	int32 Earned = 0;
	int32 Total = 0;
	FString Grade;
	/** Parallel to the mission's performance lines: true where the points were earned. */
	TArray<bool> PerformanceEarned;
	TArray<FText> ConductFlags;
};

/**
 * A mission, defined in a data file. Missions are driven entirely by the
 * persistent state: a mission is available when its requirements pass, its
 * objectives tick off as their conditions become true, and it completes when
 * every required objective is done. See Docs/MODDING.md.
 */
struct UNDEROATH_API FUOMissionDef
{
	FName Id;
	FString Source;
	FText Title;
	FText Briefing;
	int32 Chapter = 1;
	int32 Order = 0;
	TArray<FUOStateCondition> Requires;
	TArray<FUOObjectiveDef> Objectives;
	TArray<FUORatingLineDef> Rating;
	TArray<FUOStateEffect> OnComplete;
	/**
	 * Applied in place of playing the mission when the player jumps past it
	 * from the mission list. It should leave the state as a typical, by-the-book
	 * play-through would, so that later missions have what they depend on.
	 */
	TArray<FUOStateEffect> SkipEffects;

	bool IsAvailable(const FUOPersistentState& State) const;
	bool AreRequiredObjectivesComplete(const FUOPersistentState& State) const;
	FUOMissionScore Score(const FUOPersistentState& State) const;

	/** S 95+, A 85+, B 70+, C 55+, D 40+, otherwise F. A mission with no performance lines scores A. */
	static FString GradeFor(int32 Earned, int32 Total);

	static bool ParseJson(const FString& JsonText, FUOMissionDef& Out, FString& OutError);
};
