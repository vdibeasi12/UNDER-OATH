#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/UOCityBuilder.h"
#include "UOAmbientLife.generated.h"

class UInstancedStaticMeshComponent;

/**
 * Pedestrians and traffic.
 *
 * A fixed, small number of people and cars is kept around the player: anyone
 * who falls too far behind is moved to a road ahead. That gives busy streets
 * wherever the player is, across a large map, at a cost that suits integrated
 * graphics. All of them are instances of two or three meshes, moved along the
 * road segments each frame.
 *
 * Traffic is solid and stops for the player and for the car in front.
 * Pedestrians are not solid; they step aside when the player gets close.
 * Neither can be spoken to, arrested or hurt yet.
 */
UCLASS()
class UNDEROATH_API AUOAmbientLife : public AActor
{
	GENERATED_BODY()

public:
	AUOAmbientLife();

	virtual void Tick(float DeltaSeconds) override;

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
	};

	bool PlaceNear(FAgent& Agent, const FVector2D& Around, float MinRange, float MaxRange, bool bTrafficOnly);
	void Advance(FAgent& Agent, float Step, bool bTrafficOnly);
	FVector2D PositionOf(const FAgent& Agent, FVector2D& OutDirection) const;
	float SegmentLength(int32 SegmentIndex) const;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Ambient")
	TObjectPtr<UInstancedStaticMeshComponent> PedestrianBodies;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Ambient")
	TObjectPtr<UInstancedStaticMeshComponent> PedestrianHeads;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Ambient")
	TObjectPtr<UInstancedStaticMeshComponent> CarBodies;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Ambient")
	TObjectPtr<UInstancedStaticMeshComponent> CarCabins;

	TArray<FUORoadSegment> Segments;
	/** Segment indices meeting at each junction, keyed by the junction's position. */
	TMap<FIntPoint, TArray<int32>> Junctions;
	TArray<FAgent> Pedestrians;
	TArray<FAgent> Traffic;
	FRandomStream Random;
	int32 RecycleCursor = 0;
	bool bReady = false;
};
