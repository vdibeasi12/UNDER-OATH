#include "Core/UODataFiles.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnderOath.h"

namespace
{
	void DataFilesReadDirectory(const FString& Directory, const FString& Label, TArray<UODataFiles::FLoadedFile>& OutFiles)
	{
		TArray<FString> Paths;
		IFileManager::Get().FindFilesRecursive(Paths, *Directory, TEXT("*.json"), true, false);
		Paths.Sort();

		for (const FString& Path : Paths)
		{
			UODataFiles::FLoadedFile Loaded;
			Loaded.Path = Path;
			Loaded.Label = Label;
			if (FFileHelper::LoadFileToString(Loaded.Text, *Path))
			{
				OutFiles.Add(MoveTemp(Loaded));
			}
			else
			{
				UE_LOG(LogUnderOath, Warning, TEXT("Data file could not be read: %s"), *Path);
			}
		}
	}
}

FString UODataFiles::GetBaseDataDir()
{
	return FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"));
}

FString UODataFiles::GetModsDir()
{
	return FPaths::Combine(FPaths::ProjectDir(), TEXT("Mods"));
}

void UODataFiles::LoadJsonFiles(const TCHAR* Subfolder, TArray<FLoadedFile>& OutFiles)
{
	DataFilesReadDirectory(FPaths::Combine(GetBaseDataDir(), Subfolder), TEXT("base game"), OutFiles);

	TArray<FString> ModNames;
	IFileManager::Get().FindFiles(ModNames, *FPaths::Combine(GetModsDir(), TEXT("*")), false, true);
	ModNames.Sort();
	for (const FString& ModName : ModNames)
	{
		DataFilesReadDirectory(FPaths::Combine(GetModsDir(), ModName, Subfolder), FString::Printf(TEXT("mod \"%s\""), *ModName), OutFiles);
	}
}
