#pragma once

#include "CoreMinimal.h"
#include "Core/UOStateRules.h"
#include "GameFramework/Actor.h"
#include "UOCoverZone.generated.h"

/** How fast suspicion moves, kept in one place so it can be tested. */
struct UNDEROATH_API FUOCoverMath
{
	/** Points per second. Positive when the detective is giving themselves away, negative when they are blending in. */
	static float SuspicionRate(bool bWeaponDrawn, bool bAiming, bool bSprinting, bool bInPoliceCar, bool bRadioOn = false, bool bWire = false);

	/** Seconds a wire has to run inside a cover zone before there is a recording worth having. */
	static float WireSecondsNeeded() { return 30.0f; }
};

/**
 * A place where the detective is working under a cover identity.
 *
 * While the zone is active (its conditions pass) and the detective is inside
 * it, a suspicion meter runs. Behaving like a police officer raises it:
 * a drawn weapon, aiming, sprinting, arriving in a police car. Walking
 * calmly lowers it. If it fills, the cover is blown: a discovery flag is set
 * for the story to react to, and undercover trust falls.
 *
 * Gear matters. A police radio left on gives the detective away on foot.
 * A wire stops suspicion from draining and creeps it upward, but half a
 * minute of it inside the zone is a recording the department wants. Being
 * found out while wearing one costs more.
 *
 * This is the first pass of the undercover system. Nobody watches in
 * particular directions yet, and there is no way to talk suspicion down.
 */
UCLASS()
class UNDEROATH_API AUOCoverZone : public AActor
{
	GENERATED_BODY()

public:
	AUOCoverZone();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Cover")
	FText ZoneName;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Cover")
	float Radius = 2000.0f;

	/** Set when the meter fills. The zone stops running once it is set. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Cover")
	FName BlownDiscovery;

	/** Shown when the cover is blown: what it means here. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Cover")
	FText BlownText;

	/** Set once a wire has run here long enough. Empty means nothing here is worth recording. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Cover")
	FName WireDiscovery;

	/** The cover identity is only in use while all of these pass. */
	TArray<FUOStateCondition> ActiveWhen;

private:
	float Suspicion = 0.0f;
	float WireSeconds = 0.0f;
	bool bRadioWarned = false;
};
