#pragma once

#include "CoreMinimal.h"

enum class EUOPlateStatus : uint8
{
	Clean,
	/** Registration has lapsed. Worth a ticket, not a chase. */
	Expired,
	/** Reported stolen. The driver will run. */
	Stolen
};

/** What the police computer returns for a licence plate. */
struct UNDEROATH_API FUOPlateRecord
{
	FString Plate;
	FString Vehicle;
	FString Owner;
	FString Town;
	EUOPlateStatus Status = EUOPlateStatus::Clean;
};

/**
 * Registration records for the cars in traffic. Every car has an identity
 * number, and the same number always gives the same record, so running a
 * plate twice gives the same answer.
 */
struct UNDEROATH_API FUOPlates
{
	static FUOPlateRecord Lookup(int32 Identity);

	/** The record as the computer prints it. */
	static FString Describe(const FUOPlateRecord& Record);
};
