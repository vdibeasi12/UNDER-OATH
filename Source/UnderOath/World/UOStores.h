#pragma once

#include "CoreMinimal.h"

/** A business the detective can walk into, and that can be robbed. X is north, Y is east. */
struct FUOStore
{
	/** Matches the conversation "store_<Id>" and the flag "store_<Id>_saved". */
	const TCHAR* Id;
	const TCHAR* Name;
	double X0;
	double Y0;
	double X1;
	double Y1;
	/** Which wall the door is in: 0 = low X (south), 1 = high X (north), 2 = low Y (west), 3 = high Y (east). */
	int32 DoorSide;
	const TCHAR* Clerk;

	FVector2D Middle() const { return FVector2D((X0 + X1) * 0.5, (Y0 + Y1) * 0.5); }

	/** A spot on the pavement just outside the door. */
	FVector2D Doorstep(double Out = 260.0) const
	{
		const FVector2D Mid = Middle();
		switch (DoorSide)
		{
		case 0:  return FVector2D(X0 - Out, Mid.Y);
		case 1:  return FVector2D(X1 + Out, Mid.Y);
		case 2:  return FVector2D(Mid.X, Y0 - Out);
		default: return FVector2D(Mid.X, Y1 + Out);
		}
	}

	/** Where the counter stands: against the wall opposite the door. */
	FVector2D CounterSpot() const
	{
		const FVector2D Mid = Middle();
		switch (DoorSide)
		{
		case 0:  return FVector2D(X1 - 190.0, Mid.Y);
		case 1:  return FVector2D(X0 + 190.0, Mid.Y);
		case 2:  return FVector2D(Mid.X, Y1 - 190.0);
		default: return FVector2D(Mid.X, Y0 + 190.0);
		}
	}

	bool Overlaps(const FUOStore& Other) const
	{
		return X0 < Other.X1 && Other.X0 < X1 && Y0 < Other.Y1 && Other.Y0 < Y1;
	}
};

/**
 * Every store in the city. Each is a real room: walls, a door, a counter,
 * shelves and someone behind the till who can be spoken to. Dispatch sends
 * the detective to one of these when it is being robbed.
 */
namespace UOStores
{
	inline const TArray<FUOStore>& All()
	{
		static const TArray<FUOStore> Stores =
		{
			// Each stands clear of where people walk on the streets beside it.
			{ TEXT("mini_mart"), TEXT("CORNER MINI-MART"),        14460.0, 15000.0, 15060.0, 15800.0, 2, TEXT("Mini-Mart Clerk") },
			{ TEXT("liquor"),    TEXT("GATEWAY LIQUOR"),          14460.0, 13200.0, 15060.0, 14000.0, 3, TEXT("Liquor Store Owner") },
			{ TEXT("grocery"),   TEXT("NORTH END GROCERY"),       18500.0, 10450.0, 19300.0, 11060.0, 0, TEXT("Grocer") },
			{ TEXT("pawn"),      TEXT("HARBOR PAWN AND JEWELRY"), 16700.0, 10450.0, 17500.0, 11060.0, 1, TEXT("Pawnbroker") },
			{ TEXT("deli"),      TEXT("AVENUE DELI"),             -2600.0,  7200.0, -1800.0,  8000.0, 1, TEXT("Deli Owner") },
			{ TEXT("gas"),       TEXT("HIGHWAY GAS AND GO"),      -2600.0, -8400.0, -1800.0, -7600.0, 1, TEXT("Gas Station Attendant") }
		};
		return Stores;
	}
}
