#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/UOCityBuilder.h"
#include "UODispatch.generated.h"

class AStaticMeshActor;
class AUOEnemyCharacter;
class AUOFleeingCar;
class AUOHelicopter;
class AUOPlayerController;

/**
 * Calls over the radio while the detective is out in the city.
 *
 * Every few minutes a crime in progress is reported on a road near the
 * player: a mugging, an armed robbery, shots fired. A red pillar marks it.
 * Getting there and dealing with everyone involved clears the call; ignoring
 * it lets another unit take it. Calls are not part of the story and are not
 * saved; the number answered is.
 *
 * About one call in four is a stolen car on the run instead: catch up with
 * it and stay on its tail until the driver gives up.
 *
 * Calls hold off while the detective is working under a cover identity.
 * The same three enemy characters, and the same red car, are reused.
 */
UCLASS()
class UNDEROATH_API AUODispatch : public AActor
{
	GENERATED_BODY()

public:
	AUODispatch();

	virtual void Tick(float DeltaSeconds) override;

	/** Call once after spawning, with the road network. */
	void Setup(const TArray<FUORoadSegment>& InSegments);

	/** Compass word for a direction on the map, where X is north and Y is east. */
	static FString DirectionWord(const FVector2D& From, const FVector2D& To);

	/** Starts a chase after a car the detective has just run through the police computer. False if something else is already going on. */
	bool StartPursuitFrom(int32 SegmentIndex, const FVector2D& Threat);

	/** The current call in a line, as the police computer shows it. */
	FString DescribeCall(const FVector2D& From) const;

	/** Seconds of play before the first call. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Dispatch")
	float FirstCallDelay = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Dispatch")
	float MinGap = 150.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Dispatch")
	float MaxGap = 260.0f;

	/** How long a call stays open before another unit takes it. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Dispatch")
	float CallDuration = 150.0f;

private:
	bool TryStartCall(const FVector2D& PlayerLocation);
	bool TryStartPursuit(const FVector2D& PlayerLocation);
	bool TryStartStoreRobbery(const FVector2D& PlayerLocation);

	/** Spike strips and the helicopter: answers requests made in a conversation, and keeps both up to date. */
	void UpdateSupport(float DeltaSeconds, const FVector2D& PlayerLocation);
	void HideStrip();
	void TickPursuit(float DeltaSeconds, const FVector2D& PlayerLocation);
	void EndCall(bool bCleared, bool bAnnounce);

	UPROPERTY(Transient)
	TArray<TObjectPtr<AUOEnemyCharacter>> Pool;

	UPROPERTY(Transient)
	TObjectPtr<AStaticMeshActor> Beacon;

	UPROPERTY(Transient)
	TObjectPtr<AUOFleeingCar> Runner;

	UPROPERTY(Transient)
	TObjectPtr<AUOHelicopter> Helicopter;

	/** The spike strip, once a unit has laid it. */
	UPROPERTY(Transient)
	TObjectPtr<AStaticMeshActor> Strip;

	TArray<FUORoadSegment> Segments;
	FRandomStream Random;
	FVector2D CallLocation = FVector2D::ZeroVector;
	FString CallName;
	/** The store being robbed, when the call is a store robbery. */
	FName StoreId;
	int32 Deployed = 0;
	float NextCallIn = 100.0f;
	float TimeLeft = 0.0f;
	bool bActive = false;
	bool bPursuit = false;
	/** The next call was asked for on the phone, so it does not wait for the city to go quiet. */
	bool bRequestedCall = false;

	/** Spike strip: where it is going, and how long until the unit has it across the road. Negative = none. */
	FVector2D StripLocation = FVector2D::ZeroVector;
	float StripReadyIn = -1.0f;
	bool bStripDown = false;
	bool bStripUsed = false;

	float SinceAirRequest = 1000.0f;
	float AirTimeLeft = 0.0f;
	float AirReportIn = 0.0f;
	bool bPursuitNudged = false;
	float LostFor = 0.0f;
};
