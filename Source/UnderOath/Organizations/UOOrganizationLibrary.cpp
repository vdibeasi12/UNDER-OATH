#include "Organizations/UOOrganizationLibrary.h"
#include "Core/UODataFiles.h"
#include "UnderOath.h"

void UUOOrganizationLibrary::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Reload();
}

const FUOOrganizationDef* UUOOrganizationLibrary::FindOrganization(FName OrgId) const
{
	return Organizations.FindByPredicate([OrgId](const FUOOrganizationDef& Org) { return Org.Id == OrgId; });
}

const FUOOrganizationDef* UUOOrganizationLibrary::FindGangIn(FName District) const
{
	return Organizations.FindByPredicate([District](const FUOOrganizationDef& Org) { return Org.IsGang() && Org.Districts.Contains(District); });
}

void UUOOrganizationLibrary::Reload()
{
	Organizations.Reset();

	TArray<UODataFiles::FLoadedFile> Files;
	UODataFiles::LoadJsonFiles(TEXT("Organizations"), Files);

	for (const UODataFiles::FLoadedFile& File : Files)
	{
		FUOOrganizationDef Parsed;
		FString Error;
		if (!FUOOrganizationDef::ParseJson(File.Text, Parsed, Error))
		{
			UE_LOG(LogUnderOath, Warning, TEXT("Organization file skipped (%s): %s: %s"), *File.Label, *File.Path, *Error);
			continue;
		}
		Parsed.Source = File.Path;

		const int32 ExistingIndex = Organizations.IndexOfByPredicate([&Parsed](const FUOOrganizationDef& Existing) { return Existing.Id == Parsed.Id; });
		if (ExistingIndex != INDEX_NONE)
		{
			Organizations[ExistingIndex] = MoveTemp(Parsed);
		}
		else
		{
			Organizations.Add(MoveTemp(Parsed));
		}
	}

	Organizations.StableSort([](const FUOOrganizationDef& A, const FUOOrganizationDef& B) { return A.Order < B.Order; });

	UE_LOG(LogUnderOath, Log, TEXT("Organization library: %d organizations loaded."), Organizations.Num());
}
