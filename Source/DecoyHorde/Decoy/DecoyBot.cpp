// Decoy: Horde Protocol

#include "DecoyBot.h"
#include "DecoyCheck.h"
#include "DecoyInteract.h"
#include "DecoyGun.h"
#include "DecoyHorde.h"
#include "DecoyPlayerCharacter.h"
#include "DecoyProps.h"
#include "DecoyRound.h"
#include "DecoyZombie.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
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
	SnapTime = FPlatformTime::Seconds();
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

	// standing still to fight is not being stuck
	if (Now - LastGoTime > 0.3)
	{
		StuckTime = Now;
	}
	LastGoTime = Now;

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
			FHitResult Ahead;
			FCollisionQueryParams Query(FName("BotStuck"), false, Pawn);
			const FVector Way = ((Path.Num() > 1 ? Path[1] : Goal) - At).GetSafeNormal2D() * 60.0;
			if (GetWorld()->SweepSingleByChannel(Ahead, At + FVector(0.0, 0.0, 5.0), At + Way + FVector(0.0, 0.0, 5.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.0f, 90.0f), Query))
			{
				UE_LOG(LogDecoyHorde, Warning, TEXT("BOT blocked by %s at %s"), *GetNameSafe(Ahead.GetActor()), *Ahead.ImpactPoint.ToCompactString());
			}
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
	// -DecoyHuman: an ordinary player, who aims at the body and takes a moment over it
	static const bool bHuman = FParse::Param(FCommandLine::Get(), TEXT("DecoyHuman"));
	const FVector Head = Best->GetMesh()->GetBoneLocation(bHuman ? FName("spine_04") : FName("head")) + FVector(0.0, 0.0, 4.0);
	LookAt(Head, DeltaSeconds, bHuman ? 5.0f : 11.0f);

	const double Now = GetWorld()->GetTimeSeconds();
	const float Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(View.Vector() | (Head - Eye).GetSafeNormal(), -1.0, 1.0)));
	if (Now >= NextClickTime && Off < FMath::RadiansToDegrees(FMath::Atan((bHuman ? 24.0f : 9.0f) / BestDistance)))
	{
		const ADecoyGun* Gun = Cast<ADecoyGun>(Player->GetCurrentWeapon());
		const bool bAuto = Gun && (Gun->GetDisplayName().Contains(TEXT("Rifle")) || Gun->GetDisplayName().Contains(TEXT("Storm")));
		NextClickTime = Now + (bAuto ? 0.18 : 0.55);
		Tap(EKeys::LeftMouseButton);
	}
	return true;
}

void UDecoyBot::FindSolids()
{
	const TCHAR* Names[] = { TEXT("SM_Barrier"), TEXT("SM_Barricade"), TEXT("SM_Sandbags"), TEXT("SM_Dumpster"), TEXT("SM_Barrel"), TEXT("SM_BarrelOpen"), TEXT("SM_BarrelRed"), TEXT("SM_Bollard"), TEXT("SM_Hydrant"),
		TEXT("SM_Bin"), TEXT("SM_Crate"), TEXT("SM_Generator"), TEXT("SM_LampPost"), TEXT("SM_LightMast"), TEXT("SM_ContainerRed"), TEXT("SM_ContainerBlue"), TEXT("SM_ContainerGreen"), TEXT("SM_ContainerRust"), TEXT("SM_YardWall") };
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (const ADecoyCar* Car = Cast<ADecoyCar>(*It))
		{
			// the floor pan between the wheels
			Solids.Add({ Car->GetName(), *It, FTransform(Car->GetActorRotation(), Car->GetActorLocation()), FVector(165.0, 60.0, 0.0), 100.0f });
			continue;
		}
		const UStaticMeshComponent* Mesh = It->FindComponentByClass<UStaticMeshComponent>();
		if (!Mesh || !Mesh->GetStaticMesh() || It->GetActorUpVector().Z < 0.9)
		{
			continue;
		}
		const FString Name = Mesh->GetStaticMesh()->GetName();
		for (const TCHAR* Known : Names)
		{
			if (Name == Known)
			{
				// a generator's cable lies on the floor and may be stepped over
				const FBox Box = Name == TEXT("SM_Generator") ? FBox(FVector(-116.0, -54.0, 0.0), FVector(116.0, 54.0, 146.0)) : Mesh->GetStaticMesh()->GetBoundingBox();
				const FVector Scale = Mesh->GetComponentScale();
				const bool bPost = Name == TEXT("SM_LampPost") || Name == TEXT("SM_LightMast");
				const FVector Centre = bPost ? Mesh->GetComponentLocation() : Mesh->GetComponentTransform().TransformPosition(Box.GetCenter());
				const FVector Half = bPost ? FVector(12.0, 12.0, 0.0) : Box.GetExtent() * Scale * 0.6;
				Solids.Add({ It->GetName() + TEXT(" ") + Name, *It, FTransform(Mesh->GetComponentRotation(), Centre), FVector(Half.X, Half.Y, 0.0), bPost ? 400.0f : static_cast<float>(Mesh->GetComponentTransform().TransformPosition(Box.Max).Z) });
			}
		}
	}
	UE_LOG(LogDecoyHorde, Log, TEXT("BOT watches %d solid things"), Solids.Num());
}

