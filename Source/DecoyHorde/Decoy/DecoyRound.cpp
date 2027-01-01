// Decoy: Horde Protocol

#include "DecoyRound.h"
#include "DecoyProps.h"
#include "DecoyInteract.h"
#include "DecoyAssets.h"
#include "DecoyHorde.h"
#include "DecoyHUD.h"
#include "DecoyFx.h"
#include "DecoyPlayerCharacter.h"
#include "DecoyPlayerController.h"
#include "DecoyZombie.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Engine/GameViewportClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 LastLevel = 3;

	FName LevelPath(int32 Level)
	{
		return Level >= 3 ? FName("/Game/Decoy/Maps/L_Camp") : Level == 2 ? FName("/Game/Decoy/Maps/L_Depot") : FName("/Game/Decoy/Maps/L_Street");
	}
}

const TCHAR* ADecoyRound::LevelName(int32 InLevel)
{
	return InLevel >= 3 ? TEXT("THE QUARANTINE CAMP") : InLevel == 2 ? TEXT("THE FREIGHT YARD") : TEXT("THE STREET");
}

#define LOCTEXT_NAMESPACE "Decoy"

ADecoyRound::ADecoyRound()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FClassFinder<APawn> PawnClass(TEXT("/Game/Decoy/Blueprints/BP_DecoyPlayer"));
	if (PawnClass.Succeeded())
	{
		DefaultPawnClass = PawnClass.Class;
	}
	HUDClass = ADecoyHUD::StaticClass();

	PlayerControllerClass = ADecoyPlayerController::StaticClass();
}

ADecoyRound* ADecoyRound::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetAuthGameMode<ADecoyRound>() : nullptr;
}

ADecoyPlayerCharacter* ADecoyRound::Player() const
{
	return Cast<ADecoyPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
}

AActor* ADecoyRound::Marker(FName Tag) const
{
	if (const TWeakObjectPtr<AActor>* Known = Markers.Find(Tag))
	{
		return Known->Get();
	}
	AActor* Found = nullptr;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Tag))
		{
			Found = *It;
			break;
		}
	}
	Markers.Add(Tag, Found);
	return Found;
}

bool ADecoyRound::InMarker(FName Tag, const FVector& Location) const
{
	const AActor* Zone = Marker(Tag);
	return Zone && Zone->GetComponentsBoundingBox(true).IsInsideXY(Location);
}

void ADecoyRound::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	// before the player arrives, who asks which level this is
	Super::InitGame(MapName, Options, ErrorMessage);
	Level = MapName.Contains(TEXT("L_Camp")) ? 3 : MapName.Contains(TEXT("L_Depot")) ? 2 : 1;
}

