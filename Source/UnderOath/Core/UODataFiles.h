#pragma once

#include "CoreMinimal.h"

/**
 * Finds and reads the plain data files that define story content.
 *
 * Order: <Project>/Content/Data/<Subfolder>/ first (the base game), then
 * <Project>/Mods/<ModName>/<Subfolder>/ for each mod in alphabetical order.
 * Callers apply files in the order returned, so later files win.
 */
namespace UODataFiles
{
	struct FLoadedFile
	{
		/** Full path, for error messages. */
		FString Path;
		/** "base game" or "mod \"Name\"". */
		FString Label;
		FString Text;
	};

	UNDEROATH_API FString GetBaseDataDir();
	UNDEROATH_API FString GetModsDir();

	/** Reads every .json file under the given subfolder name, for example "Cases". */
	UNDEROATH_API void LoadJsonFiles(const TCHAR* Subfolder, TArray<FLoadedFile>& OutFiles);
}
