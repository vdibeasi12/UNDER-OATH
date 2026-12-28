#pragma once

#include "CoreMinimal.h"
#include "Core/UOStateRules.h"

/**
 * One of the campaign's endings, defined in a data file.
 *
 * An ending has any number of routes. A route is a list of conditions on the
 * whole campaign state: decisions from any mission, evidence, who survived,
 * reputation, standing with each organization. The ending is eligible when
 * every condition of at least one route passes. An ending with no routes is
 * always eligible, and acts as the fallback.
 */
struct UNDEROATH_API FUOEndingDef
{
	FName Id;
	FString Source;
	FText Title;
	FText Outcome;
	FText Text;
	/** Lower numbers are checked first. */
	int32 Order = 0;
	TArray<TArray<FUOStateCondition>> Routes;

	bool IsEligible(const FUOPersistentState& State) const;

	static bool ParseJson(const FString& JsonText, FUOEndingDef& Out, FString& OutError);

	/** The first eligible ending in Order. Endings must already be sorted. Null if none is eligible. */
	static const FUOEndingDef* Choose(const TArray<FUOEndingDef>& SortedEndings, const FUOPersistentState& State);
};