void ADecoyRound::BeginPlay()
{
	Super::BeginPlay();

	// 30 frames a second keeps the laptop cool. -DecoyNoCap is for measuring
	GEngine->SetMaxFPS(FParse::Param(FCommandLine::Get(), TEXT("DecoyNoCap")) ? 0.0f : 30.0f);
	GAreScreenMessagesEnabled = false;
	if (IConsoleVariable* Smoothing = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.AntiAliasingQuality")))
	{
		Smoothing->Set(2, ECVF_SetByCode);
	}

	const float Lengths[] = { 200.0f, 240.0f, 270.0f };
	const float Scales[] = { 1.3f, 2.2f, 1.0f };
	RoundLength = Lengths[Level - 1];
	ReinforceScale = Scales[Level - 1];
	GateTime = Level == 3 ? 30.0f : 25.0f;
	GeneratorCount = 0;
	for (TActorIterator<ADecoyGenerator> It(GetWorld()); It; ++It)
	{
		++GeneratorCount;
	}
	if (UDecoyAssets* Assets = UDecoyAssets::Get(this))
	{
		Assets->Preload();
	}
	ADecoyFx::Get(this);

	TitleCamera = Marker(FName("TitleCamera"));
	if (UDecoyAssets* Assets = UDecoyAssets::Get(this))
	{
		if (IsYard())
		{
			if (Assets->Loadout.bValid)
			{
				Kills = Assets->Loadout.Kills;
				Shots = Assets->Loadout.Shots;
				TimeBefore = Assets->Loadout.Time;
			}
		}
		else
		{
			Assets->Loadout = FDecoyLoadout();
		}
	}
	TimeLeft = RoundLength;
	if (TActorIterator<ADirectionalLight> It(GetWorld()); It)
	{
		Moon = It->GetLightComponent();
		MoonIntensity = Moon->Intensity;
	}

	StartLoop(TEXT("S_RainLoop"), 0.55f);
	StartLoop(TEXT("S_AmbienceLoop"), 0.7f);

	const bool bSkipTitle = UGameplayStatics::HasOption(OptionsString, TEXT("Play"));
	SpawnStage(FName("Z1"), 1);
	SpawnStage(FName("Z2"), 2);
	SpawnStage(FName("Z3"), 3);
	SetPhase(bSkipTitle ? EDecoyPhase::Playing : EDecoyPhase::Title);
	TickDirector();
}

void ADecoyRound::StartLoop(const TCHAR* Name, float Volume)
{
	if (USoundBase* Sound = UDecoyAssets::Sound(this, Name))
	{
		Loops.Add(UGameplayStatics::SpawnSound2D(this, Sound, Volume));
	}
}

void ADecoyRound::SetPhase(EDecoyPhase NewPhase)
{
	UE_LOG(LogDecoyHorde, Log, TEXT("ROUND phase %s"), *StaticEnum<EDecoyPhase>()->GetNameStringByValue(static_cast<int64>(NewPhase)));
	Phase = NewPhase;
	PhaseStart = GetWorld()->GetRealTimeSeconds();

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}

	const bool bPlaying = Phase == EDecoyPhase::Playing;
	// these two count their calls, so start from zero each time
	PC->ResetIgnoreInputFlags();
	PC->SetIgnoreMoveInput(!bPlaying);
	PC->SetIgnoreLookInput(!bPlaying);

	if (Phase == EDecoyPhase::Title && TitleCamera)
	{
		PC->SetViewTarget(TitleCamera);
	}
	if (bPlaying)
	{
		StageStart = GetWorld()->GetRealTimeSeconds();
		if (APawn* Pawn = PC->GetPawn())
		{
			PC->SetViewTarget(Pawn);
		}
	}
}

void ADecoyRound::SetStage(int32 NewStage)
{
	if (NewStage <= Stage)
	{
		return;
	}
	Stage = NewStage;
	StageStart = GetWorld()->GetRealTimeSeconds();
	UE_LOG(LogDecoyHorde, Log, TEXT("ROUND stage %d, %.1f s left"), Stage, TimeLeft);
	UDecoyAssets::Play2D(this, TEXT("S_Stage"), 0, 0.6f);
	TickDirector();
}

void ADecoyRound::Confirm()
{
	// a short pause keeps one key press from skipping two screens
	if (GetWorld()->GetRealTimeSeconds() - PhaseStart < 0.6)
	{
		return;
	}

	UDecoyAssets::Play2D(this, TEXT("S_Click"), 0, 0.7f);
	switch (Phase)
	{
	case EDecoyPhase::Title:		SetPhase(EDecoyPhase::HowToPlay); break;
	case EDecoyPhase::HowToPlay:	SetPhase(EDecoyPhase::Playing); break;
	case EDecoyPhase::Cleared:
		UE_LOG(LogDecoyHorde, Log, TEXT("ROUND on to level %d"), Level + 1);
		UGameplayStatics::OpenLevel(this, LevelPath(Level + 1), true, TEXT("Play"));
		break;
	case EDecoyPhase::Won:
	case EDecoyPhase::Lost:			Restart(true); break;
	default: break;
	}
}

void ADecoyRound::Cancel()
{
	if (Phase == EDecoyPhase::Title)
	{
		UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false);
	}
	else
	{
		Restart(false);
	}
}

