#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/UOCityBuilder.h"
#include "UOStreetCrime.generated.h"

class AStaticMeshActor;
class AUOEnemyCharacter;

/** One kind of crime the detective can walk in on. */
struct UNDEROATH_API FUOStreetCrimeType
{
	const TCHAR* Title = TEXT("");
	/** What the detective sees on arriving. */
	const TCHAR* Seen = TEXT("");
	/** What the offenders are called on screen. */
	const TCHAR* Offender = TEXT("");
	/** Shown when it is dealt with. */
	const TCHAR* Stopped = TEXT("");
	int32 Offenders = 1;
	/** False for people who give up when a detective walks up, such as a burglar or a dealer. */
	bool bViolent = true;
	/** A second, harmless figure: the person being robbed, or the buyer. */
	bool bVictim = false;
	/** The crime is against the detective, and starts right beside them. */
	bool bAgainstPlayer = false;
	/** Public reputation for stopping it. */
	int32 Reward = 2;
	/** Parts of the map it happens in, separated by spaces. Empty = anywhere. */
	const TCHAR* Districts = TEXT("");
	/** Committed by whichever gang works the district. It only happens where one does. */
	bool bGang = false;
};

/**
 * Crime that happens on the street whether or not anybody called it in.
 *
 * Every minute or two something starts on a road near the detective: a
 * mugging, a break-in, a drug deal, a gang leaning on a shopkeeper, or
 * somebody trying to rob the detective. Nothing comes over the radio. The
 * detective finds out by coming close enough to see it, and an orange marker
 * shows where. Dealing with everyone involved stops it. Walking away after
 * seeing it costs a little public reputation.
 *
 * Three enemy characters and one bystander figure are reused for all of it.
 */
UCLASS()
class UNDEROATH_API AUOStreetCrime : public AActor
{
	GENERATED_BODY()

public:
	AUOStreetCrime();

	virtual void Tick(float DeltaSeconds) override;

	/** Call once after spawning, with the road network. */
	void Setup(const TArray<FUORoadSegment>& InSegments);

	static int32 NumTypes();
	static const FUOStreetCrimeType& GetType(int32 Index);

	/** Seconds of play before the first one. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Street Crime")
	float FirstDelay = 50.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Street Crime")
	float MinGap = 60.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Street Crime")
	float MaxGap = 130.0f;

	/** How long it goes on before the people involved leave. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Street Crime")
	float Duration = 80.0f;

	/** How close the detective has to come to notice it. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Street Crime")
	float NoticeRange = 2600.0f;

private:
	bool TryStart(const FVector2D& PlayerLocation, bool bPlayerOnFoot);
	void End(bool bStopped, bool bAnnounce);

	UPROPERTY(Transient)
	TArray<TObjectPtr<AUOEnemyCharacter>> Pool;

	UPROPERTY(Transient)
	TObjectPtr<AStaticMeshActor> Bystander;

	UPROPERTY(Transient)
	TObjectPtr<AStaticMeshActor> Marker;

	TArray<FUORoadSegment> Segments;
	FRandomStream Random;
	FVector2D Spot = FVector2D::ZeroVector;
	int32 TypeIndex = 0;
	int32 Deployed = 0;
	float NextIn = 50.0f;
	float TimeLeft = 0.0f;
	bool bActive = false;
	bool bNoticed = false;
	/** The gang behind the current crime, if any, and what to call it. */
	FName GangId;
	FString GangName;
	/** When a rival has moved in: the gang whose streets these used to be. */
	FString TurfOf;
};
