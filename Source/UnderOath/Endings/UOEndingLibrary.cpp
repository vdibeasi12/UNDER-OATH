#include "Endings/UOEndingLibrary.h"
#include "Core/UODataFiles.h"
#include "UnderOath.h"

void UUOEndingLibrary::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Reload();
}

void UUOEndingLibrary::Reload()
{
	Endings.Reset();

	TArray<UODataFiles::FLoadedFile> Files;
	UODataFiles::LoadJsonFiles(TEXT("Endings"), Files);

	for (const UODataFiles::FLoadedFile& File : Files)
	{
		FUOEndingDef Parsed;
		FString Error;
		if (!FUOEndingDef::ParseJson(File.Text, Parsed, Error))
		{
			UE_LOG(LogUnderOath, Warning, TEXT("Ending file skipped (%s): %s: %s"), *File.Label, *File.Path, *Error);
			continue;
		}
		Parsed.Source = File.Path;

		const int32 ExistingIndex = Endings.IndexOfByPredicate([&Parsed](const FUOEndingDef& Existing) { return Existing.Id == Parsed.Id; });
		if (ExistingIndex != INDEX_NONE)
		{
			Endings[ExistingIndex] = MoveTemp(Parsed);
		}
		else
		{
			Endings.Add(MoveTemp(Parsed));
		}
	}

	Endings.StableSort([](const FUOEndingDef& A, const FUOEndingDef& B) { return A.Order < B.Order; });

	UE_LOG(LogUnderOath, Log, TEXT("Ending library: %d endings loaded."), Endings.Num());
}

const FUOEndingDef* UUOEndingLibrary::FindEnding(FName EndingId) const
{
	return Endings.FindByPredicate([EndingId](const FUOEndingDef& Ending) { return Ending.Id == EndingId; });
}

const FUOEndingDef* UUOEndingLibrary::ChooseEnding(const FUOPersistentState& State) const
{
	return FUOEndingDef::Choose(Endings, State);
}
