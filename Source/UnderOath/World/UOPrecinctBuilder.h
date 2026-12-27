#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

struct FUOBuildResult
{
	AActor* PlayerStart = nullptr;
	int32 PointsOfInterest = 0;
};

/**
 * Spawns the Phase 1 greybox from engine basic shapes: the 14th Precinct
 * interior, the plaza and street outside, a warehouse shell, a short
 * residential row, and the lighting. Everything here is placeholder
 * geometry and is meant to be replaced by a hand-built level.
 *
 * Units are centimetres. X is north, Y is east. The precinct occupies
 * X 0..3000, Y -1500..1500 with its entrance on the south wall at Y 0.
 */
class FUOPrecinctBuilder
{
public:
	static FUOBuildResult Build(UWorld* World);
};
