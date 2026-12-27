#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "UOInteractable.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class UUOInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Anything the player can press Interact on. Implement in C++ or Blueprint.
 * Call through IUOInteractable::Execute_* so Blueprint implementations work.
 */
class UNDEROATH_API IUOInteractable
{
	GENERATED_BODY()

public:
	/** Short verb phrase shown on the HUD, for example "Talk to Captain Reed". */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Under Oath|Interaction")
	FText GetInteractionPrompt() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Under Oath|Interaction")
	bool CanInteract(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Under Oath|Interaction")
	void Interact(AActor* Interactor);
};
