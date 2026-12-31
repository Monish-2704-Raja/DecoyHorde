// Decoy: Horde Protocol

#include "DecoyGun.h"
#include "DecoyHorde.h"
#include "DecoyNoise.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

void ADecoyGun::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ReloadTimer);
	Super::EndPlay(EndPlayReason);
}

void ADecoyGun::Fire()
{
	if (bReloading)
	{
		return;
	}

	// pulling the trigger on an empty magazine reloads instead of shooting
	if (CurrentBullets <= 0)
	{
		Reload();
		return;
	}

	Super::Fire();
}

void ADecoyGun::FireProjectile(const FVector& TargetLocation)
{
	// shoot from the eyes so that bullets land on the crosshair
	FVector Start;
	FRotator ViewRotation;
	if (AController* Shooter = PawnOwner->GetController())
	{
		Shooter->GetPlayerViewPoint(Start, ViewRotation);
	}
	else
	{
		PawnOwner->GetActorEyesViewPoint(Start, ViewRotation);
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(DecoyGunTrace), true, this);
	Params.AddIgnoredActor(PawnOwner);
	Params.bReturnPhysicalMaterial = true;

	for (int32 Pellet = 0; Pellet < PelletsPerShot; ++Pellet)
	{
		const FVector Direction = FMath::VRandCone(ViewRotation.Vector(), FMath::DegreesToRadians(SpreadHalfAngle));

		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Direction * Range, ECC_Visibility, Params))
		{
			UE_LOG(LogDecoyHorde, Log, TEXT("Shot hit %s bone %s"), *GetNameSafe(Hit.GetActor()), *Hit.BoneName.ToString());

			if (Hit.GetActor())
			{
				UGameplayStatics::ApplyPointDamage(Hit.GetActor(), Damage, Direction, Hit, PawnOwner->GetController(), this, UDamageType::StaticClass());
			}
		}
	}

	// after the hit, so that a wounded zombie also turns to where the shot came from
	DecoyNoise::Report(GetWorld(), PawnOwner->GetActorLocation(), ShotNoiseRange, EDecoyNoise::Gunshot);

	--CurrentBullets;

	WeaponOwner->PlayFiringMontage(FiringMontage);
	WeaponOwner->AddWeaponRecoil(FiringRecoil);
	WeaponOwner->UpdateWeaponHUD(CurrentBullets, MagazineSize);
}

void ADecoyGun::Reload()
{
	if (bReloading || SpareRounds <= 0 || CurrentBullets >= MagazineSize)
	{
		return;
	}

	bReloading = true;
	GetWorldTimerManager().SetTimer(ReloadTimer, this, &ADecoyGun::FinishReload, FMath::Max(ReloadTime, 0.01f), false);
}

void ADecoyGun::FinishReload()
{
	bReloading = false;

	const int32 Loaded = FMath::Min(MagazineSize - CurrentBullets, SpareRounds);
	CurrentBullets += Loaded;
	SpareRounds -= Loaded;

	WeaponOwner->UpdateWeaponHUD(CurrentBullets, MagazineSize);
}
