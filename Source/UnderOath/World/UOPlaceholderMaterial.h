#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;

/**
 * Tints greybox shapes. The project has no material assets yet, so this
 * looks through a short list of engine materials for one with a colour
 * parameter and uses that. The choice is logged once at startup.
 */
namespace UOPlaceholderMaterial
{
	UNDEROATH_API void Tint(UStaticMeshComponent* Component, const FLinearColor& Color);
}
