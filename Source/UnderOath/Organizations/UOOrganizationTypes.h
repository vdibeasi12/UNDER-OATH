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

	/** "family" for the large organizations, "gang" for the crews that work particular streets. */
	FName Type = FName(TEXT("family"));
	/** The colour its people wear. */
	FLinearColor Color = FLinearColor(0.3f, 0.3f, 0.3f);
	/** Parts of the map it works (see FUOCityBuilder::DistrictAt). Empty = nowhere in particular. */
	TArray<FName> Districts;
	/** The organization a gang usually answers to. None = nobody. */
	FName Parent;
	/** Organizations it is at odds with. */
	TArray<FName> Rivals;
	/** What one of its people is called on the street, such as "Iron Jackal". */
	FText MemberName;

	bool IsGang() const { return Type == FName(TEXT("gang")); }
	/** The organization is listed only when these all pass. Empty = known from the start. */
	TArray<FUOStateCondition> KnownWhen;

	bool IsKnown(const FUOPersistentState& State) const;

	static bool ParseJson(const FString& JsonText, FUOOrganizationDef& Out, FString& OutError);
};
