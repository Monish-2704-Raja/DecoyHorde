// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "DecoyUserSettings.generated.h"

/**
 *  Always opens the game in a window and never saves another mode.
 *  On this macOS the engine waits forever for the switch to full screen, so a saved full screen mode would stop the game from starting.
 *  The window itself is set in Config/DefaultGameUserSettings.ini.
 */
UCLASS()
class DECOYHORDE_API UDecoyUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:

	virtual void SaveSettings() override {}
};
