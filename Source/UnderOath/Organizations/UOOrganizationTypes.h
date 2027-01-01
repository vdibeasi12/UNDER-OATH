#pragma once

#include "CoreMinimal.h"
#include "Core/UOStateRules.h"

/** How a gang is holding up under police pressure. */
enum class EUOGangStatus : uint8
{
	/** Running its streets as usual. */
	Established,
	/** Feeling it, but intact. */
	UnderPressure,
	/** Its leader is in custody. Rivals start working its streets. */
	Leaderless,
	/** Finished as a gang. Its streets belong to whoever takes them. */
	Broken
};

/** The rules that turn police pressure into what happens on the street, kept apart so they can be tested. */
struct UNDEROATH_API FUOFactionRules
{
	static EUOGangStatus StatusFor(int32 Pressure);
	static const TCHAR* StatusLabel(EUOGangStatus Status);

	/** Whether a rival, and not the home gang, commits the next gang crime on these streets. Roll is 0 or 1. */
	static bool RivalActs(EUOGangStatus HomeStatus, bool bRivalAvailable, int32 Roll);
};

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
	/** Organizations it does business with without answering to them. Such an arrangement can sour. */
	TArray<FName> Partners;
	/** What one of its people is called on the street, such as "Iron Jackal". */
	FText MemberName;

	bool IsGang() const { return Type == FName(TEXT("gang")); }
	/** The organization is listed only when these all pass. Empty = known from the start. */
	TArray<FUOStateCondition> KnownWhen;

	bool IsKnown(const FUOPersistentState& State) const;

	static bool ParseJson(const FString& JsonText, FUOOrganizationDef& Out, FString& OutError);
};