void ADecoyRound::Restart(bool bSkipTitle)
{
	UE_LOG(LogDecoyHorde, Log, TEXT("ROUND restart, %s"), bSkipTitle ? TEXT("retry") : TEXT("title"));
	// dying starts the same level again, with what was carried in; anything else goes back to the street
	const bool bSame = bSkipTitle && Phase == EDecoyPhase::Lost;
	UGameplayStatics::OpenLevel(this, LevelPath(bSame ? Level : 1), true, bSkipTitle ? TEXT("Play") : TEXT(""));
}

void ADecoyRound::EndRound(bool bWon, const FString& Reason)
{
	if (Phase != EDecoyPhase::Playing)
	{
		return;
	}
	EndReason = Reason;
	UE_LOG(LogDecoyHorde, Log, TEXT("ROUND %s: %s, %.1f s left, %d kills, %d shots"), bWon ? TEXT("WON") : TEXT("LOST"), *Reason, TimeLeft, Kills, Shots);
	const bool bOnward = bWon && Level < LastLevel;
	if (bOnward)
	{
		UDecoyAssets* Assets = UDecoyAssets::Get(this);
		const ADecoyPlayerCharacter* Pawn = Player();
		if (Assets && Pawn)
		{
			Pawn->SaveLoadout(Assets->Loadout);
			Assets->Loadout.Kills = Kills;
			Assets->Loadout.Shots = Shots;
			Assets->Loadout.Time = GetRoundTime();
		}
	}
	SetPhase(bOnward ? EDecoyPhase::Cleared : bWon ? EDecoyPhase::Won : EDecoyPhase::Lost);
	UDecoyAssets::Play2D(this, bWon ? TEXT("S_Win") : TEXT("S_Lose"), 0, 0.9f);

	// nothing attacks behind an end screen
	for (ADecoyZombie* Zombie : Zombies)
	{
		if (IsValid(Zombie))
		{
			Zombie->SetActive(false);
		}
	}
}

void ADecoyRound::OnPlayerDied()
{
	EndRound(false, TEXT("They got you"));
}

void ADecoyRound::OnZombieDied(ADecoyZombie* Zombie)
{
	++Kills;

	// bodies stay, but not without end
	Corpses.RemoveAll([](const TWeakObjectPtr<ADecoyZombie>& Body) { return !Body.IsValid(); });
	Corpses.Add(Zombie);
	while (Corpses.Num() > 9)
	{
		Corpses[0]->Destroy();
		Corpses.RemoveAt(0);
	}
	NextReinforceTime = FMath::Min(NextReinforceTime, GetWorld()->GetTimeSeconds() + (Level == 3 && GeneratorsOn == 0 ? 6.0 : ReinforceDelay * ReinforceScale));
	TickDirector();
}

float ADecoyRound::GetGateProgress() const
{
	return GateStart > 0.0 ? FMath::Clamp(static_cast<float>(GetWorld()->GetTimeSeconds() - GateStart) / GateTime, 0.0f, 1.0f) : 0.0f;
}

void ADecoyRound::OnAlarm(const FVector& Location, float Seconds)
{
	UE_LOG(LogDecoyHorde, Log, TEXT("ROUND car alarm at %s"), *Location.ToCompactString());
	if (Phase == EDecoyPhase::Playing && !IsYard())
	{
		LureUntil = FMath::Max(LureUntil, GetWorld()->GetTimeSeconds() + Seconds);
	}
}

void ADecoyRound::OnGenerator(const FVector& Location)
{
	if (Phase != EDecoyPhase::Playing || GateStart > 0.0)
	{
		return;
	}
	++GeneratorsOn;
	UE_LOG(LogDecoyHorde, Log, TEXT("ROUND generator %d of %d at %s"), GeneratorsOn, GeneratorCount, *Location.ToCompactString());
	if (GeneratorsOn < GeneratorCount)
	{
		// the first one wakes the camp, but the gate needs both
		StageStart = GetWorld()->GetRealTimeSeconds();
		NextReinforceTime = GetWorld()->GetTimeSeconds() + 3.0;
		if (const ADecoyPlayerCharacter* Pawn = Player())
		{
			Pawn->Tell(FString::Printf(TEXT("GENERATOR %d OF %d RUNNING"), GeneratorsOn, GeneratorCount));
		}
		UDecoyAssets::Play2D(this, TEXT("S_Stage"), 0, 0.6f);
		SetStage(2);
		return;
	}
	GateStart = GetWorld()->GetTimeSeconds();
	for (TActorIterator<ADecoyRollGate> It(GetWorld()); It; ++It)
	{
		It->Open(GateTime);
	}
	SetStage(3);
}

