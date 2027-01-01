#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/UOInteractable.h"
#include "World/UOCityBuilder.h"
#include "UOAmbientLife.generated.h"

class ATextRenderActor;
class AUOAmbientLife;
class USphereComponent;
class UStaticMesh;
class UInstancedStaticMeshComponent;

/** How a kind of pedestrian behaves when the player gets in their way. */
enum class EUOPedestrianManner : uint8
{
	/** Steps aside and says something civil. */
	Polite,
	/** Stops, holds their ground and tells you about it. */
	Stubborn,
	/** Gets out of the way fast. */
	Nervous,
	/** Carries on as if you were not there. */
	Oblivious
};

/**
 * A kind of person on the street, defined in a data file under
 * Content/Data/Pedestrians (or a mod's Pedestrians folder). See Docs/MODDING.md.
 */
struct UNDEROATH_API FUOPedestrianType
{
	FName Id;
	FText Name;
	FLinearColor Color = FLinearColor(0.22f, 0.26f, 0.34f);
	float SpeedMin = 110.0f;
	float SpeedMax = 160.0f;
	float Height = 1.0f;
	/** How common this kind is, relative to the others. */
	int32 Weight = 10;
	EUOPedestrianManner Manner = EUOPedestrianManner::Polite;
	/** Said when the player walks into them. */
	TArray<FString> BumpLines;
	/** Said when the player drives close to them. */
	TArray<FString> CarLines;
	/** Said now and then as the player walks past. */
	TArray<FString> PassingLines;
	/** Parts of the map this kind is found in (see FUOCityBuilder::DistrictAt). Empty = everywhere. */
	TArray<FName> Districts;
	/** True for someone who holds a street corner instead of walking. */
	bool bStands = false;
	/** Conversation opened when the detective stops them. None = they cannot be stopped. */
	FName Dialogue;

	static bool ParseJson(const FString& JsonText, FUOPedestrianType& Out, FString& OutError);
};

/** What happens when a car and a pedestrian meet, kept apart from the crowd so it can be tested. */
struct UNDEROATH_API FUORoadSafety
{
	/** True when a car moving at this speed (cm/s) with its centre this far (cm) from someone has hit them. */
	static bool IsStruck(float CarSpeed, float Range);

	/** What hitting someone costs. Running lights and siren is an emergency run, which counts for something. */
	static void Penalty(bool bSirenOn, int32& OutPublicReputation, int32& OutInternalAffairs, int32& OutIntegrity);

	/** The nearest to the road a pedestrian is pushed when a building is in the way: just inside the kerb. Centimetres from the road's centre. */
	static float KerbLine(float RoadWidth) { return RoadWidth * 0.5f + 40.0f; }

	/** How far a pedestrian who is inside a wall is moved back toward the road each time it is noticed. */
	static float NudgeTowardRoad(float Lateral, float RoadWidth);

	/** People this close to a siren get off the road. Centimetres. */
	static float SirenClearRange() { return 1700.0f; }
};

/**
 * Pedestrians are drawn as mesh instances, not actors, so there is nothing for
 * the detective to press Interact on. This invisible stand-in follows whichever
 * pedestrian is nearest and passes the interaction on.
 */
UCLASS()
class UNDEROATH_API AUOPedestrianProxy : public AActor, public IUOInteractable
{
	GENERATED_BODY()

public:
	AUOPedestrianProxy();

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	TWeakObjectPtr<AUOAmbientLife> Life;
	int32 PedestrianIndex = INDEX_NONE;
	FText KindName;
	FName DialogueId;

private:
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Ambient")
	TObjectPtr<USphereComponent> Touch;
};

/**
 * Pedestrians and traffic.
 *
 * A fixed, small number of people and cars is kept around the player: anyone
 * who falls too far behind is moved to a road ahead. That gives busy streets
 * wherever the player is, across a large map, at a cost that suits integrated
 * graphics. All of them are instances of a few meshes, moved along the road
 * segments each frame.
 *
 * Each pedestrian is one of the kinds loaded from data, which sets their
 * clothes colour, height, pace, manner and what they say. Their lines appear
 * as text over their head.
 *
 * Traffic is solid and stops for the player and for the car in front.
 * Pedestrians are not solid. Neither can be spoken to, arrested or hurt yet.
 */
