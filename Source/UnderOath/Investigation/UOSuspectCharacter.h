#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interaction/UOInteractable.h"
#include "UOSuspectCharacter.generated.h"

class UStaticMeshComponent;

UENUM()
enum class EUOSuspectState : uint8
{
	/** Not in the scene yet. */
	Dormant,
	/** Standing at the start point, has not noticed the player. */
	Waiting,
	/** Running along the flee route. */
	Fleeing,
	/** Chasing the player (hunters only). */
	Hunting,
	/** Run down by the player. Talking to them starts the confrontation. */
	Caught,
	/** Dealt with or escaped. Removed from the scene. */
	Gone
};

/**
 * A suspect who runs when the detective gets close.
 *
 * Everything that matters is written to the persistent state as discovery
 * flags, so missions and dialogue react to the chase without knowing about
 * this class: one flag when the suspect is caught, one if they escape, and
 * one (set by the confrontation dialogue or by the escape) when the encounter
 * is over.
 *
 * Movement is a straight run between waypoints. There is no pathfinding yet,
 * so routes must be laid out clear of obstacles.
 */
UCLASS()
class UNDEROATH_API AUOSuspectCharacter : public ACharacter, public IUOInteractable
{
	GENERATED_BODY()

public:
	AUOSuspectCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	/** Puts the suspect back at the start and re-reads the persistent state. Call after a new game or a load. */
	void ResetFromState();

	EUOSuspectState GetSuspectState() const { return SuspectState; }

	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	FText DisplayName;

	/** The suspect appears once this discovery flag is set. None = present from the start. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	FName ActivateDiscovery;

	/** Set when the player catches the suspect. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	FName CaughtDiscovery;

	/** Set if the suspect reaches the end of the flee route. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	FName EscapedDiscovery;

	/** Set by the confrontation dialogue, or on escape. The suspect leaves the scene once it is set. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	FName ResolvedDiscovery;

	/** Dialogue started when the suspect is caught. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	FName CaughtDialogueId;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	float NoticeDistance = 900.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	float CatchDistance = 170.0f;

	/** The player sprints at 680 by default, so keep this below that. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	float FleeSpeed = 520.0f;

	/**
	 * When true this character chases the player instead of running away.
	 * Reaching the player sets CaughtDiscovery and ResolvedDiscovery and removes
	 * the hunter. Setting ResolvedDiscovery from elsewhere (the player reached
	 * safety) also removes it. Hunters run straight at the player; walls stop them.
	 */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	bool bHuntsPlayer = false;

	/** Shown when the chase starts. Empty = a default line. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	FText AlertTitle;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	FText AlertBody;

	/** Hunters only: shown when the hunter reaches the player. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	FText HunterCaughtTitle;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	FText HunterCaughtBody;

	/** World-space points the suspect runs through in order. Reaching the last one is an escape. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Suspect")
	TArray<FVector> FleeWaypoints;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	/** The placeholder person: legs, torso, arms, head. Drawn in place of the old cylinder. */
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<class UUOHumanFigureComponent> Figure;

private:
	void EnterState(EUOSuspectState NewState);
	void SetPresentInWorld(bool bPresent);
	bool HasFlag(FName Flag) const;
	void SetFlag(FName Flag) const;
	void TickFleeing(const FVector& PlayerLocation);

	EUOSuspectState SuspectState = EUOSuspectState::Dormant;
	FVector StartLocation = FVector::ZeroVector;
	FRotator StartRotation = FRotator::ZeroRotator;
	int32 WaypointIndex = 0;
	bool bStartCaptured = false;
};
