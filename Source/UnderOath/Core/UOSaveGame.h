#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Core/UOGameTypes.h"
#include "UOSaveGame.generated.h"

/** On-disk save. One object per slot. */
UCLASS()
class UNDEROATH_API UUOSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentSaveVersion = 4;

	UPROPERTY()
	int32 SaveVersion = CurrentSaveVersion;

	UPROPERTY()
	FUOPersistentState State;

	UPROPERTY()
	FTransform PlayerTransform;

	UPROPERTY()
	FRotator ControlRotation = FRotator::ZeroRotator;

	UPROPERTY()
	FDateTime SavedAtUtc;

	/** One line shown on the load screen, for example "The Warehouse (1 mission complete)". */
	UPROPERTY()
	FString Summary;
};

/** Player options, kept in their own slot. */
UCLASS()
class UNDEROATH_API UUOSettingsSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FUOUserSettings Settings;

	/** The detective chosen on the character page, used for the next new game. */
	UPROPERTY()
	FUOCharacterProfile Profile;
};