void ADecoyRound::OnGunshot(const FVector& Location)
{
	++Shots;
	OnLoudNoise(Location);
}

void ADecoyRound::OnLoudNoise(const FVector& Location)
{
	if (Phase != EDecoyPhase::Playing)
	{
		return;
	}
	const bool bInAlley = InMarker(FName("DecoyZone"), Location);
	UE_LOG(LogDecoyHorde, Log, TEXT("ROUND loud noise at %s%s"), *Location.ToCompactString(), bInAlley ? TEXT(" (decoy zone)") : TEXT(""));
	if (bInAlley && Stage >= 2)
	{
		// only the decoy empties the gate; shooting anywhere else brings more of them
		LureUntil = GetWorld()->GetTimeSeconds() + 25.0;
		SetStage(4);
	}
}

void ADecoyRound::SpawnStage(FName Tag, int32 ForStage)
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Tag))
		{
			SpawnZombie(It->GetActorLocation(), It->GetActorRotation().Yaw, ForStage);
		}
	}
}

ADecoyZombie* ADecoyRound::SpawnZombie(const FVector& Location, float Yaw, int32 ForStage)
{
	Zombies.RemoveAll([](const ADecoyZombie* Zombie) { return !IsValid(Zombie); });
	int32 Living = 0;
	for (const ADecoyZombie* Zombie : Zombies)
	{
		Living += Zombie->IsDead() ? 0 : 1;
	}
	if (Living >= MaxZombies)
	{
		return nullptr;
	}

	UClass* ZombieClass = LoadClass<ADecoyZombie>(nullptr, TEXT("/Game/Decoy/Blueprints/BP_DecoyZombie.BP_DecoyZombie_C"));
	if (!ZombieClass)
	{
		UE_LOG(LogDecoyHorde, Error, TEXT("Zombie Blueprint is missing"));
		return nullptr;
	}

	const double SpawnStart = FPlatformTime::Seconds();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	ADecoyZombie* Zombie = GetWorld()->SpawnActor<ADecoyZombie>(ZombieClass, Location, FRotator(0.0f, Yaw, 0.0f), Params);
	if (Zombie)
	{
		Zombie->Setup(NextLook++, ForStage, Level);
		Zombie->SetActive(false);
		Zombies.Add(Zombie);
		UE_LOG(LogDecoyHorde, Log, TEXT("ROUND spawned %s in %.1f ms%s"), *Zombie->GetName(), (FPlatformTime::Seconds() - SpawnStart) * 1000.0, Zombie->IsBrute() ? TEXT(" (brute)") : TEXT(""));
	}
	return Zombie;
}

bool ADecoyRound::IsGateClear() const
{
	const AActor* Exit = Marker(FName("Exit"));
	if (!Exit)
	{
		return false;
	}
	int32 Near = 0;
	for (const ADecoyZombie* Zombie : Zombies)
	{
		if (IsValid(Zombie) && !Zombie->IsDead() && FVector::Dist2D(Zombie->GetActorLocation(), Exit->GetActorLocation()) < 900.0)
		{
			++Near;
		}
	}
	return Near <= 1;
}

