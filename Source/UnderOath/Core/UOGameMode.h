#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "UOGameMode.generated.h"

UCLASS()
class UNDEROATH_API AUOGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AUOGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	FTransform GetPlayerStartTransform() const;
	int32 GetPointOfInterestCount() const { return PointOfInterestCount; }

protected:
	/**
	 * When true the Phase 1 greybox precinct is spawned from code at startup.
	 * Turn this off in a Blueprint subclass once a hand-built level replaces it.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Under Oath")
	bool bBuildGreyboxWorld = true;

private:
	UPROPERTY(Transient)
	TObjectPtr<AActor> SpawnedPlayerStart;

	int32 PointOfInterestCount = 0;
};