void UDecoyBot::WatchSolids()
{
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		const ADecoyZombie* Zombie = Cast<ADecoyZombie>(*It);
		if (Zombie && Zombie->IsDead())
		{
			continue;
		}
		const FVector At = It->GetActorLocation();
		const double Feet = At.Z - It->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		for (const FSolid& Solid : Solids)
		{
			// a barrel that blew up is gone
			if (!Solid.Actor.IsValid() || Solid.Actor->IsHidden())
			{
				continue;
			}
			const FVector Local = Solid.Frame.InverseTransformPositionNoScale(At);
			if (FMath::Abs(Local.X) < Solid.Half.X && FMath::Abs(Local.Y) < Solid.Half.Y && Feet < Solid.Top - 20.0f && At.Z + 90.0 > Solid.Frame.GetLocation().Z - 60.0)
			{
				const FString Key = It->GetName() + TEXT(" in ") + Solid.Name;
				if (!Inside.Contains(Key))
				{
					Inside.Add(Key);
					UE_LOG(LogDecoyHorde, Error, TEXT("BOT INSIDE: %s at %s, solid at %s, half %s, local %s"), *Key, *At.ToCompactString(), *Solid.Frame.GetLocation().ToCompactString(), *Solid.Half.ToCompactString(), *Local.ToCompactString());
				}
			}
		}
	}
}

void UDecoyBot::PlayPush(ADecoyPlayerCharacter& Player)
{
	const double Now = GetWorld()->GetTimeSeconds();
	// nobody else, no clock and no way out
	for (TActorIterator<ADecoyZombie> It(GetWorld()); It; ++It)
	{
		It->Destroy();
	}
	for (TActorIterator<ADecoyRound> It(GetWorld()); It; ++It)
	{
		It->SetTimeLeft(170.0f);
	}
	if (PushIndex < 0)
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(FName("Exit")))
			{
				It->Destroy();
			}
		}
		UGameplayStatics::SetGlobalTimeDilation(this, 3.0f);
		Hold(EKeys::LeftShift, true);
	}
	if (PushIndex >= 0 && Now - PushStart < 0.6)
	{
		Player.AddMovementInput(PushWay, 1.0f);
		return;
	}
	while (++PushIndex < Solids.Num() * 8)
	{
		const FSolid& Solid = Solids[PushIndex / 8];
		const FVector Way = Solid.Frame.GetRotation().RotateVector(FRotator(0.0, PushIndex % 8 * 45.0 + 7.0, 0.0).Vector()).GetSafeNormal2D();
		const FVector Local = Solid.Frame.InverseTransformVectorNoScale(Way);
		const double Reach = FMath::Abs(Local.X) * Solid.Half.X / 0.6 + FMath::Abs(Local.Y) * Solid.Half.Y / 0.6 + 120.0;
		FVector From = Solid.Frame.GetLocation() - Way * Reach;
		FHitResult Floor;
		if (!GetWorld()->LineTraceSingleByChannel(Floor, FVector(From.X, From.Y, 190.0), FVector(From.X, From.Y, -50.0), ECC_Pawn) || Floor.ImpactPoint.Z > 40.0)
		{
			continue;
		}
		From.Z = Floor.ImpactPoint.Z + 99.0;
		if (GetWorld()->OverlapBlockingTestByChannel(From, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.0f, 95.0f), FCollisionQueryParams(FName("BotPush"), false, &Player)))
		{
			continue;
		}
		Player.SetActorLocation(From, false, nullptr, ETeleportType::TeleportPhysics);
		PushWay = Way;
		PushStart = Now;
		++PushRuns;
		return;
	}
	UE_LOG(LogDecoyHorde, Log, TEXT("BOT PUSH %s: ran %d times at %d solid things, got inside %d"), Inside.Num() ? TEXT("FAILED") : TEXT("CLEAN"), PushRuns, Solids.Num(), Inside.Num());
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}

