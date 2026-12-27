#pragma once

#include "CoreMinimal.h"
#include "Missions/UOMissionTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UOMissionLibrary.generated.h"

/**
 * Loads every mission file at startup (Content/Data/Missions, then each mod's
 * Missions folder), ordered by chapter then order. A later file with the same
 * mission id replaces the earlier one.
 */
UCLASS()
class UNDEROATH_API UUOMissionLibrary : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void Reload();

	const TArray<FUOMissionDef>& GetMissions() const { return Missions; }

	/** The first mission, in story order, that is available and not yet complete. */
	const FUOMissionDef* FindActiveMission(const FUOPersistentState& State) const;

private:
	TArray<FUOMissionDef> Missions;
};
