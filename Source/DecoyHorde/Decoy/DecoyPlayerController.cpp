// Decoy: Horde Protocol

#include "DecoyPlayerController.h"
#include "DecoyHordeCameraManager.h"
#include "DecoyRound.h"
#include "DecoyBot.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/ConstructorHelpers.h"

ADecoyPlayerController::ADecoyPlayerController()
{
	PlayerCameraManagerClass = ADecoyHordeCameraManager::StaticClass();

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> Move(TEXT("/Game/Input/IMC_Default"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> Look(TEXT("/Game/Input/IMC_MouseLook"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> Guns(TEXT("/Game/Variant_Shooter/Input/IMC_Weapons"));
	MappingContexts = { Move.Object, Look.Object, Guns.Object };
}

void ADecoyPlayerController::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;

#if !UE_BUILD_SHIPPING
	// -DecoyBot=win plays a round by itself, for testing
	FString Plan;
	if (FParse::Value(FCommandLine::Get(), TEXT("DecoyBot="), Plan))
	{
		UDecoyBot* Bot = NewObject<UDecoyBot>(this);
		Bot->Plan = Plan;
		Bot->RegisterComponent();
	}
#endif
}

void ADecoyPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		for (UInputMappingContext* Context : MappingContexts)
		{
			if (Context)
			{
				Input->AddMappingContext(Context, 0);
			}
		}
	}

	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ADecoyPlayerController::OnConfirm);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ADecoyPlayerController::OnCancel);
}

void ADecoyPlayerController::OnConfirm()
{
	if (ADecoyRound* Round = ADecoyRound::Get(this))
	{
		Round->Confirm();
	}
}

void ADecoyPlayerController::OnCancel()
{
	if (ADecoyRound* Round = ADecoyRound::Get(this))
	{
		Round->Cancel();
	}
}