void UDecoyBot::PlayYard(ADecoyRound& Round, ADecoyPlayerCharacter& Player, float DeltaSeconds)
{
	const double T = GetWorld()->GetTimeSeconds() - StepStart;
	FVector Goal;
	switch (Step)
	{
	case 0:
		// the rifle on the crate beside the entrance
		if (T > 2.0 && !Fight(500.0f, DeltaSeconds) && (!MarkerAt(TEXT("RifleSpot"), Goal) || GoTo(Goal, false, DeltaSeconds)))
		{
			Tap(Round.GetLevel() == 3 ? EKeys::Four : EKeys::Three);
			NextStep();
		}
		break;
	case 1:
		if (!Fight(800.0f, DeltaSeconds) && MarkerAt(TEXT("StageStreet"), Goal) && GoTo(Goal + FVector(150.0, 0.0, 0.0), false, DeltaSeconds))
		{
			NextStep();
		}
		break;
	case 2:
		if (!Fight(900.0f, DeltaSeconds) && MarkerAt(Round.GetGeneratorsOn() > 0 ? TEXT("GenSpot2") : TEXT("GenSpot"), Goal) && GoTo(Goal, false, DeltaSeconds))
		{
			NextStep();
		}
		break;
	case 3:
		if (Fight(450.0f, DeltaSeconds))
		{
			break;
		}
		for (TActorIterator<ADecoyGenerator> It(GetWorld()); It; ++It)
		{
			if (It->CanUse() && FVector::Dist2D(It->GetActorLocation(), Player.GetActorLocation()) < 500.0)
			LookAt(It->GetComponentsBoundingBox().GetCenter(), DeltaSeconds, 9.0f);
		}
		if (T > 0.9 && NextClickTime < GetWorld()->GetTimeSeconds())
		{
			NextClickTime = GetWorld()->GetTimeSeconds() + 1.0;
			Snap(TEXT("Generator"));
			Tap(EKeys::E);
		}
		if (Round.GetStage() < 3 && Round.GetGeneratorsOn() > GeneratorsSeen)
		{
			// one more to go
			GeneratorsSeen = Round.GetGeneratorsOn();
			Step = 2;
			StepStart = GetWorld()->GetTimeSeconds();
			break;
		}
		if (Round.GetStage() >= 3)
		{
			UE_LOG(LogDecoyHorde, Log, TEXT("BOT after pressing E: holds %s"), Cast<ADecoyGun>(Player.GetCurrentWeapon()) ? *Cast<ADecoyGun>(Player.GetCurrentWeapon())->GetDisplayName() : TEXT("nothing"));
			NextStep();
		}
		break;
	case 4:
		// stands its ground until the gate is open
		Fight(1500.0f, DeltaSeconds);
		if (Round.GetStage() >= 4)
		{
			NextStep();
		}
		break;
	default:
		if (!Fight(260.0f, DeltaSeconds) && MarkerAt(TEXT("Exit"), Goal))
		{
			GoTo(Goal, true, DeltaSeconds);
		}
		break;
	}
}

