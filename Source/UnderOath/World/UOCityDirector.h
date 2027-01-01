#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UOCityDirector.generated.h"

/** The pacing rule, kept apart from the subsystem so it can be tested. */
struct UNDEROATH_API FUOCityPacing
{
	/**
	 * Whether a new incident may begin. Only one thing happens at a time, and
	 * the city takes a breath between them. Something the detective asked for
	 * (a call requested from dispatch) skips the breath but not the queue.
	 */
	static bool MayStart(bool bAnotherActive, float SecondsSinceLast, bool bRequested);

	/** Seconds of quiet after an incident ends before the next may begin. */
	static float QuietGap() { return 35.0f; }
};

/**
 * Decides how much is happening in the city at once.
 *
 * Dispatch calls and street crime used to run on separate clocks and could
 * pile up. They now ask here first: one incident holds the city's attention
 * at a time, and there is a pause after each. Anything that adds incidents
 * later (store robberies, disturbances, gang fights) should ask here too.
 */
UCLASS()
class UNDEROATH_API UUOCityDirector : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static FName DispatchKind() { return FName(TEXT("dispatch")); }
	static FName StreetKind() { return FName(TEXT("street")); }

	bool MayStart(FName Kind, bool bRequested) const;

	/** Call when an incident becomes the detective's business. */
	void Claim(FName Kind);

	/** Call when it is over. Does nothing if someone else holds the city's attention. */
	void Release(FName Kind);

	bool IsHeldByOther(FName Kind) const { return !Holder.IsNone() && Holder != Kind; }

private:
	FName Holder;
	double FreeSince = -1000.0;
};
