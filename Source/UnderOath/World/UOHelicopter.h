#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UOHelicopter.generated.h"

class USpotLightComponent;
class UStaticMeshComponent;

/** The rules for air support, kept apart from the aircraft so they can be tested. */
struct UNDEROATH_API FUOAirSupport
{
	/** Air One comes for a live call or a chase, and not again straight after. */
	static bool MayRequest(bool bCallActive, float SecondsSinceLast);

	/** Where on its circle the helicopter should be, given how long it has been orbiting. */
	static FVector2D OrbitPoint(const FVector2D& Centre, float Seconds);

	static float OrbitRadius() { return 1100.0f; }
	static float Height() { return 2600.0f; }
	static float Cooldown() { return 180.0f; }
	static float StaySeconds() { return 100.0f; }
};

/**
 * Air One: the police helicopter.
 *
 * Called in over the radio during a live call or a chase. It flies in,
 * circles whatever it has been sent to watch with a searchlight on it, and
 * flies off again. What it does for the detective (keeping a fleeing car
 * from being lost, and calling out where it is) is decided by dispatch; this
 * is only the aircraft.
 */
UCLASS()
class UNDEROATH_API AUOHelicopter : public AActor
{
	GENERATED_BODY()

public:
	AUOHelicopter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Starts it flying in from a distance toward a point on the ground. */
	void FlyIn(const FVector2D& Watch, const FVector2D& From);

	/** Moves what it is circling. Call every frame for a moving target. */
	void SetWatch(const FVector2D& Watch) { WatchPoint = Watch; }

	/** Sends it home. It flies off and disappears. */
	void FlyOff();

	bool IsUp() const { return bUp; }

	/** True once it is close enough to what it is watching to be of use. */
	bool IsOverhead() const;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> Fuselage;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> Tail;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> Rotor;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<USpotLightComponent> Searchlight;

private:
	void ApplyUp();

	bool bUp = false;
	bool bLeaving = false;
	float OrbitSeconds = 0.0f;
	float LeavingFor = 0.0f;
	FVector2D WatchPoint = FVector2D::ZeroVector;
	FVector2D LeaveDirection = FVector2D(1.0, 0.0);
};
