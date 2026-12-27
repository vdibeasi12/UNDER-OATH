#include "Investigation/UOCaseLibrary.h"
#include "Core/UODataFiles.h"
#include "UnderOath.h"

void UUOCaseLibrary::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Reload();
}

void UUOCaseLibrary::Reload()
{
	Cases.Reset();

	TArray<UODataFiles::FLoadedFile> Files;
	UODataFiles::LoadJsonFiles(TEXT("Cases"), Files);

	for (const UODataFiles::FLoadedFile& File : Files)
	{
		FUOCaseDef Parsed;
		FString Error;
		if (!FUOCaseDef::ParseJson(File.Text, Parsed, Error))
		{
			UE_LOG(LogUnderOath, Warning, TEXT("Case file skipped (%s): %s: %s"), *File.Label, *File.Path, *Error);
			continue;
		}
		Parsed.Source = File.Path;

		const int32 ExistingIndex = Cases.IndexOfByPredicate([&Parsed](const FUOCaseDef& Existing) { return Existing.Id == Parsed.Id; });
		if (ExistingIndex != INDEX_NONE)
		{
			UE_LOG(LogUnderOath, Log, TEXT("Case \"%s\" replaced by %s."), *Parsed.Id.ToString(), *File.Label);
			Cases[ExistingIndex] = MoveTemp(Parsed);
		}
		else
		{
			Cases.Add(MoveTemp(Parsed));
		}
	}

	int32 EvidenceCount = 0;
	for (const FUOCaseDef& CaseDef : Cases)
	{
		EvidenceCount += CaseDef.Evidence.Num();
	}
	UE_LOG(LogUnderOath, Log, TEXT("Case library: %d cases, %d evidence items loaded."), Cases.Num(), EvidenceCount);
}

const FUOCaseDef* UUOCaseLibrary::FindCase(FName CaseId) const
{
	return Cases.FindByPredicate([CaseId](const FUOCaseDef& CaseDef) { return CaseDef.Id == CaseId; });
}

const FUOEvidenceDef* UUOCaseLibrary::FindEvidence(FName EvidenceId) const
{
	for (const FUOCaseDef& CaseDef : Cases)
	{
		for (const FUOEvidenceDef& Item : CaseDef.Evidence)
		{
			if (Item.Id == EvidenceId)
			{
				return &Item;
			}
		}
	}
	return nullptr;
}