UCLASS()
class UNDEROATH_API AUOAmbientLife : public AActor
{
	GENERATED_BODY()

public:
	AUOAmbientLife();

	virtual void Tick(float DeltaSeconds) override;

	/** Tells everyone on the street that a shot was fired here. Safe to call from anywhere. */
	static void ReportGunshot(const UObject* WorldContext, const FVector& Location);

	/** The detective has stopped this pedestrian to talk. They stand still until the conversation ends. */
	void HoldPedestrian(int32 PedestrianIndex);

	/** The traffic car nearest a point, if one is within range. Fills in which car, its identity number and the road it is on. */
	bool FindNearestCar(const FVector2D& From, float MaxRange, int32& OutCar, int32& OutIdentity, int32& OutSegment) const;

	/** Takes a traffic car off the road. Another is placed somewhere else in time. */
	void RemoveCar(int32 CarIndex);

	/** Call once after spawning, with the road network. */
	void Setup(const TArray<FUORoadSegment>& InSegments);

	UPROPERTY(EditAnywhere, Category = "Under Oath|Ambient")
	int32 PedestrianCount = 70;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Ambient")
	int32 TrafficCount = 24;

	/** People further than this from the player are moved closer. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Ambient")
	float PedestrianRange = 9000.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Ambient")
	float TrafficRange = 20000.0f;

private:
	struct FAgent
	{
		int32 Segment = INDEX_NONE;
		/** True when travelling from the segment's A end to its B end. */
		bool bForward = true;
		float Distance = 0.0f;
		float Speed = 0.0f;
		float CruiseSpeed = 0.0f;
		/** Offset to the right of travel. */
		float Lateral = 0.0f;
		float Dodge = 0.0f;
		/** Pedestrians only: which kind they are, and their slot in that kind's mesh batch. */
		int32 Type = 0;
		int32 TypeSlot = 0;
		double QuietUntil = 0.0;
		bool bPlayerWasNear = false;
		/** Pedestrians only: they have walked into a wall once, so they no longer step away from the road to let things pass. */
		bool bHemmedIn = false;
		/** Cars only: a number the police computer turns into a registration record. New each time the car is placed. */
		int32 Identity = 0;
	};

	struct FSpeech
	{
		int32 Pedestrian = INDEX_NONE;
		double Until = 0.0;
	};

	void LoadPedestrianTypes();
	bool PlaceNear(FAgent& Agent, const FVector2D& Around, float MinRange, float MaxRange, bool bTrafficOnly);
	void Advance(FAgent& Agent, float Step, bool bTrafficOnly);
	FVector2D PositionOf(const FAgent& Agent, FVector2D& OutDirection) const;
	float SegmentLength(int32 SegmentIndex) const;
	void Say(int32 PedestrianIndex, const TArray<FString>& Lines, double Now);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> PedestrianBodies;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Ambient")
	TObjectPtr<UInstancedStaticMeshComponent> PedestrianHeads;

	/** Two legs for everyone, in one batch: instance 2n and 2n+1 belong to pedestrian n. */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> PedestrianLegs;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Ambient")
	TObjectPtr<UInstancedStaticMeshComponent> CarBodies;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Ambient")
	TObjectPtr<UInstancedStaticMeshComponent> CarCabins;

	/** A few floating captions, shared between whoever is talking. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ATextRenderActor>> SpeechActors;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY(Transient)
	TObjectPtr<AUOPedestrianProxy> Proxy;

	int32 HeldPedestrian = INDEX_NONE;
	double HeldSince = 0.0;

	TArray<FUOPedestrianType> PedestrianTypes;
	TArray<FSpeech> Speeches;
	TArray<FUORoadSegment> Segments;
	/** Segment indices meeting at each junction, keyed by the junction's position. */
	TMap<FIntPoint, TArray<int32>> Junctions;
	TArray<FAgent> Pedestrians;
	TArray<FAgent> Traffic;
	FRandomStream Random;
	int32 RecycleCursor = 0;
	double NextSpeechAllowed = 0.0;
	double PanicUntil = 0.0;
	double NextHitAllowed = 0.0;
	FVector2D PanicOrigin = FVector2D::ZeroVector;
	TArray<FString> PanicLines;
	bool bReady = false;
};
