// Decoy: Horde Protocol

#include "DecoyBot.h"
#include "DecoyGun.h"
#include "DecoyHorde.h"
#include "DecoyPlayerCharacter.h"
#include "DecoyRound.h"
#include "DecoyZombie.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "EngineUtils.h"
#include "Components/SpotLightComponent.h"
#include "Engine/SpotLight.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "UnrealClient.h"

namespace
{
	/** Rounds finished since the program started */
	int32 RoundsDone = 0;
}

UDecoyBot::UDecoyBot()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UDecoyBot::Hold(const FKey& Key, bool bDown)
{
	bool& bWas = Keys.FindOrAdd(Key);
	if (bWas != bDown)
	{
		bWas = bDown;
		if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
		{
			const UGameViewportClient* Client = GetWorld()->GetGameViewport();
			PC->InputKey(FInputKeyEventArgs(Client ? Client->Viewport : nullptr, IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(), Key, bDown ? IE_Pressed : IE_Released, bDown ? 1.0f : 0.0f, false, FPlatformTime::Cycles64()));
		}
	}
}

void UDecoyBot::Tap(const FKey& Key)
{
	Hold(Key, true);
	Hold(Key, false);
}

void UDecoyBot::Snap(const FString& Name)
{
	FString Folder = FPaths::ProjectSavedDir() / TEXT("BotShots");
	FParse::Value(FCommandLine::Get(), TEXT("DecoyShots="), Folder);
	FScreenshotRequest::RequestScreenshot(Folder / FString::Printf(TEXT("%s_%d_%s.png"), *Plan, RoundsDone, *Name), true, false);
}

void UDecoyBot::NextStep()
{
	++Step;
	StepStart = GetWorld()->GetTimeSeconds();
	Path.Reset();
	NextPathTime = 0.0;
	UE_LOG(LogDecoyHorde, Log, TEXT("BOT step %d"), Step);
}

void UDecoyBot::ReportFrames(const TCHAR* What)
{
	if (Frames.Num() < 30)
	{
		Frames.Reset();
		return;
	}
	Frames.Sort();
	double Sum = 0.0;
	for (float Frame : Frames)
	{
		Sum += Frame;
	}
	const float Worst = Frames[FMath::Clamp(FMath::FloorToInt(Frames.Num() * 0.99f), 0, Frames.Num() - 1)];
	UE_LOG(LogDecoyHorde, Log, TEXT("BOT fps %s: average %.1f, 1%% low %.1f, slowest frame %.0f ms, %d frames"), What, Frames.Num() / Sum, 1.0f / Worst, Frames.Last() * 1000.0f, Frames.Num());
	Frames.Reset();
}

bool UDecoyBot::MarkerAt(const TCHAR* Tag, FVector& Out) const
{
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsWithTag(this, FName(Tag), Found);
	if (Found.Num() > 0)
	{
		Out = Found[0]->GetActorLocation();
		return true;
	}
	return false;
}

void UDecoyBot::LookAt(const FVector& Point, float DeltaSeconds, float Speed)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	FVector Eye;
	FRotator View;
	PC->GetPlayerViewPoint(Eye, View);
	PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(), (Point - Eye).Rotation(), DeltaSeconds, Speed));
}

bool UDecoyBot::GoTo(const FVector& Goal, bool bSprint, float DeltaSeconds, bool bAim)
{
	const APlayerController* PC = Cast<APlayerController>(GetOwner());
	const APawn* Pawn = PC->GetPawn();
	const FVector At = Pawn->GetActorLocation();
	const double Now = GetWorld()->GetTimeSeconds();

	if (FVector::Dist2D(At, Goal) < 90.0)
	{
		Hold(EKeys::W, false);
		Hold(EKeys::LeftShift, false);
		return true;
	}

	if (Now >= NextPathTime)
	{
		NextPathTime = Now + 1.0;
		Path.Reset();
		if (UNavigationPath* Found = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), At, Goal))
		{
			Path = Found->PathPoints;
		}
		if (FVector::Dist2D(StuckLocation, At) < 40.0 && Now - StuckTime > 1.9)
		{
			UE_LOG(LogDecoyHorde, Warning, TEXT("BOT stuck at %s, path points %d"), *At.ToCompactString(), Path.Num());
			Tap(EKeys::SpaceBar);
		}
		if (FVector::Dist2D(StuckLocation, At) >= 40.0)
		{
			StuckLocation = At;
			StuckTime = Now;
		}
	}
	while (Path.Num() > 1 && FVector::Dist2D(At, Path[0]) < 60.0)
	{
		Path.RemoveAt(0);
	}

	FVector Next = Path.Num() > 0 ? Path[0] : Goal;
	Next.Z = At.Z + 50.0;
	if (bAim)
	{
		LookAt(Next, DeltaSeconds, 9.0f);
	}
	Hold(EKeys::W, true);
	Hold(EKeys::LeftShift, bSprint);
	return false;
}

