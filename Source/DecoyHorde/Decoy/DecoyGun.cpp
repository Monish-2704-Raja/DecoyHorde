// Decoy: Horde Protocol

#include "DecoyGun.h"
#include "DecoyHorde.h"
#include "DecoyNoise.h"
#include "DecoyAssets.h"
#include "DecoyFx.h"
#include "DecoyPlayerCharacter.h"
#include "DecoyRound.h"
#include "DecoyZombie.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

void ADecoyGun::BeginPlay()
{
	Super::BeginPlay();

	if (UStaticMesh* Mesh = MeshName.IsEmpty() ? nullptr : UDecoyAssets::Mesh(this, MeshName))
	{
		StaticGun = NewObject<UStaticMeshComponent>(this);
		StaticGun->SetStaticMesh(Mesh);
		StaticGun->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		StaticGun->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
		StaticGun->bOnlyOwnerSee = true;
		StaticGun->SetCastShadow(false);
		StaticGun->SetupAttachment(GetFirstPersonMesh());
		StaticGun->RegisterComponent();
		StaticGun->SetRelativeTransform(MeshOffset);
		GetFirstPersonMesh()->SetHiddenInGame(true, false);
	}

	// the flash is drawn with the gun, so that it stays on the muzzle
	FlashCard = NewObject<UStaticMeshComponent>(this);
	FlashCard->SetStaticMesh(UDecoyAssets::Mesh(this, TEXT("SM_MuzzleFlash")));
	FlashCard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FlashCard->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	FlashCard->bOnlyOwnerSee = true;
	FlashCard->SetCastShadow(false);
	FlashCard->SetupAttachment(GunMesh());
	FlashCard->RegisterComponent();
	FlashCard->SetRelativeLocation(MuzzleOffsetLocal);
	FlashCard->SetVisibility(false);
}

USceneComponent* ADecoyGun::GunMesh() const
{
	return StaticGun ? static_cast<USceneComponent*>(StaticGun) : GetFirstPersonMesh();
}

void ADecoyGun::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Bloom = FMath::Max(0.0f, Bloom - DeltaSeconds * 5.0f);
	if (FlashLeft > 0.0f)
	{
		FlashLeft -= DeltaSeconds;
		if (FlashLeft <= 0.0f)
		{
			FlashCard->SetVisibility(false);
		}
	}
}

void ADecoyGun::ShowShot(const FVector& ViewDirection)
{
	FlashCard->SetVisibility(true);
	FlashCard->SetRelativeRotation(FRotator(FMath::FRandRange(0.0f, 360.0f), 0.0f, 0.0f));
	FlashCard->SetRelativeScale3D(FVector(FMath::FRandRange(0.8f, 1.2f) * (bHeavy ? 1.8f : 1.0f)));
	FlashLeft = 0.045f;

	if (ADecoyFx* Fx = ADecoyFx::Get(this))
	{
		const FTransform Gun = GunMesh()->GetComponentTransform();
		Fx->MuzzleFlash(Gun.TransformPosition(MuzzleOffsetLocal), ViewDirection, bHeavy);
		Fx->EjectShell(Gun.TransformPosition(EjectOffsetLocal), PawnOwner->GetActorRightVector(), PawnOwner->GetVelocity(), bHeavy);
	}
	UDecoyAssets::Play2D(this, FireSound, 0, 1.0f);
}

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
		UDecoyAssets::Play2D(this, TEXT("S_DryFire"), 0, 0.8f);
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

	ADecoyRound* Round = ADecoyRound::Get(this);
	const int32 KillsBefore = Round ? Round->GetKills() : 0;
	bool bAnyZombie = false;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(DecoyGunTrace), true, this);
	Params.AddIgnoredActor(PawnOwner);
	Params.bReturnPhysicalMaterial = true;

	for (int32 Pellet = 0; Pellet < PelletsPerShot; ++Pellet)
	{
		const FVector Direction = FMath::VRandCone(ViewRotation.Vector(), FMath::DegreesToRadians(SpreadHalfAngle + Bloom));

		// a strong bullet goes on through the first body, a little weaker
		FCollisionQueryParams Path = Params;
		float Force = Damage;
		for (int32 Body = 0; Body <= Pierce; ++Body)
		{
			FHitResult Hit;
			if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Direction * Range, ECC_Visibility, Path))
			{
				break;
			}
			UE_LOG(LogDecoyHorde, Log, TEXT("Shot hit %s bone %s"), *GetNameSafe(Hit.GetActor()), *Hit.BoneName.ToString());

			const ADecoyZombie* Zombie = Cast<ADecoyZombie>(Hit.GetActor());
			if (ADecoyFx* Fx = ADecoyFx::Get(this))
			{
				if (!Zombie)
				{
					Fx->BulletImpact(Hit, Direction);
				}
				else if (!Zombie->IsDead())
				{
					Fx->BloodHit(Hit, Direction, Zombie->IsHead(Hit.BoneName), PelletsPerShot > 1 ? 0.4f : 1.0f, !bAnyZombie);
				}
			}
			bAnyZombie |= Zombie != nullptr;
			if (Hit.GetActor())
			{
				UGameplayStatics::ApplyPointDamage(Hit.GetActor(), Force, Direction, Hit, PawnOwner->GetController(), this, UDamageType::StaticClass());
			}
			if (!Zombie)
			{
				break;
			}
			Path.AddIgnoredActor(Hit.GetActor());
			Force *= 0.75f;
		}
	}

	// after the hit, so that a wounded zombie also turns to where the shot came from
	DecoyNoise::Report(GetWorld(), PawnOwner->GetActorLocation(), ShotNoiseRange, EDecoyNoise::Gunshot);

	if (Round)
	{
		Round->OnGunshot(PawnOwner->GetActorLocation());
	}

	Bloom = FMath::Min(BloomMax, Bloom + BloomPerShot);
	--CurrentBullets;
	ShowShot(ViewRotation.Vector());
	if (ADecoyPlayerCharacter* Player = Cast<ADecoyPlayerCharacter>(PawnOwner))
	{
		Player->OnShotFired(Kick, bAnyZombie, Round && Round->GetKills() > KillsBefore);
	}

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
	UDecoyAssets::Play2D(this, ReloadSound, 0, 0.9f);
	if (ADecoyPlayerCharacter* Player = Cast<ADecoyPlayerCharacter>(PawnOwner))
	{
		Player->OnReload(ReloadTime);
	}
	GetWorldTimerManager().SetTimer(ReloadTimer, this, &ADecoyGun::FinishReload, FMath::Max(ReloadTime, 0.01f), false);
}

void ADecoyGun::FinishReload()
{
	bReloading = false;

	const int32 Loaded = FMath::Min(MagazineSize - CurrentBullets, SpareRounds);
	CurrentBullets += Loaded;
	SpareRounds -= Loaded;

	WeaponOwner->UpdateWeaponHUD(CurrentBullets, MagazineSize);

	// the trigger is still held: an automatic gun carries on
	if (bFullAuto && bIsFiring)
	{
		Fire();
	}
}

void ADecoyGun::Restore(int32 Loaded, int32 Spare)
{
	CurrentBullets = FMath::Clamp(Loaded, 0, MagazineSize);
	SpareRounds = FMath::Max(Spare, 0);
}

void ADecoyGun::DeactivateWeapon()
{
	// putting the gun away breaks off the reload, without the rounds
	bReloading = false;
	GetWorldTimerManager().ClearTimer(ReloadTimer);
	if (FlashCard)
	{
		FlashCard->SetVisibility(false);
	}
	Super::DeactivateWeapon();
}
