#pragma once

#include "CoreMinimal.h"
#include "Investigation/UOCaseTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UOCaseLibrary.generated.h"

/**
 * Loads every case file at startup (Content/Data/Cases, then each mod's
 * Cases folder) and serves cases and evidence definitions by id.
 * A later file with the same case id replaces the earlier one.
 */
UCLASS()
class UNDEROATH_API UUOCaseLibrary : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void Reload();

	const FUOCaseDef* FindCase(FName CaseId) const;
	const FUOEvidenceDef* FindEvidence(FName EvidenceId) const;

	/** Cases in load order. */
	const TArray<FUOCaseDef>& GetCases() const { return Cases; }

private:
	TArray<FUOCaseDef> Cases;
};
