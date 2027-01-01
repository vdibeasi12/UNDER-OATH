#pragma once

#include "CoreMinimal.h"
#include "Organizations/UOOrganizationTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UOOrganizationLibrary.generated.h"

/**
 * Loads every organization file at startup (Content/Data/Organizations, then
 * each mod's Organizations folder). A later file with the same id replaces
 * the earlier one.
 */
UCLASS()
class UNDEROATH_API UUOOrganizationLibrary : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void Reload();

	/** Sorted by each file's "order". */
	const TArray<FUOOrganizationDef>& GetOrganizations() const { return Organizations; }

	const FUOOrganizationDef* FindOrganization(FName OrgId) const;

	/** The street gang that works a part of the map, if one does. */
	const FUOOrganizationDef* FindGangIn(FName District) const;

private:
	TArray<FUOOrganizationDef> Organizations;
};
