#pragma once

#include "CoreMinimal.h"

/** One thing hidden in the city for a detective who looks. */
struct FUOStash
{
	/** Matches the conversation "stash_<Id>" and the flag "stash_<Id>_found". */
	const TCHAR* Id;
	/** Where it is. X is north, Y is east. */
	double X;
	double Y;
	/** What the prompt says when the detective is standing over it. */
	const TCHAR* Prompt;
};

/**
 * Everything hidden in the city. None of it is marked on the compass: it is
 * found by walking the back of a street and noticing a small dark box. Each
 * one opens a conversation that says what it is and, for some, asks what the
 * detective does with it.
 */
namespace UOStashes
{
	inline const TArray<FUOStash>& All()
	{
		static const TArray<FUOStash> Stashes =
		{
			{ TEXT("downtown_cash"),     3000.0,   24450.0, TEXT("Look behind the loose panel") },
			{ TEXT("downtown_photos"),   9350.0,   33000.0, TEXT("Open the envelope taped under the bench") },
			{ TEXT("downtown_ledger"),  -10000.0,  44450.0, TEXT("Check the drain cover") },
			{ TEXT("suburb_guns"),      -17330.0,   5000.0, TEXT("Look inside the meter box") },
			{ TEXT("suburb_cash"),      -30000.0,  -8720.0, TEXT("Lift the paving slab") },
			{ TEXT("industrial_plates"), 24450.0,  -5000.0, TEXT("Open the oil drum") },
			{ TEXT("port_manifest"),     33000.0,   3450.0, TEXT("Read the clipboard wedged in the fence") },
			{ TEXT("country_slips"),      -600.0, -30000.0, TEXT("Look inside the mile marker") },
			{ TEXT("millbrook_guns"),     4000.0, -45330.0, TEXT("Open the feed sack") },
			{ TEXT("chinatown_note"),    19500.0,  17830.0, TEXT("Read the note tucked behind the pipe") },
			{ TEXT("chinatown_ledger"),  24330.0,  12500.0, TEXT("Open the crate with the broken seal") }
		};
		return Stashes;
	}
}
