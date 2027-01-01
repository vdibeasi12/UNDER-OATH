#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/UOCityBuilder.h"
#include "UOFleeingCar.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** The rules of a car chase, kept apart from the actor so they can be tested. */
struct UNDEROATH_API FUOPursuitMath
{
	/**
	 * Which road a fleeing driver takes at a junction: the one whose far end
	 * is furthest from whoever is chasing. Returns an index into FarEnds, or
	 * INDEX_NONE when there is no road to take.
	 */
	static int32 ChooseExit(const TArray<FVector2D>& FarEnds, const FVector2D& Threat);

	/**
	 * How fast the driver's nerve goes, per second, on a scale where 1 is
	 * giving up. Positive while the detective is on their tail or has them
	 * boxed in, negative when they are getting away.
	 */
	static float PressureRate(float Distance, bool bBoxedIn, bool bSiren = false);

	/** How fast a car runs on its rims after hitting a spike strip. Slower, but still moving. */
	static float SpeedOnFlats(float Speed);
};

UENUM()
enum class EUOFleeingCarState : uint8
{
	Parked,
	Fleeing,
	Stopped
};

/**
 * A car that runs from the detective along the road network.
 *
 * It keeps to the roads, picks the turning that leads away from the player,
 * and is a little slower than the player's car flat out. Staying close wears
 * the driver's nerve down until they pull over. Blocking the road in front of
 * them does it faster. One of these is kept by dispatch and reused.
 */
UCLASS()
class UNDEROATH_API AUOFleeingCar : public AActor
{
	GENERATED_BODY()

public:
	AUOFleeingCar();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Call once after spawning, with the road network. */
	void Setup(const TArray<FUORoadSegment>& InSegments);

	/** Starts a run from the middle of a road, heading away from the threat. */
	void BeginRun(int32 SegmentIndex, const FVector2D& Threat);

	/** Takes the car off the map. */
	void Park();

	/** A point on the road ahead of the car, on the stretch it is driving now. False if it is not running. */
	bool GetPointAhead(float Distance, FVector2D& OutPoint, FVector2D& OutDirection) const;

	/** The tyres have gone. The car slows right down and the driver's nerve goes with them. */
	void BlowTires();

	bool HasBlownTires() const { return bTiresBlown; }

	EUOFleeingCarState GetRunState() const { return State; }
	float GetPressure() const { return Pressure; }

	/** Centimetres per second. The player's car manages 2800. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Pursuit")
	float RunSpeed = 2150.0f;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Pursuit")
	TObjectPtr<UBoxComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> CabinMesh;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> NoseMesh;

private:
	static FIntPoint JunctionKey(const FVector2D& Point);
	void PlaceOnRoad(bool bSweep, bool& bOutBoxedIn);
	void TakeNextRoad(const FVector2D& Threat);

	TArray<FUORoadSegment> Segments;
	TMap<FIntPoint, TArray<int32>> Junctions;

	EUOFleeingCarState State = EUOFleeingCarState::Parked;
	int32 Segment = INDEX_NONE;
	/** True when driving from the segment's A end to its B end. */
	bool bTowardB = true;
	/** Centimetres travelled along the current segment. */
	float Travelled = 0.0f;
	float Pressure = 0.0f;
	bool bTiresBlown = false;
};
