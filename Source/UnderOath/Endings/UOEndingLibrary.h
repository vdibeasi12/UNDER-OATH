#pragma once

#include "CoreMinimal.h"
#include "Endings/UOEndingTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UOEndingLibrary.generated.h"

/**
 * Loads every ending file at startup (Content/Data/Endings, then each mod's
 * Endings folder). A later file with the same id replaces the earlier one.
 */
UCLASS()
class UNDEROATH_API UUOEndingLibrary : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void Reload();

	/** Sorted by each file's "order". */
	const TArray<FUOEndingDef>& GetEndings() const { return Endings; }

	const FUOEndingDef* FindEnding(FName EndingId) const;

	/** The ending this campaign state earns. Null only if no ending files loaded. */
	const FUOEndingDef* ChooseEnding(const FUOPersistentState& State) const;

private:
	TArray<FUOEndingDef> Endings;
};