void ADecoyRound::TickDirector()
{
	const ADecoyPlayerCharacter* Pawn = Player();
	const bool bPlaying = Phase == EDecoyPhase::Playing && Pawn && !Pawn->IsDead();
	const double Now = GetWorld()->GetTimeSeconds();

	// reinforcements keep the gate blocked (in the yard: keep coming at the generator), but not while the horde is away following a shot
	const bool bHunted = Stage >= 3 || GeneratorsOn > 0;
	// the camp is never quiet, even before the first generator runs
	const bool bTrickle = Level == 3 && Stage == 2 && GeneratorsOn == 0;
	if (bPlaying && (bHunted || bTrickle) && Now >= NextReinforceTime && Now >= LureUntil)
	{
		int32 Horde = 0;
		for (const ADecoyZombie* Zombie : Zombies)
		{
			Horde += IsValid(Zombie) && !Zombie->IsDead() && (Zombie->GetStage() >= 3 || Stage < 3) ? 1 : 0;
		}
		if (Horde < (bTrickle ? 4 : MaxActiveZombies))
		{
			TArray<AActor*> Points;
			UGameplayStatics::GetAllActorsWithTag(this, FName("Z4"), Points);
			if (Points.Num() > 0)
			{
				// of two places, the one further from the player, so that nobody appears in plain view
				const AActor* Point = Points[FMath::RandRange(0, Points.Num() - 1)];
				const AActor* Other = Points[FMath::RandRange(0, Points.Num() - 1)];
				if (FVector::DistSquared2D(Other->GetActorLocation(), Pawn->GetActorLocation()) > FVector::DistSquared2D(Point->GetActorLocation(), Pawn->GetActorLocation()))
				{
					Point = Other;
				}
				if (ADecoyZombie* Zombie = SpawnZombie(Point->GetActorLocation(), Point->GetActorRotation().Yaw, FMath::Min(Stage, 3)))
				{
					UE_LOG(LogDecoyHorde, Log, TEXT("ROUND reinforcement %s"), *Zombie->GetName());
					if (const AActor* Gate = Marker(FName("GateHold")))
					{
						Zombie->SetHome(bTrickle ? Pawn->GetActorLocation() : Gate->GetActorLocation());
					}
				}
			}
			NextReinforceTime = Now + (bTrickle ? 6.0 : ReinforceDelay * ReinforceScale);
		}
	}

	// at most six think at once: first the ones on the player, then the horde at the gate, then the nearest
	TArray<TPair<float, ADecoyZombie*>> Order;
	for (ADecoyZombie* Zombie : Zombies)
	{
		if (!IsValid(Zombie) || Zombie->IsDead())
		{
			continue;
		}
		float Score = Pawn ? FVector::Dist2D(Pawn->GetActorLocation(), Zombie->GetActorLocation()) : 0.0f;
		const bool bReached = Zombie->GetStage() <= Stage || Score < 1500.0f;
		if (!bPlaying || !bReached)
		{
			Zombie->SetActive(false);
			continue;
		}
		if (Zombie->IsOnPlayer())
		{
			Score -= 100000.0f;
		}
		else if (Score < 1000.0f)
		{
			// one that is close to the player always thinks, whatever the horde does
			Score -= 75000.0f;
		}
		else if (Stage >= 3 && Zombie->GetStage() == 3)
		{
			Score -= 50000.0f;
		}
		Order.Emplace(Score, Zombie);
	}
	Order.Sort([](const TPair<float, ADecoyZombie*>& A, const TPair<float, ADecoyZombie*>& B) { return A.Key < B.Key; });
	for (int32 i = 0; i < Order.Num(); ++i)
	{
		Order[i].Value->SetActive(i < MaxActiveZombies);
	}
}

void ADecoyRound::TickHeartbeat(float DeltaSeconds)
{
	const ADecoyPlayerCharacter* Pawn = Player();
	float Nearest = 1e6f;
	if (Pawn && Phase == EDecoyPhase::Playing)
	{
		for (const ADecoyZombie* Zombie : Zombies)
		{
			if (IsValid(Zombie) && !Zombie->IsDead())
			{
				Nearest = FMath::Min(Nearest, static_cast<float>(FVector::Dist(Pawn->GetActorLocation(), Zombie->GetActorLocation())));
			}
		}
	}

	if (!Heartbeat)
	{
		if (USoundBase* Sound = UDecoyAssets::Sound(this, TEXT("S_HeartbeatLoop")))
		{
			Heartbeat = UGameplayStatics::SpawnSound2D(this, Sound, 0.01f);
		}
	}
	if (Heartbeat)
	{
		const float Fear = FMath::GetMappedRangeValueClamped(FVector2f(1100.0f, 250.0f), FVector2f(0.0f, 1.0f), Nearest);
		Heartbeat->SetVolumeMultiplier(FMath::Max(Fear * 1.3f, 0.001f));
		Heartbeat->SetPitchMultiplier(0.95f + 0.35f * Fear);
	}
}

