// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DecoyPlayerController.generated.h"

class UInputMappingContext;

/** Adds the input mappings and passes menu keys to the round. */
UCLASS()
class DECOYHORDE_API ADecoyPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:

	UPROPERTY(EditAnywhere, Category="Input")
	TArray<TObjectPtr<UInputMappingContext>> MappingContexts;

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	void OnConfirm();
	void OnCancel();

public:

	ADecoyPlayerController();
};