void UDecoyBot::PlayInteract(ADecoyPlayerCharacter& Player, float DeltaSeconds)
{
	const double T = GetWorld()->GetTimeSeconds() - StepStart;
	auto Put = [&](const FVector& Where)
	{
		Player.SetActorLocation(Where, false, nullptr, ETeleportType::TeleportPhysics);
	};
	auto SnapAt = [&](double Time, const TCHAR* Name, int32 Order)
	{
		if (T >= Time && Burst == Order)
		{
			++Burst;
			Snap(Name);
		}
	};
	auto Next = [&]()
	{
		Burst = 0;
		bClicked = false;
		NextStep();
	};
	auto Report = [&](const TCHAR* What)
	{
		const ADecoyGun* Gun = Cast<ADecoyGun>(Player.GetCurrentWeapon());
		UE_LOG(LogDecoyHorde, Log, TEXT("BOT %s: holds %s %d+%d, health %.0f, waiting ammo %d %d %d"), What, Gun ? *Gun->GetDisplayName() : TEXT("nothing"),
			Gun ? Gun->GetRoundsInMagazine() : -1, Gun ? Gun->GetSpareRounds() : -1, Player.GetHealth(), Player.GetPending(1), Player.GetPending(2), Player.GetPending(3));
	};

	if (Step >= 3)
	{
		// nobody disturbs the check of the guns
		for (TActorIterator<ADecoyZombie> It(GetWorld()); It; ++It)
		{
			It->Destroy();
		}
	}

	switch (Step)
	{
	case 0:
		if (T > 2.0)
		{
			Next();
		}
		break;

	case 1:
		// beside the first car, on the side towards the middle of the street
		if (TActorIterator<ADecoyCar> Car(GetWorld()); Car)
		{
			if (!bClicked)
			{
				bClicked = true;
				const FVector At = Car->GetActorLocation();
				Put(FVector(At.X + 40.0, At.Y - 185.0 * FMath::Sign(At.Y), 120.0));
			}
			LookAt(Car->GetActorLocation() + FVector(0.0, 0.0, 70.0), DeltaSeconds, 14.0f);
			SnapAt(0.9, TEXT("CarPrompt"), 0);
			if (T > 1.1 && Burst == 1)
			{
				++Burst;
				UE_LOG(LogDecoyHorde, Log, TEXT("BOT prompt: %s"), Player.GetFocus() ? *Player.GetFocus()->GetPrompt() : TEXT("none"));
				Tap(EKeys::E);
			}
			SnapAt(1.9, TEXT("CarAlarm"), 2);
			if (T > 2.4)
			{
				Next();
			}
		}
		else
		{
			Next();
		}
		break;

	case 2:
	{
		const TActorIterator<ADecoyBarrel> Barrel(GetWorld());
		if (Barrel && !bClicked)
		{
			if (Burst == 0)
			{
				++Burst;
				Put(Barrel->GetActorLocation() + FVector(-620.0, 60.0 * -FMath::Sign(Barrel->GetActorLocation().Y), 110.0));
			}
			LookAt(Barrel->GetActorLocation() + FVector(0.0, 0.0, 45.0), DeltaSeconds, 14.0f);
			if (T > 1.0)
			{
				bClicked = true;
				Burst = 10;
				StepStart = GetWorld()->GetTimeSeconds();
				Tap(EKeys::LeftMouseButton);
			}
		}
		else if (bClicked)
		{
			SnapAt(0.1, TEXT("Blast0"), 10);
			SnapAt(0.3, TEXT("Blast1"), 11);
			SnapAt(0.9, TEXT("Blast2"), 12);
			if (T > 2.0)
			{
				Next();
			}
		}
		else
		{
			Next();
		}
		break;
	}

	case 3:
	{
		// walks over every pickup that is left
		const TActorIterator<ADecoyPickup> Thing(GetWorld());
		if (!Thing || T > 14.0)
		{
			Report(TEXT("pickups done"));
			Next();
		}
		else if (GetWorld()->GetTimeSeconds() > NextClickTime)
		{
			NextClickTime = GetWorld()->GetTimeSeconds() + 0.45;
			for (TActorIterator<ADecoyPickup> It(GetWorld()); It; ++It)
			{
				// a health kit stays when the player is not hurt
				if (It->Kind != EDecoyPickup::Health)
				{
					Put(It->GetActorLocation() + FVector(0.0, 0.0, 70.0));
					break;
				}
			}
			SnapAt(1.0, TEXT("Pickup"), 0);
		}
		break;
	}

	case 4:
	case 5:
	case 6:
	{
		const ADecoyRound* Where = ADecoyRound::Get(this);
		const bool bLast = Where && Where->GetLevel() == 3;
		const FKey Number[] = { EKeys::One, EKeys::Two, bLast ? EKeys::Four : EKeys::Three };
		const TCHAR* Names[] = { TEXT("Gun1"), TEXT("Gun2"), bLast ? TEXT("Gun4") : TEXT("Gun3") };
		const int32 Gun = Step - 4;
		if (Burst == 0)
		{
			++Burst;
			if (FVector Goal; MarkerAt(TEXT("StageStreet"), Goal))
			{
				Put(FVector(Goal.X, 0.0, 120.0));
			}
			Cast<APlayerController>(GetOwner())->SetControlRotation(FRotator(0.0, 0.0, 0.0));
			Tap(Number[Gun]);
		}
		SnapAt(0.8, Names[Gun], 1);
		if (T > 1.0 && Burst == 2)
		{
			++Burst;
			Report(Names[Gun]);
			Hold(EKeys::LeftMouseButton, true);
		}
		SnapAt(1.13, *FString::Printf(TEXT("%sFire"), Names[Gun]), 3);
		if (T > 2.0 && Burst == 4)
		{
			++Burst;
			Hold(EKeys::LeftMouseButton, false);
			Report(TEXT("after one second of fire"));
			Tap(EKeys::R);
		}
		SnapAt(2.7, *FString::Printf(TEXT("%sReload"), Names[Gun]), 5);
		if (T > 5.8)
		{
			Report(TEXT("after the reload"));
			Next();
		}
		break;
	}

	case 7:
		// the wheel goes to the next gun
		Tap(EKeys::MouseScrollDown);
		Report(TEXT("after the wheel"));
		Next();
		break;

	default:
		if (T > 0.5)
		{
			Report(TEXT("interact finished"));
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
		break;
	}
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
			Tap(EKeys::Two);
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
		if (Real - SnapTime > 0.6)
		{
			// a picture stops the game for a moment, which says nothing about playing
			Frames.Add(Real - LastFrame);
		}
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
	if (Plan == TEXT("collide"))
	{
		// wait for the navigation mesh and everything that is spawned at the start
		if (GetWorld()->GetTimeSeconds() > 2.0 && Step == 0)
		{
			NextStep();
			if (ACharacter* Body = Cast<ACharacter>(PC->GetPawn()))
			{
				DecoyCheck::Run(Body, true);
				DecoyCheck::Run(Body, false);
			}
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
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

	case EDecoyPhase::Cleared:
		for (TPair<FKey, bool>& Pair : Keys)
		{
			Hold(Pair.Key, false);
		}
		if (PhaseTime > 3.0 && NextShotTime == 0.0)
		{
			NextShotTime = 1.0;
			Snap(TEXT("Cleared"));
		}
		if (PhaseTime > 3.8)
		{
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
		if (Plan != TEXT("push") && Plan != TEXT("death") && Plan != TEXT("action") && Plan != TEXT("interact") && GetWorld()->GetTimeSeconds() > NextShotTime)
		{
			NextShotTime = GetWorld()->GetTimeSeconds() + (Plan == TEXT("timeout") ? 40.0 : 5.0);
			Snap(FString::Printf(TEXT("Stage%d_%03d"), LastStage, FMath::RoundToInt(Round->GetTimeLeft())));
		}
		if (Solids.Num() == 0)
		{
			FindSolids();
		}
		WatchSolids();
		if (Plan == TEXT("push"))
		{
			PlayPush(*Player);
		}
		else if (Plan == TEXT("action"))
		{
			PlayAction(*Player, DeltaSeconds);
		}
		else if (Plan == TEXT("interact"))
		{
			PlayInteract(*Player, DeltaSeconds);
		}
		else if (Plan == TEXT("win") && Round->IsYard())
		{
			PlayYard(*Round, *Player, DeltaSeconds);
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