void ADecoyRound::TickLightning()
{
	if (!Moon)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now >= NextFlash)
	{
		NextFlash = Now + FMath::FRandRange(22.0f, 48.0f);
		FlashStart = Now;
		ThunderAt = Now + FMath::FRandRange(0.8f, 2.6f);
	}
	// two strokes within half a second
	const float T = Now - FlashStart;
	const float Flash = T < 0.6f ? FMath::Max(FMath::Exp(-T * 14.0f), T > 0.18f ? 0.7f * FMath::Exp(-(T - 0.18f) * 9.0f) : 0.0f) : 0.0f;
	const float Wanted = MoonIntensity * (1.0f + 9.0f * Flash);
	if (!FMath::IsNearlyEqual(Moon->Intensity, Wanted, 0.0001f))
	{
		Moon->SetIntensity(Wanted);
	}
	if (ThunderAt > 0.0 && Now >= ThunderAt)
	{
		ThunderAt = 0.0;
		UDecoyAssets::Play2D(this, TEXT("S_Thunder"), 2, FMath::FRandRange(0.45f, 0.8f));
	}
}

void ADecoyRound::TickTitleCamera()
{
	// the title shot drifts slowly forward
	if (TitleCamera && (Phase == EDecoyPhase::Title || Phase == EDecoyPhase::HowToPlay))
	{
		const float T = GetWorld()->GetTimeSeconds();
		const FVector Side = TitleCamera->GetActorRightVector();
		TitleCamera->SetActorLocation(TitleCamera->GetActorLocation() + Side * FMath::Cos(T * 0.15f) * 4.0f * GetWorld()->GetDeltaSeconds());
	}
}

void ADecoyRound::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// draw the same number of pixels on a big screen as at 1080p; the last step up to the screen is a plain upscale
	FVector2D Screen = FVector2D::ZeroVector;
	if (GetWorld()->GetGameViewport())
	{
		GetWorld()->GetGameViewport()->GetViewportSize(Screen);
	}
	if (Screen.X > 100.0 && !FMath::IsNearlyEqual(Screen.X, LastScreenWidth))
	{
		LastScreenWidth = Screen.X;
		if (IConsoleVariable* Percentage = IConsoleManager::Get().FindConsoleVariable(TEXT("r.SecondaryScreenPercentage.GameViewport")))
		{
			Percentage->Set(static_cast<float>(FMath::Clamp(100.0 * 1920.0 / Screen.X, 40.0, 100.0)), ECVF_SetByCode);
			UE_LOG(LogDecoyHorde, Log, TEXT("ROUND screen %.0f x %.0f, drawn at %.0f %%"), Screen.X, Screen.Y, Percentage->GetFloat());
		}
	}

	TickTitleCamera();
	TickHeartbeat(DeltaSeconds);
	TickLightning();

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now >= NextDirectorTime)
	{
		NextDirectorTime = Now + 0.25;
		TickDirector();
	}

	if (Phase != EDecoyPhase::Playing)
	{
		return;
	}

	const float Before = TimeLeft;
	TimeLeft = FMath::Max(0.0f, TimeLeft - DeltaSeconds);
	if (TimeLeft < 15.0f && FMath::FloorToInt(Before) != FMath::FloorToInt(TimeLeft))
	{
		UDecoyAssets::Play2D(this, TEXT("S_Tick"), 0, 0.5f);
	}
	if (TimeLeft <= 0.0f)
	{
		EndRound(false, TEXT("Out of time"));
		return;
	}

	if (const ADecoyPlayerCharacter* Pawn = Player())
	{
		const FVector Location = Pawn->GetActorLocation();
		if (InMarker(FName("Exit"), Location))
		{
			EndRound(true, Level == 3 ? TEXT("The camp is behind you. Nobody follows") : Level == 2 ? TEXT("The yard is behind you") : TEXT("You slipped through the gate"));
			return;
		}
		const AActor* Street = Marker(FName("StageStreet"));
		const AActor* Gate = Marker(FName("StageGate"));
		if (Stage < 2 && Street && Location.X > Street->GetActorLocation().X)
		{
			SetStage(2);
		}
		if (IsYard())
		{
			if (Stage == 3 && GetGateProgress() >= 1.0f)
			{
				SetStage(4);
			}
			return;
		}
		if (Stage < 3 && Gate && Location.X > Gate->GetActorLocation().X)
		{
			SetStage(3);
		}
	}
}

