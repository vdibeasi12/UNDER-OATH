#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/UOStateRules.h"
#include "Interaction/UOInteractable.h"
#include "UOInteractableActor.generated.h"

class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EUOPlaceholderShape : uint8
{
	Box,
	Person
};

/**
 * Greybox interactable. Shows a title and a body line on the HUD when used
 * and records a discovery id in the persistent state. Stands in for NPCs,
 * terminals and props until real assets and the dialogue system exist.
 */
UCLASS()
class UNDEROATH_API AUOInteractableActor : public AActor, public IUOInteractable
{
	GENERATED_BODY()

public:
	AUOInteractableActor();

	/**
	 * Set the placeholder look. The actor location is the centre of the base.
	 * Size is in centimetres and is ignored for the Person shape.
	 */
	void ConfigurePlaceholder(EUOPlaceholderShape Shape, const FVector& Size, const FLinearColor& Color);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	/**
	 * The actor is only in the scene while all of these pass, so characters
	 * and props can come and go with the story. Empty = always present.
	 */
	void SetPresentWhen(const TArray<FUOStateCondition>& Conditions);

	/** Shows or hides the actor to match the persistent state right now. */
	void UpdatePresence();

	bool IsPresent() const { return bPresent; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Under Oath|Interaction")
	FText Prompt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Under Oath|Interaction")
	FText MessageTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Under Oath|Interaction", meta = (MultiLine = "true"))
	FText MessageBody;

	/** Dialogue to run when used. See Content/Data/Dialogue. None = show the message instead. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Under Oath|Interaction")
	FName DialogueId;

	/** When true, using this opens the case file screen (police terminals). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Under Oath|Interaction")
	bool bOpensCaseFile = false;

	/** Recorded in the persistent state the first time this is used. None = not tracked. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Under Oath|Interaction")
	FName DiscoveryId;

protected:
	/** Subclasses add their own reasons to be absent (for example, already collected). */
	virtual bool ShouldBePresent(const FUOPersistentState& State) const;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	/** The placeholder person: legs, torso, arms, head. Drawn in place of the old cylinder. */
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<class UUOHumanFigureComponent> Figure;

private:
	TArray<FUOStateCondition> PresentWhen;
	float PresenceCountdown = 0.0f;
	bool bPresent = true;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;
};

/** Sliding door. Interact toggles it between closed and open. */
UCLASS()
class UNDEROATH_API AUODoor : public AUOInteractableActor
{
	GENERATED_BODY()

public:
	AUODoor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	/** World-space offset from the closed position to the open position. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Door")
	FVector SlideOffset = FVector(190.0, 0.0, 0.0);

	UPROPERTY(EditAnywhere, Category = "Under Oath|Door")
	float SlideSpeed = 420.0f;

private:
	FVector ClosedLocation = FVector::ZeroVector;
	bool bOpen = false;
	bool bMoving = false;
};
