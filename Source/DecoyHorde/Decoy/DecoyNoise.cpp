// Decoy: Horde Protocol

#include "DecoyNoise.h"
#include "DecoyZombie.h"
#include "Engine/World.h"
#include "EngineUtils.h"

void DecoyNoise::Report(UWorld* World, const FVector& Location, float Range, EDecoyNoise Kind)
{
	if (!World || Range <= 0.0f)
	{
		return;
	}

	// there are at most 10 zombies in the level, so a plain loop is enough
	for (TActorIterator<ADecoyZombie> It(World); It; ++It)
	{
		if (!It->IsDead() && FVector::DistSquared(It->GetActorLocation(), Location) <= FMath::Square(Range))
		{
			It->HearNoise(Location, Kind);
		}
	}
}
