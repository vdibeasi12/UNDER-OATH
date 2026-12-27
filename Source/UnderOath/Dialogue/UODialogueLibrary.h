#pragma once

#include "CoreMinimal.h"
#include "Dialogue/UODialogueTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UODialogueLibrary.generated.h"

/**
 * Loads every dialogue file at startup and serves them by id.
 *
 * Load order:
 *   1. <Project>/Content/Data/Dialogue/      the base game
 *   2. <Project>/Mods/<ModName>/Dialogue/    each mod, in alphabetical order
 *
 * A later file with the same dialogue id replaces the earlier one, so a mod
 * can either add conversations or override base ones.
 */
UCLASS()
class UNDEROATH_API UUODialogueLibrary : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void Reload();

	const FUODialogue* FindDialogue(FName DialogueId) const;

	int32 GetDialogueCount() const { return Dialogues.Num(); }

	static FString GetBaseDialogueDir();
	static FString GetModsDir();

private:
	void LoadDirectory(const FString& Directory, const FString& Label);

	TMap<FName, FUODialogue> Dialogues;
};