bool UDecoyBot::Fight(float Range, float DeltaSeconds)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	ADecoyPlayerCharacter* Player = Cast<ADecoyPlayerCharacter>(PC->GetPawn());
	FVector Eye;
	FRotator View;
	PC->GetPlayerViewPoint(Eye, View);

	ADecoyZombie* Best = nullptr;
	float BestDistance = Range;
	for (TActorIterator<ADecoyZombie> It(GetWorld()); It; ++It)
	{
		const float Distance = FVector::Dist(It->GetActorLocation(), Eye);
		if (It->IsDead() || Distance >= BestDistance)
		{
			continue;
		}
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DecoyBotSight), true, Player);
		if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, It->GetMesh()->GetBoneLocation(FName("head")), ECC_Visibility, Params) && Hit.GetActor() != *It)
		{
			continue;
		}
		Best = *It;
		BestDistance = Distance;
	}
	if (!Best)
	{
		return false;
	}

	Hold(EKeys::W, false);
	Hold(EKeys::LeftShift, false);
	const FVector Head = Best->GetMesh()->GetBoneLocation(FName("head")) + FVector(0.0, 0.0, 4.0);
	LookAt(Head, DeltaSeconds, 11.0f);

	const double Now = GetWorld()->GetTimeSeconds();
	const float Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(View.Vector() | (Head - Eye).GetSafeNormal(), -1.0, 1.0)));
	if (Now >= NextClickTime && Off < FMath::RadiansToDegrees(FMath::Atan(9.0f / BestDistance)))
	{
		NextClickTime = Now + 0.55;
		Tap(EKeys::LeftMouseButton);
	}
	return true;
}

void UDecoyBot::PlayWin(ADecoyRound& Round, ADecoyPlayerCharacter& Player, float DeltaSeconds)
{
	const double T = GetWorld()->GetTimeSeconds() - StepStart;
	FVector Goal;
	switch (Step)
	{
	case 0:
		if (T > 2.0)
		{
			NextStep();
		}
		break;
	case 1:
		if (!Fight(900.0f, DeltaSeconds) && MarkerAt(TEXT("StageStreet"), Goal) && GoTo(Goal + FVector(150.0, 0.0, 0.0), false, DeltaSeconds))
		{
			NextStep();
		}
		break;
	case 2:
		// the shop, for the shotgun
		if (!Fight(1000.0f, DeltaSeconds) && MarkerAt(TEXT("ShopGun"), Goal) && GoTo(Goal, false, DeltaSeconds))
		{
			NextStep();
		}
		break;
	case 3:
		if (T > 0.5 && T < 0.6)
		{
			Tap(EKeys::One);
		}
		if (T > 1.2)
		{
			Tap(EKeys::One);
			NextStep();
		}
		break;
	case 4:
		if (!Fight(900.0f, DeltaSeconds) && MarkerAt(TEXT("AlleyIn"), Goal) && GoTo(Goal, false, DeltaSeconds))
		{
			NextStep();
		}
		break;
	case 5:
		if (!Fight(600.0f, DeltaSeconds) && MarkerAt(TEXT("DecoySpot"), Goal) && GoTo(Goal, false, DeltaSeconds))
		{
			Tap(EKeys::LeftMouseButton);
			NextStep();
		}
		break;
	case 6:
		if (MarkerAt(TEXT("AlleyIn"), Goal) && GoTo(Goal, true, DeltaSeconds))
		{
			NextStep();
		}
		break;
	case 7:
		// wait until the horde is in the alley
		if (Round.IsGateClear() || T > 12.0)
		{
			UE_LOG(LogDecoyHorde, Log, TEXT("BOT gate clear: %d after %.1f s"), Round.IsGateClear(), T);
			Snap(TEXT("GateClear"));
			NextStep();
		}
		break;
	default:
		if (MarkerAt(TEXT("Exit"), Goal))
		{
			GoTo(Goal, true, DeltaSeconds);
		}
		break;
	}
}

