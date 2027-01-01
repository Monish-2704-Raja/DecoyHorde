// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "DecoyNoise.generated.h"

class UWorld;

UENUM(BlueprintType)
enum class EDecoyNoise : uint8
{
	None,
	Footstep,
	Gunshot,
	/** A car alarm or the generator: as strong a lure as a gunshot */
	Alarm,
	/** Not a sound: another zombie that is chasing called this one */
	PackAlert
};

namespace DecoyNoise
{
	/** Tells every living zombie within Range of Location about a noise. Range is in cm. */
	void Report(UWorld* World, const FVector& Location, float Range, EDecoyNoise Kind);
}
