#include "Missions/UOMissionLibrary.h"
#include "Core/UODataFiles.h"
#include "UnderOath.h"

void UUOMissionLibrary::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Reload();
}

void UUOMissionLibrary::Reload()
{
	Missions.Reset();

	TArray<UODataFiles::FLoadedFile> Files;
	UODataFiles::LoadJsonFiles(TEXT("Missions"), Files);

	for (const UODataFiles::FLoadedFile& File : Files)
	{
		FUOMissionDef Parsed;
		FString Error;
		if (!FUOMissionDef::ParseJson(File.Text, Parsed, Error))
		{
			UE_LOG(LogUnderOath, Warning, TEXT("Mission file skipped (%s): %s: %s"), *File.Label, *File.Path, *Error);
			continue;
		}
		Parsed.Source = File.Path;

		const int32 ExistingIndex = Missions.IndexOfByPredicate([&Parsed](const FUOMissionDef& Existing) { return Existing.Id == Parsed.Id; });
		if (ExistingIndex != INDEX_NONE)
		{
			UE_LOG(LogUnderOath, Log, TEXT("Mission \"%s\" replaced by %s."), *Parsed.Id.ToString(), *File.Label);
			Missions[ExistingIndex] = MoveTemp(Parsed);
		}
		else
		{
			Missions.Add(MoveTemp(Parsed));
		}
	}

	Missions.StableSort([](const FUOMissionDef& A, const FUOMissionDef& B)
	{
		return A.Chapter != B.Chapter ? A.Chapter < B.Chapter : A.Order < B.Order;
	});

	UE_LOG(LogUnderOath, Log, TEXT("Mission library: %d missions loaded."), Missions.Num());
}

const FUOMissionDef* UUOMissionLibrary::FindActiveMission(const FUOPersistentState& State) const
{
	for (const FUOMissionDef& Mission : Missions)
	{
		if (Mission.IsAvailable(State))
		{
			return &Mission;
		}
	}
	return nullptr;
}
