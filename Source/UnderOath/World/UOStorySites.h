#pragma once

#include "CoreMinimal.h"

/**
 * Where the story's larger sites sit on the map.
 *
 * Each site was authored next to the precinct and is moved as a whole by one
 * of these offsets. The city generator leaves the matching lots empty.
 * X is north, Y is east, in centimetres.
 */
namespace UOStorySites
{
	/** Ironport: the container yard, The Anchor and the Moretti depot. Set down at the North Docks. */
	const FVector IronportOffset(26000.0, 0.0, 0.0);

	/** The substation, the Meridian Club and Police Headquarters. Set down in the first downtown block. */
	const FVector DowntownOffset(-950.0, 11700.0, 0.0);
}