FText ADecoyRound::GetObjective() const
{
	if (Level == 3)
	{
		switch (Stage)
		{
		case 1:  return LOCTEXT("Camp1", "Get through the quarantine camp");
		case 2:  return GeneratorsOn > 0 ? LOCTEXT("Camp2b", "One generator runs. Find the second one") : LOCTEXT("Camp2", "The last gate needs two generators. Start both");
		case 3:  return LOCTEXT("Camp3", "Stay alive until the gate is open");
		default: return LOCTEXT("Camp4", "The gate is open. Run");
		}
	}
	if (IsYard())
	{
		switch (Stage)
		{
		case 1:  return LOCTEXT("Yard1", "Get into the freight yard");
		case 2:  return LOCTEXT("Yard2", "The far gate has no power. Find the generator");
		case 3:  return LOCTEXT("Yard3", "Hold on until the gate is open");
		default: return LOCTEXT("Yard4", "The gate is open. Get out");
		}
	}
	bool bShotgun = false;
	for (TActorIterator<ADecoyPickup> It(GetWorld()); It; ++It)
	{
		bShotgun |= It->Kind == EDecoyPickup::Weapon && It->ActorHasTag(FName("Shotgun"));
	}
	switch (Stage)
	{
	case 1:  return LOCTEXT("Obj1", "Get out of the building");
	case 2:  return bShotgun ? LOCTEXT("Obj2", "Move up the street. Find the shotgun in the shop") : LOCTEXT("Obj2b", "Move on up the street to the gate");
	case 3:  return LOCTEXT("Obj3", "The horde blocks the gate. Draw them away");
	default: return LOCTEXT("Obj4", "They took the bait. Reach the gate");
	}
}

FText ADecoyRound::GetHint() const
{
	if (Level == 3)
	{
		switch (Stage)
		{
		case 1:  return LOCTEXT("CampHint1", "You have the Storm machine gun, key 4. It shoots through them. They are faster and stronger here.");
		case 2:  return GeneratorsOn > 0 ? LOCTEXT("CampHint2b", "The whole camp is awake now. Keep moving.") : LOCTEXT("CampHint2", "The big ones take a lot of bullets. Aim for the head.");
		case 3:  return LOCTEXT("CampHint3", "Keep moving around the tents. Shoot the red barrels when they are close.");
		default: return LOCTEXT("CampHint4", "Do not stop to fight.");
		}
	}
	if (IsYard())
	{
		switch (Stage)
		{
		case 1:  return LOCTEXT("YardHint1", "You have the automatic rifle, key 3. More rounds beside the entrance. Red barrels explode when you shoot them.");
		case 2:  return LOCTEXT("YardHint2", "The generator is loud. Look for ammunition and a way out before you press E.");
		case 3:  return LOCTEXT("YardHint3", "They all hear it. Keep moving between the containers.");
		default: return LOCTEXT("YardHint4", "Do not stop to fight.");
		}
	}
	switch (Stage)
	{
	case 1:  return LOCTEXT("Hint1", "One of them is outside. A head shot kills at once. Every shot is heard.");
	case 2:  return LOCTEXT("Hint2", "They hear you run. Crouch to stay quiet and hard to see. Press E at a parked car to set off its alarm.");
	case 3:  return LOCTEXT("Hint3", "Too many to shoot. Go deep into the side alley and fire one shot.");
	default: return LOCTEXT("Hint4", "Leave the alley the way you came in. Run.");
	}
}

#undef LOCTEXT_NAMESPACE
