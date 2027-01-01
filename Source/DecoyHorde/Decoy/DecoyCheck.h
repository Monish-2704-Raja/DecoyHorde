// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"

class ACharacter;

/** Test only: walks a body through every spot of the level that can be reached and looks for anything solid-looking inside it */
namespace DecoyCheck
{
	/** Returns the number of parts that a body can stand in. bJump also climbs everything that a jump reaches */
	int32 Run(ACharacter* Body, bool bJump);
}