void UDecoyBot::PlayDeath(ADecoyRound& Round, ADecoyPlayerCharacter& Player, float DeltaSeconds)
{
	// runs straight at the horde, shoots a few and is overrun
	FVector Goal;
	if (Step == 0)
	{
		if (!Fight(700.0f, DeltaSeconds) && MarkerAt(TEXT("StageGate"), Goal) && GoTo(Goal, true, DeltaSeconds))
		{
			NextStep();
		}
	}
	else if (Step == 1)
	{
		if (!Fight(1300.0f, DeltaSeconds) || GetWorld()->GetTimeSeconds() - StepStart > 9.0)
		{
			NextStep();
		}
	}
	else if (MarkerAt(TEXT("GateHold"), Goal))
	{
		GoTo(Goal, true, DeltaSeconds);
		if (GetWorld()->GetTimeSeconds() > NextShotTime)
		{
			NextShotTime = GetWorld()->GetTimeSeconds() + 2.0;
			Snap(FString::Printf(TEXT("Overrun%d"), static_cast<int32>(GetWorld()->GetTimeSeconds() - StepStart) / 2));
		}
	}
}

void UDecoyBot::PlaySiege(float DeltaSeconds)
{
	// tries to win by shooting alone, without the decoy. It should fail
	FVector Goal;
	if (!Fight(Step == 0 ? 900.0f : 1800.0f, DeltaSeconds) && MarkerAt(Step == 0 ? TEXT("StageGate") : TEXT("Exit"), Goal) && GoTo(Goal, Step > 0, DeltaSeconds) && Step == 0)
	{
		NextStep();
	}
}

ADecoyZombie* UDecoyBot::Nearest(const FVector& From, float Range) const
{
	ADecoyZombie* Best = nullptr;
	for (TActorIterator<ADecoyZombie> It(GetWorld()); It; ++It)
	{
		const float Distance = FVector::Dist(It->GetActorLocation(), From);
		if (!It->IsDead() && !It->IsHidden() && Distance < Range)
		{
			Best = *It;
			Range = Distance;
		}
	}
	return Best;
}

void UDecoyBot::PlayAction(ADecoyPlayerCharacter& Player, float DeltaSeconds)
{
	const double T = GetWorld()->GetTimeSeconds() - StepStart;
	const FVector At = Player.GetActorLocation();
	ADecoyZombie* Target = Nearest(At, 3000.0f);
	auto Aim = [&](FName Bone, float Speed)
	{
		if (Target)
		{
			LookAt(Target->GetMesh()->GetBoneLocation(Bone), DeltaSeconds, Speed);
		}
	};
	// pictures at fixed times after the shot
	auto Shoot = [&](const TCHAR* Name, std::initializer_list<double> Times, double Ready)
	{
		if (!bClicked && T > Ready)
		{
			bClicked = true;
			Burst = 0;
			Tap(EKeys::LeftMouseButton);
			StepStart = GetWorld()->GetTimeSeconds() - Ready;
			return false;
		}
		if (bClicked && Burst < static_cast<int32>(Times.size()) && T - Ready >= Times.begin()[Burst])
		{
			Snap(FString::Printf(TEXT("%s%d"), Name, Burst++));
		}
		return bClicked && Burst >= static_cast<int32>(Times.size()) && T - Ready > Times.end()[-1] + 0.3;
	};
	auto Next = [&]()
	{
		bClicked = false;
		Burst = 0;
		NextStep();
	};

	FVector Goal;
	switch (Step)
	{
	case 0:
		if (T > 1.0 && Burst == 0) { Tap(EKeys::H); ++Burst; }
		Aim(FName("spine_03"), 9.0f);
		if (MarkerAt(TEXT("StageStreet"), Goal)) { GoTo(Goal, false, DeltaSeconds, !Target); }
		if (Target && FVector::Dist(Target->GetActorLocation(), At) < 650.0f)
		{
			Hold(EKeys::W, false);
			Snap(TEXT("DebugRing"));
			Next();
		}
		break;
	case 1:
		if (T > 0.3 && Burst == 0) { Tap(EKeys::H); ++Burst; }
		Aim(FName("spine_03"), 12.0f);
		if (Shoot(TEXT("BodyHit"), { 0.0, 0.15, 0.4 }, 0.7)) { Next(); }
		break;
	case 2:
		if (!bClicked) { Aim(FName("head"), 14.0f); }
		if (Shoot(TEXT("HeadShot"), { 0.0, 0.2, 0.6, 1.6 }, 0.6)) { Next(); }
		break;
	case 3:
		// stands still in front of the next one and is hit
		Aim(FName("head"), 9.0f);
		if (Target)
		{
			const bool bClose = FVector::Dist(Target->GetActorLocation(), At) < 330.0f;
			if (!bClose) { GoTo(Target->GetActorLocation(), true, DeltaSeconds, false); }
			else
			{
				Hold(EKeys::W, false);
				Hold(EKeys::LeftShift, false);
				if (GetWorld()->GetTimeSeconds() > NextClickTime && Burst < 12)
				{
					NextClickTime = GetWorld()->GetTimeSeconds() + 0.3;
					Snap(FString::Printf(TEXT("Attack%02d"), Burst++));
				}
			}
		}
		if (Burst >= 12 || T > 25.0)
		{
			Hold(EKeys::W, false);
			if (MarkerAt(TEXT("ShopGun"), Goal)) { Player.SetActorLocation(Goal + FVector(0.0, 60.0, 0.0), false, nullptr, ETeleportType::TeleportPhysics); }
			Next();
		}
		break;
	case 4:
		if (T > 1.0 && T - DeltaSeconds <= 1.0)
		{
			if (Target) { Player.SetActorLocation(Target->GetActorLocation() + Target->GetActorForwardVector() * 320.0, true, nullptr, ETeleportType::TeleportPhysics); }
		}
		if (!bClicked && T > 1.0) { Aim(FName("spine_05"), 14.0f); }
		if (Shoot(TEXT("Shotgun"), { 0.0, 0.1, 0.3, 0.9 }, 1.8)) { Next(); }
		break;
	case 5:
		if (Burst == 0) { Tap(EKeys::One); ++Burst; }
		if (T > 0.8 && Burst == 1) { Tap(EKeys::R); ++Burst; }
		if (T > 1.2 && Burst == 2) { Snap(TEXT("Reload0")); ++Burst; }
		if (T > 1.8 && Burst == 3) { Snap(TEXT("Reload1")); ++Burst; }
		if (T > 2.6) { UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false); }
		break;
	default:
		break;
	}
}

