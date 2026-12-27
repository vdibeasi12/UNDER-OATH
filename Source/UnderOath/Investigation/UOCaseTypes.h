#pragma once

#include "CoreMinimal.h"
#include "Core/UOStateRules.h"

/** One collectable piece of evidence. Defined inside its case file. */
struct UNDEROATH_API FUOEvidenceDef
{
	FName Id;
	FName CaseId;
	FText Name;
	FText Description;
};

/**
 * A case: what the detective is investigating and the evidence that belongs
 * to it. See Docs/MODDING.md for the file format.
 */
struct UNDEROATH_API FUOCaseDef
{
	FName Id;
	FString Source;
	FText Title;
	FText Summary;
	/** The case appears in the case file only when these all pass. Empty = always. */
	TArray<FUOStateCondition> Conditions;
	TArray<FUOEvidenceDef> Evidence;

	int32 CountCollected(const FUOPersistentState& State) const;

	static bool ParseJson(const FString& JsonText, FUOCaseDef& Out, FString& OutError);
};
