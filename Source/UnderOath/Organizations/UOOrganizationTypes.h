#pragma once

#include "CoreMinimal.h"
#include "Core/UOStateRules.h"

/**
 * A criminal organization, defined in a data file. What the detective knows
 * about it is controlled by conditions, so an organization stays out of the
 * intelligence screen until the story reveals it.
 */
struct UNDEROATH_API FUOOrganizationDef
{
	FName Id;
	FString Source;
	FText Name;
	FText Kind;
	FText Leader;
	FText Business;
	FText Territory;
	FText Summary;
	int32 Order = 0;
	/** The organization is listed only when these all pass. Empty = known from the start. */
	TArray<FUOStateCondition> KnownWhen;

	bool IsKnown(const FUOPersistentState& State) const;

	static bool ParseJson(const FString& JsonText, FUOOrganizationDef& Out, FString& OutError);
};