void UDecoyBot::Tour()
{
	// one picture from every camera tagged Shot, in order of name
	TArray<AActor*> Shots;
	UGameplayStatics::GetAllActorsWithTag(this, FName("Shot"), Shots);
	Shots.Sort([](const AActor& A, const AActor& B) { return A.Tags.Last().ToString() < B.Tags.Last().ToString(); });
	const double T = GetWorld()->GetTimeSeconds();
	const int32 Index = Step / 2;
	if (!Shots.IsValidIndex(Index))
	{
		if (T > StepStart + 1.0)
		{
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
		return;
	}
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	PC->SetViewTarget(Shots[Index]);
	// the close-ups get the flashlight, as the player would see them
	static TWeakObjectPtr<ASpotLight> Torch;
	if (!Torch.IsValid())
	{
		Torch = GetWorld()->SpawnActor<ASpotLight>();
		Torch->SetMobility(EComponentMobility::Movable);
		USpotLightComponent* Light = Torch->SpotLightComponent;
		if (const ADecoyPlayerCharacter* Pawn = Cast<ADecoyPlayerCharacter>(PC->GetPawn()))
		{
			if (const USpotLightComponent* From = Pawn->FindComponentByClass<USpotLightComponent>())
			{
				Light->SetUseInverseSquaredFalloff(From->bUseInverseSquaredFalloff);
				Light->SetLightFalloffExponent(From->LightFalloffExponent);
				Light->SetIntensityUnits(From->IntensityUnits);
				Light->SetIntensity(From->Intensity);
				Light->SetAttenuationRadius(From->AttenuationRadius);
				Light->SetInnerConeAngle(From->InnerConeAngle);
				Light->SetOuterConeAngle(From->OuterConeAngle);
				Light->SetLightColor(From->GetLightColor());
			}
		}
	}
	const bool bTorch = Shots[Index]->Tags.Last().ToString().Contains(TEXT("_z"));
	Torch->SetActorLocationAndRotation(Shots[Index]->GetActorLocation() + Shots[Index]->GetActorRightVector() * 14.0 - FVector(0.0, 0.0, 10.0), Shots[Index]->GetActorRotation());
	Torch->SpotLightComponent->SetVisibility(bTorch);
	if (PC->GetHUD())
	{
		PC->GetHUD()->bShowHUD = false;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("DecoyProfile")) && Step % 2 == 0 && T > StepStart + 1.0 && T - GetWorld()->GetDeltaSeconds() <= StepStart + 1.0)
	{
		UE_LOG(LogDecoyHorde, Log, TEXT("BOT profile %s"), *Shots[Index]->Tags.Last().ToString());
		PC->ConsoleCommand(TEXT("ProfileGPU"));
	}
	if (Step % 2 == 0 && T > StepStart + (Index == 0 ? 5.0 : 1.3))
	{
		Snap(Shots[Index]->Tags.Last().ToString());
		NextStep();
	}
	else if (Step % 2 == 1 && T > StepStart + 0.25)
	{
		ReportFrames(*Shots[Index]->Tags.Last().ToString());
		NextStep();
	}
}

