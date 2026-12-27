#pragma once

#include "CoreMinimal.h"
#include "Interaction/UOInteractableActor.h"
#include "UOEvidenceActor.generated.h"

/**
 * A piece of evidence lying in the world. Using it adds the evidence id to
 * the persistent state and removes the object from the scene. The name and
 * description come from the case library, so they can be changed by data.
 */
UCLASS()
class UNDEROATH_API AUOEvidenceActor : public AUOInteractableActor
{
	GENERATED_BODY()

public:
	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	/** Shows or hides the object to match the persistent state. Call after a new game or a load. */
	void RefreshFromState();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Under Oath|Evidence")
	FName EvidenceId;

protected:
	virtual bool ShouldBePresent(const FUOPersistentState& State) const override;

private:
	bool IsCollected() const;
};
