#pragma once

#include "CoreMinimal.h"

class UWorld;

/** A straight, axis-aligned road as it is laid out. */
struct FUORoad
{
	/** True when the road runs north-south (X changes, Y is fixed). */
	bool bAlongX = true;
	/** The coordinate that does not change along the road. */
	float Fixed = 0.0f;
	float Min = 0.0f;
	float Max = 0.0f;
	float Width = 500.0f;
	/** Traffic keeps off roads where story scenes happen on foot. */
	bool bTraffic = true;
};

/** A piece of road between two junctions. Pedestrians and traffic move along these. */
struct FUORoadSegment
{
	FVector2D A = FVector2D::ZeroVector;
	FVector2D B = FVector2D::ZeroVector;
	float Width = 500.0f;
	bool bTraffic = true;
};

struct FUOCityResult
{
	TArray<FUORoadSegment> Segments;
	int32 BuildingCount = 0;
	int32 VehicleCount = 0;
};

/**
 * Builds the wider city around the story core from rules, in greybox:
 * downtown towers to the east, suburbs to the south, an industrial zone and
 * port to the north, and farmland along the western highway. X is north and
 * Y is east, matching the compass.
 *
 * Thousands of boxes are drawn as a few instanced components (one per colour)
 * so the map stays cheap on integrated graphics. The layout is seeded, so it
 * is the same every run.
 */
class FUOCityBuilder
{
public:
	static FUOCityResult Build(UWorld* World);

	/**
	 * Which part of the map a point is in: "core" (the story streets around
	 * the precinct), "downtown", "suburbs", "industrial", "port" or "country".
	 * X is north and Y is east.
	 */
	static FName DistrictAt(const FVector2D& Point);

	/** The road layout, without spawning anything. */
	static void LayOutRoads(TArray<FUORoad>& OutRoads);

	/** Cuts roads at every crossing so each piece runs junction to junction. */
	static void SplitIntoSegments(const TArray<FUORoad>& Roads, TArray<FUORoadSegment>& OutSegments);
};
