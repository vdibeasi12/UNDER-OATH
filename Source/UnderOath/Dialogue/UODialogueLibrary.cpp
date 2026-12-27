#include "Dialogue/UODialogueLibrary.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnderOath.h"

void UUODialogueLibrary::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Reload();
}

FString UUODialogueLibrary::GetBaseDialogueDir()
{
	return FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("Dialogue"));
}

FString UUODialogueLibrary::GetModsDir()
{
	return FPaths::Combine(FPaths::ProjectDir(), TEXT("Mods"));
}

void UUODialogueLibrary::Reload()
{
	Dialogues.Reset();

	LoadDirectory(GetBaseDialogueDir(), TEXT("base game"));

	TArray<FString> ModNames;
	IFileManager::Get().FindFiles(ModNames, *FPaths::Combine(GetModsDir(), TEXT("*")), false, true);
	ModNames.Sort();
	for (const FString& ModName : ModNames)
	{
		LoadDirectory(FPaths::Combine(GetModsDir(), ModName, TEXT("Dialogue")), FString::Printf(TEXT("mod \"%s\""), *ModName));
	}

	UE_LOG(LogUnderOath, Log, TEXT("Dialogue library: %d dialogues loaded (%d mod folders checked)."), Dialogues.Num(), ModNames.Num());
}

void UUODialogueLibrary::LoadDirectory(const FString& Directory, const FString& Label)
{
	TArray<FString> Files;
	IFileManager::Get().FindFilesRecursive(Files, *Directory, TEXT("*.json"), true, false);
	Files.Sort();

	for (const FString& File : Files)
	{
		FString JsonText;
		if (!FFileHelper::LoadFileToString(JsonText, *File))
		{
			UE_LOG(LogUnderOath, Warning, TEXT("Dialogue file could not be read: %s"), *File);
			continue;
		}

		FUODialogue Dialogue;
		FString Error;
		if (!FUODialogue::ParseJson(JsonText, Dialogue, Error))
		{
			UE_LOG(LogUnderOath, Warning, TEXT("Dialogue file skipped (%s): %s: %s"), *Label, *File, *Error);
			continue;
		}

		Dialogue.Source = File;
		if (Dialogues.Contains(Dialogue.Id))
		{
			UE_LOG(LogUnderOath, Log, TEXT("Dialogue \"%s\" replaced by %s."), *Dialogue.Id.ToString(), *Label);
		}
		const FName DialogueId = Dialogue.Id;
		Dialogues.Add(DialogueId, MoveTemp(Dialogue));
	}
}

const FUODialogue* UUODialogueLibrary::FindDialogue(FName DialogueId) const
{
	return DialogueId.IsNone() ? nullptr : Dialogues.Find(DialogueId);
}
