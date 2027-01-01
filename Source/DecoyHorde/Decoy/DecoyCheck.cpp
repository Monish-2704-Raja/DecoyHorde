// Decoy: Horde Protocol

#include "DecoyCheck.h"
#include "DecoyHorde.h"
#include "DecoyFx.h"
#include "DecoyProps.h"
#include "DecoyInteract.h"
#include "ShooterWeapon.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformTime.h"

int32 DecoyCheck::Run(ACharacter* Body, bool bJump)
{
	UWorld* World = Body->GetWorld();
	const double Began = FPlatformTime::Seconds();
	const float Radius = Body->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float Half = Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const UCharacterMovementComponent* Move = Body->GetCharacterMovement();
	const float JumpHeight = FMath::Square(Move->JumpZVelocity) / (2.0f * FMath::Abs(Move->GetGravityZ()));
	const float Climb = bJump ? JumpHeight + 10.0f : Move->MaxStepHeight;
	constexpr float Cell = 20.0f;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(DecoyCheck), false);
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		Params.AddIgnoredActor(*It);
	}
	const FCollisionResponseParams Response(Body->GetCapsuleComponent()->GetCollisionResponseToChannels());
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Radius - 1.0f, Half - 1.0f);
	auto Sweep = [&](FHitResult& Hit, const FVector& From, const FVector& To)
	{
		return World->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Pawn, Shape, Params, Response);
	};

	const FVector Origin = Body->GetActorLocation();
	auto KeyOf = [&](int32 X, int32 Y, double Z) { return FIntVector(X, Y, static_cast<int32>(FMath::RoundToInt(Z / 40.0))); };
	TMap<FIntVector, FVector> Seen;
	TMap<FIntVector, FIntVector> From;
	bool bTold = false;
	TArray<FIntVector> Queue;
	FHitResult Hit;
	FVector Start = Origin;
	if (Sweep(Hit, Origin, Origin - FVector(0, 0, 300)) && !Hit.bStartPenetrating)
	{
		Start = Hit.Location + FVector(0, 0, 1.5);
	}
	Queue.Add(KeyOf(0, 0, Start.Z));
	Seen.Add(Queue[0], Start);

	TMap<FString, int32> Holes;
	FBox Extent(ForceInit);
	for (int32 Head = 0; Head < Queue.Num() && Head < 400000; ++Head)
	{
		const FIntVector Key = Queue[Head];
		const FVector At = Seen[Key];
		Extent += At;
		for (const FIntPoint Side : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
		{
			const FIntPoint Next(Key.X + Side.X, Key.Y + Side.Y);
			FVector To(Origin.X + Next.X * Cell, Origin.Y + Next.Y * Cell, At.Z);
			FVector Reached = To;
			if (Sweep(Hit, At, To))
			{
				// up, across, and down again
				const FVector Up = At + FVector(0, 0, Climb);
				const FVector Top = Sweep(Hit, At, Up) ? Hit.Location : Up;
				Reached = FVector(To.X, To.Y, Top.Z);
				if (Hit.bStartPenetrating || Sweep(Hit, Top, Reached))
				{
					continue;
				}
			}
			if (!Sweep(Hit, Reached, Reached - FVector(0, 0, 900)))
			{
				if (!bTold)
				{
					// how it got out, newest first
					bTold = true;
					double Last = 1.0e9;
					FIntVector Back = Key;
					for (int32 i = 0; i < 400 && From.Contains(Back); ++i, Back = From[Back])
					{
						if (FMath::Abs(Seen[Back].Z - Last) > 12.0)
						{
							Last = Seen[Back].Z;
							UE_LOG(LogDecoyHorde, Log, TEXT("CHECK climbs by way of %s"), *Seen[Back].ToCompactString());
						}
					}
				}
				Holes.FindOrAdd(FString::Printf(TEXT("%d,%d"), static_cast<int32>(FMath::RoundToInt(To.X / 200) * 200), static_cast<int32>(FMath::RoundToInt(To.Y / 200) * 200)))++;
				continue;
			}
			if (Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.5)
			{
				continue;
			}
			const FVector Stand = Hit.Location + FVector(0, 0, 1.5);
			const FIntVector New = KeyOf(Next.X, Next.Y, Stand.Z);
			if (!Seen.Contains(New))
			{
				Seen.Add(New, Stand);
				Queue.Add(New);
				From.Add(New, Key);
			}
		}
	}

	// from here on everything that can be seen stops a line, whether or not it stops a body
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (It->IsA<APawn>() || It->IsA<AShooterWeapon>() || It->IsA<ADecoyFire>() || It->IsA<ADecoyRain>() || It->IsA<ADecoyFx>() || It->IsA<ADecoyPickup>())
		{
			continue;
		}
		TInlineComponentArray<UStaticMeshComponent*> Meshes(*It);
		for (UStaticMeshComponent* Mesh : Meshes)
		{
			if (!Mesh->IsVisible() || Mesh->GetName() == TEXT("Cone"))
			{
				continue;
			}
			if (Mesh->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
			{
				Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
				Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			}
			Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		}
	}

	struct FFound { int32 Count = 0; FVector At = FVector::ZeroVector; float Height = 0.0f; };
	TMap<FString, FFound> Found;
	FCollisionQueryParams Lines = Params;
	Lines.bTraceComplex = true;
	const float Inner = Radius - 7.0f;
	for (const TPair<FIntVector, FVector>& Spot : Seen)
	{
		for (const float Height : { 50.0f, 75.0f, 100.0f, 130.0f, 160.0f })
		{
			const FVector Middle = Spot.Value + FVector(0, 0, Height - Half);
			for (const float Angle : { 0.0f, 45.0f, 90.0f, 135.0f, 180.0f, 225.0f, 270.0f, 315.0f })
			{
				const FVector Out = FRotator(0.0f, Angle, 0.0f).Vector() * Inner;
				if (World->LineTraceSingleByChannel(Hit, Middle - Out, Middle + Out, ECC_Visibility, Lines))
				{
					const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Hit.GetComponent());
					FFound& Entry = Found.FindOrAdd(FString::Printf(TEXT("%s (%s)"), *GetNameSafe(Hit.GetActor()), Mesh ? *GetNameSafe(Mesh->GetStaticMesh()) : *GetNameSafe(Hit.GetComponent())));
					if (Entry.Count++ == 0)
					{
						Entry.At = Hit.ImpactPoint;
						Entry.Height = Height;
					}
				}
			}
		}
	}

	const TCHAR* Kind = bJump ? TEXT("jump") : TEXT("walk");
	UE_LOG(LogDecoyHorde, Log, TEXT("CHECK %s: %d spots, body %.0f x %.0f, climb %.0f, reached X %.0f..%.0f Y %.0f..%.0f Z %.0f..%.0f, %.1f s"), Kind, Seen.Num(), Radius, Half, Climb,
		Extent.Min.X, Extent.Max.X, Extent.Min.Y, Extent.Max.Y, Extent.Min.Z, Extent.Max.Z, FPlatformTime::Seconds() - Began);
	Found.ValueSort([](const FFound& A, const FFound& B) { return A.Count > B.Count; });
	for (const TPair<FString, FFound>& Entry : Found)
	{
		UE_LOG(LogDecoyHorde, Log, TEXT("CHECK %s PASSED THROUGH %s, %d times, first at %s, %.0f cm up"), Kind, *Entry.Key, Entry.Value.Count, *Entry.Value.At.ToCompactString(), Entry.Value.Height);
	}
	for (const TPair<FString, int32>& Hole : Holes)
	{
		UE_LOG(LogDecoyHorde, Log, TEXT("CHECK %s NO FLOOR near %s, %d times"), Kind, *Hole.Key, Hole.Value);
	}
	UE_LOG(LogDecoyHorde, Log, TEXT("CHECK %s %s: %d parts passed through, %d holes"), Kind, Found.Num() + Holes.Num() ? TEXT("FAILED") : TEXT("CLEAN"), Found.Num(), Holes.Num());
	return Found.Num() + Holes.Num();
}