void UDecoyBot::TickComponent(float DeltaSeconds, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaSeconds, TickType, ThisTickFunction);

	const double Real = FPlatformTime::Seconds();
	if (LastFrame > 0.0)
	{
		Frames.Add(Real - LastFrame);
	}
	LastFrame = Real;

	ADecoyRound* Round = ADecoyRound::Get(this);
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!Round || !PC || GetWorld()->GetTimeSeconds() < 0.5)
	{
		return;
	}
	if (Plan == TEXT("tour"))
	{
		Tour();
		return;
	}

	const int32 Phase = static_cast<int32>(Round->GetPhase());
	const double PhaseTime = GetWorld()->GetRealTimeSeconds() - Round->GetPhaseStartTime();
	if (Phase != LastPhase)
	{
		LastPhase = Phase;
		StepStart = GetWorld()->GetTimeSeconds();
		Frames.Reset();
		LastStage = 0;
		NextShotTime = 0.0;
	}

	switch (Round->GetPhase())
	{
	case EDecoyPhase::Title:
	case EDecoyPhase::HowToPlay:
		if (PhaseTime > 4.0 && NextShotTime == 0.0)
		{
			NextShotTime = 1.0;
			Snap(Round->GetPhase() == EDecoyPhase::Title ? TEXT("Title") : TEXT("HowTo"));
		}
		if (PhaseTime > 4.6)
		{
			ReportFrames(Round->GetPhase() == EDecoyPhase::Title ? TEXT("title") : TEXT("how to play"));
			Tap(EKeys::Enter);
		}
		break;

	case EDecoyPhase::Playing:
	{
		ADecoyPlayerCharacter* Player = Cast<ADecoyPlayerCharacter>(PC->GetPawn());
		if (!Player)
		{
			break;
		}
		if (RoundsDone > 0)
		{
			// this is the retry: check that the round is fresh, play a little, then quit
			if (PhaseTime > 3.0)
			{
				Snap(TEXT("Retry"));
			}
			if (PhaseTime > 3.6)
			{
				const ADecoyGun* Gun = Cast<ADecoyGun>(Player->GetCurrentWeapon());
				UE_LOG(LogDecoyHorde, Log, TEXT("BOT retry ok: stage %d, %.0f s left, health %.0f, %d+%d rounds"), Round->GetStage(), Round->GetTimeLeft(), Player->GetHealth(), Gun ? Gun->GetRoundsInMagazine() : -1, Gun ? Gun->GetSpareRounds() : -1);
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			break;
		}
		if (Round->GetStage() != LastStage)
		{
			if (LastStage > 0)
			{
				ReportFrames(*FString::Printf(TEXT("stage %d"), LastStage));
			}
			LastStage = Round->GetStage();
			NextShotTime = GetWorld()->GetTimeSeconds() + 2.2;
		}
		if (Plan != TEXT("death") && Plan != TEXT("action") && GetWorld()->GetTimeSeconds() > NextShotTime)
		{
			NextShotTime = GetWorld()->GetTimeSeconds() + (Plan == TEXT("timeout") ? 40.0 : 5.0);
			Snap(FString::Printf(TEXT("Stage%d_%03d"), LastStage, FMath::RoundToInt(Round->GetTimeLeft())));
		}
		if (Plan == TEXT("action"))
		{
			PlayAction(*Player, DeltaSeconds);
		}
		else if (Plan == TEXT("win"))
		{
			PlayWin(*Round, *Player, DeltaSeconds);
		}
		else if (Plan == TEXT("death"))
		{
			PlayDeath(*Round, *Player, DeltaSeconds);
		}
		else if (Plan == TEXT("siege"))
		{
			PlaySiege(DeltaSeconds);
		}
		else
		{
			Fight(600.0f, DeltaSeconds);
		}
		break;
	}

	default:
		for (TPair<FKey, bool>& Pair : Keys)
		{
			if (Pair.Value)
			{
				Hold(Pair.Key, false);
			}
		}
		if (PhaseTime > 3.0 && NextShotTime == 0.0)
		{
			NextShotTime = 1.0;
			Snap(Round->GetPhase() == EDecoyPhase::Won ? TEXT("WinScreen") : TEXT("LoseScreen"));
		}
		if (PhaseTime > 3.8)
		{
			++RoundsDone;
			Tap(EKeys::Enter);
		}
		break;
	}
}
