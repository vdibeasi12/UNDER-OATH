#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UOInteractionComponent.generated.h"

/**
 * Lives on the player pawn. Ten times a second it picks the best nearby
 * actor that implements UOInteractable, weighted by distance and by how
 * closely the camera is facing it.
 */
UCLASS(ClassGroup = (UnderOath), meta = (BlueprintSpawnableComponent))
class UNDEROATH_API UUOInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UUOInteractionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Runs Interact on the focused actor. Returns true if something was used. */
	UFUNCTION(BlueprintCallable, Category = "Under Oath|Interaction")
	bool TryInteract();

	UFUNCTION(BlueprintPure, Category = "Under Oath|Interaction")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

	/** Prompt for the focused actor, or empty text when nothing is in reach. */
	UFUNCTION(BlueprintPure, Category = "Under Oath|Interaction")
	FText GetFocusedPrompt() const;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Interaction")
	float InteractionRadius = 260.0f;

private:
	AActor* FindBestInteractable() const;

	TWeakObjectPtr<AActor> FocusedActor;
};
