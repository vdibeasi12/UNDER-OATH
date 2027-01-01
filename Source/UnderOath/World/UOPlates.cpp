#include "World/UOPlates.h"

namespace
{
	// None of these is the name of anyone in the story.
	const TCHAR* const PlateFirstNames[] =
	{
		TEXT("Carla"), TEXT("Luis"), TEXT("Priya"), TEXT("Owen"), TEXT("Teresa"), TEXT("Jamal"), TEXT("Ingrid"), TEXT("Colm"),
		TEXT("Noor"), TEXT("Felix"), TEXT("Yvonne"), TEXT("Hector"), TEXT("Lena"), TEXT("Gordon"), TEXT("Abena"), TEXT("Stefan")
	};
	const TCHAR* const PlateLastNames[] =
	{
		TEXT("Holm"), TEXT("Okafor"), TEXT("Renner"), TEXT("Delgado"), TEXT("Nakamura"), TEXT("Pruitt"), TEXT("Sandoval"), TEXT("Ferris"),
		TEXT("Lindqvist"), TEXT("Adeyemi"), TEXT("Castellan"), TEXT("Hargrove"), TEXT("Tran"), TEXT("Mbeki"), TEXT("Orlowski"), TEXT("Quigley")
	};
	const TCHAR* const PlateColors[] = { TEXT("grey"), TEXT("silver"), TEXT("white"), TEXT("black"), TEXT("dark blue"), TEXT("maroon"), TEXT("green") };
	const TCHAR* const PlateModels[] = { TEXT("sedan"), TEXT("hatchback"), TEXT("station wagon"), TEXT("pickup"), TEXT("coupe"), TEXT("van") };
	const TCHAR* const PlateTowns[] = { TEXT("Downtown"), TEXT("the East Borough"), TEXT("the south suburbs"), TEXT("Ironport"), TEXT("Millbrook"), TEXT("Chinatown") };
}

FUOPlateRecord FUOPlates::Lookup(int32 Identity)
{
	FRandomStream Stream(Identity);
	FUOPlateRecord Record;

	const TCHAR Letters[] = TEXT("ABCDEFGHJKLMNPRSTUVWXYZ");
	const int32 LetterCount = static_cast<int32>(UE_ARRAY_COUNT(Letters)) - 1;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Record.Plate.AppendChar(Letters[Stream.RandRange(0, LetterCount - 1)]);
	}
	Record.Plate += FString::Printf(TEXT("-%04d"), Stream.RandRange(0, 9999));

	Record.Vehicle = FString::Printf(TEXT("%d %s %s"),
		Stream.RandRange(2009, 2026),
		PlateColors[Stream.RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(PlateColors)) - 1)],
		PlateModels[Stream.RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(PlateModels)) - 1)]);
	Record.Owner = FString::Printf(TEXT("%s %s"),
		PlateFirstNames[Stream.RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(PlateFirstNames)) - 1)],
		PlateLastNames[Stream.RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(PlateLastNames)) - 1)]);
	Record.Town = PlateTowns[Stream.RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(PlateTowns)) - 1)];

	// About one car in fourteen is stolen and one in ten has lapsed paperwork.
	const int32 Roll = Stream.RandRange(0, 99);
	Record.Status = Roll < 7 ? EUOPlateStatus::Stolen : (Roll < 17 ? EUOPlateStatus::Expired : EUOPlateStatus::Clean);
	return Record;
}

FString FUOPlates::Describe(const FUOPlateRecord& Record)
{
	const TCHAR* Finding = TEXT("No wants, no warrants.");
	if (Record.Status == EUOPlateStatus::Stolen)
	{
		Finding = TEXT("REPORTED STOLEN.");
	}
	else if (Record.Status == EUOPlateStatus::Expired)
	{
		Finding = TEXT("Registration expired.");
	}
	return FString::Printf(TEXT("%s. %s, registered to %s of %s. %s"), *Record.Plate, *Record.Vehicle, *Record.Owner, *Record.Town, Finding);
}
