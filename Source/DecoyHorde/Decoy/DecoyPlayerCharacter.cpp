// Decoy: Horde Protocol

#include "DecoyPlayerCharacter.h"
#include "DecoyGun.h"
#include "DecoyNoise.h"
#include "DecoyAssets.h"
#include "DecoyHUD.h"
#include "DecoyRound.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "ShooterWeapon.h"
#include "DecoyZombie.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"
#include "Engine/World.h"

ADecoyPlayerCharacter::ADecoyPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	Move->SetCrouchedHalfHeight(60.0f);

	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(GetFirstPersonCameraComponent());
	Flashlight->SetRelativeLocation(FVector(52.0f, 12.0f, -6.0f));
	// an even beam: near walls do not burn out and the far end of the street still shows
	Flashlight->SetUseInverseSquaredFalloff(false);
	Flashlight->SetLightFalloffExponent(3.5f);
	Flashlight->SetIntensityUnits(ELightUnits::Unitless);
	Flashlight->SetIntensity(10.0f);
	Flashlight->SetAttenuationRadius(3200.0f);
	Flashlight->SetInnerConeAngle(7.0f);
	Flashlight->SetOuterConeAngle(24.0f);
	Flashlight->SetLightColor(FLinearColor(1.0f, 0.93f, 0.82f));
	Flashlight->SetCastShadows(true);
	Flashlight->SetVolumetricScatteringIntensity(0.6f);
	Flashlight->SetSourceRadius(1.5f);
}

void ADecoyPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
	FirstPersonMeshBase = GetFirstPersonMesh()->GetRelativeLocation();
	FirstPersonMeshBaseZ = FirstPersonMeshBase.Z;

	// dark gloves and sleeves instead of the mannequin material
	if (UMaterialInterface* Sleeve = UDecoyAssets::Material(this, TEXT("M_PlayerArms")))
	{
		for (int32 i = 0; i < GetFirstPersonMesh()->GetNumMaterials(); ++i)
		{
			GetFirstPersonMesh()->SetMaterial(i, Sleeve);
		}
	}

	// wait one tick so the controller has bound the ammo HUD before the weapon reports its ammo
	GetWorldTimerManager().SetTimerForNextTick(this, &ADecoyPlayerCharacter::GiveStartingWeapon);
}

void ADecoyPlayerCharacter::GiveStartingWeapon()
{
	if (StartingWeaponClass && !IsDead())
	{
		AddWeaponClass(StartingWeaponClass);
	}
}

void ADecoyPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	GetCharacterMovement()->MaxWalkSpeed = IsSprinting() ? SprintSpeed : WalkSpeed;
	TickFootsteps(DeltaSeconds);

	TickView(DeltaSeconds);
}

void ADecoyPlayerCharacter::TickView(float DeltaSeconds)
{
	// the body mesh stays on the floor when the capsule shrinks, so lower the view separately
	CurrentViewDrop = FMath::FInterpTo(CurrentViewDrop, (IsCrouched() || IsDead()) ? CrouchViewDrop : 0.0f, DeltaSeconds, IsDead() ? 3.0f : 12.0f);

	// light head bob in step with the feet, plus slow breathing
	const float Speed = GetCharacterMovement()->IsMovingOnGround() ? GetVelocity().Size2D() : 0.0f;
	BobPhase += Speed * DeltaSeconds / StepLength * UE_PI;
	BobAmount = FMath::FInterpTo(BobAmount, IsDead() ? 0.0f : FMath::Clamp(Speed / SprintSpeed, 0.0f, 1.0f), DeltaSeconds, 8.0f);
	const float Breath = FMath::Sin(GetWorld()->GetTimeSeconds() * 1.4f) * 0.25f;
	const float Up = -FMath::Abs(FMath::Sin(BobPhase)) * 2.6f * BobAmount + Breath;
	const float Side = FMath::Sin(BobPhase) * 1.3f * BobAmount;
	GetFirstPersonMesh()->SetRelativeLocation(FirstPersonMeshBase + FVector(Side, 0.0f, Up - CurrentViewDrop));

	// along the head bone X is up and Y is forward
	const ADecoyGun* Held = Cast<ADecoyGun>(CurrentWeapon);
	GunView = FMath::Vector2DInterpTo(GunView, Held ? Held->ViewShift() : FVector2D::ZeroVector, DeltaSeconds, 8.0f);
	GetFirstPersonCameraComponent()->SetRelativeLocation(FVector(-2.8 + GunView.X, 5.89 - GunView.Y, 0.0));

	// recoil comes back by itself
	if (Controller && !IsDead())
	{
		const float Kick = RecoilKick * FMath::Min(1.0f, DeltaSeconds * 22.0f);
		RecoilKick -= Kick;
		RecoilReturn += Kick;
		const float Back = RecoilKick < 0.05f ? RecoilReturn * FMath::Min(1.0f, DeltaSeconds * 5.0f) : 0.0f;
		RecoilReturn -= Back;
		FRotator View = Controller->GetControlRotation();
		View.Pitch += Kick - Back;
		Controller->SetControlRotation(View);
	}

	const ADecoyGun* Gun = Cast<ADecoyGun>(CurrentWeapon);
	const float Spread = (Gun ? Gun->GetSpread() : 0.5f) + BobAmount * 2.5f + RecoilKick * 1.2f;
	SmoothSpread = FMath::FInterpTo(SmoothSpread, Spread, DeltaSeconds, 12.0f);

	// the light trails the view a little, like a hand holding it
	const FRotator Aim = GetFirstPersonCameraComponent()->GetComponentRotation();
	LightLag = LightLag.IsNearlyZero() ? Aim : FMath::RInterpTo(LightLag, Aim, DeltaSeconds, 14.0f);
	Flashlight->SetWorldRotation(LightLag);

	// damage: red, dark edges and less colour; low health keeps some of it
	DamageFlash = FMath::FInterpTo(DamageFlash, 0.0f, DeltaSeconds, 2.2f);
	const float Hurt = FMath::Clamp(1.0f - CurrentHP / 100.0f, 0.0f, 1.0f);
	FPostProcessSettings& Post = GetFirstPersonCameraComponent()->PostProcessSettings;
	Post.bOverride_VignetteIntensity = true;
	Post.VignetteIntensity = 0.55f + Hurt * 0.45f + DamageFlash * 0.9f;
	Post.bOverride_ColorSaturation = true;
	Post.ColorSaturation = FVector4(1.0, 1.0, 1.0, 0.88f - Hurt * 0.35f);
	Post.bOverride_SceneColorTint = true;
	Post.SceneColorTint = FMath::Lerp(FLinearColor::White, FLinearColor(1.0f, 0.18f, 0.12f), DamageFlash * 0.75f);
	Post.bOverride_SceneFringeIntensity = true;
	Post.SceneFringeIntensity = DamageFlash * 3.0f;
}

void ADecoyPlayerCharacter::OnShotFired(bool bHeavy, bool bHitZombie, bool bKilled)
{
	RecoilKick += bHeavy ? 5.5f : 1.7f;
	if (bHitZombie)
	{
		if (const APlayerController* PC = Cast<APlayerController>(Controller))
		{
			if (ADecoyHUD* HUD = PC->GetHUD<ADecoyHUD>())
			{
				HUD->NotifyHitMarker(bKilled);
			}
		}
	}
}

void ADecoyPlayerCharacter::PlayFiringMontage(UAnimMontage* Montage)
{
	if (UAnimInstance* Anim = GetFirstPersonMesh()->GetAnimInstance())
	{
		if (Montage)
		{
			Anim->Montage_Play(Montage);
		}
	}
}

void ADecoyPlayerCharacter::OnReload(float Seconds)
{
	const TCHAR* Path = Cast<ADecoyGun>(CurrentWeapon) && Cast<ADecoyGun>(CurrentWeapon)->IsHeavy()
		? TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Reload.MM_Rifle_Reload")
		: TEXT("/Game/Characters/Mannequins/Anims/Pistol/MM_Pistol_Reload.MM_Pistol_Reload");
	UAnimSequence* Sequence = LoadObject<UAnimSequence>(nullptr, Path);
	UAnimInstance* Anim = GetFirstPersonMesh()->GetAnimInstance();
	if (Anim && Sequence)
	{
		Anim->PlaySlotAnimationAsDynamicMontage(Sequence, FName("DefaultSlot"), 0.15f, 0.2f, Sequence->GetPlayLength() / FMath::Max(Seconds, 0.1f));
	}
}

float ADecoyPlayerCharacter::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const ADecoyRound* Round = ADecoyRound::Get(this);
	if (Round && Round->GetPhase() != EDecoyPhase::Playing)
	{
		return 0.0f;
	}
	const float Taken = Super::TakeDamage(Damage, DamageEvent, EventInstigator, DamageCauser);
	if (Taken > 0.0f)
	{
		DamageFlash = 1.0f;
		RecoilKick += 2.0f;
		UDecoyAssets::Play2D(this, TEXT("S_PlayerHurt"), 2, 0.9f);
	}
	return Taken;
}

void ADecoyPlayerCharacter::Die()
{
	// no respawn and no lost weapons: the round shows the lose screen
	if (CurrentWeapon)
	{
		CurrentWeapon->DeactivateWeapon();
	}
	Tags.Add(DeathTag);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	CrouchViewDrop = 110.0f;
	Crouch();
	CurrentHP = 0.0f;

	if (ADecoyRound* Round = ADecoyRound::Get(this))
	{
		Round->OnPlayerDied();
	}
}

void ADecoyPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &ADecoyPlayerCharacter::DoSprintStart);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &ADecoyPlayerCharacter::DoSprintEnd);
	PlayerInputComponent->BindKey(EKeys::One, IE_Pressed, this, &ADecoyPlayerCharacter::DoSwitchWeapon);
	PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &ADecoyPlayerCharacter::DoCrouchToggle);
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &ADecoyPlayerCharacter::DoReload);
	PlayerInputComponent->BindKey(EKeys::H, IE_Pressed, this, &ADecoyPlayerCharacter::DoToggleDebug);
}

bool ADecoyPlayerCharacter::IsSprinting() const
{
	// sprint only while moving mostly forward and standing
	return bWantsToSprint && !IsCrouched()
		&& (GetLastMovementInputVector().GetSafeNormal() | GetActorForwardVector()) > 0.5f;
}

void ADecoyPlayerCharacter::DoSprintStart()
{
	bWantsToSprint = true;
	UnCrouch();
}

void ADecoyPlayerCharacter::DoSprintEnd()
{
	bWantsToSprint = false;
}

void ADecoyPlayerCharacter::DoCrouchToggle()
{
	if (IsDead())
	{
		return;
	}

	if (IsCrouched())
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void ADecoyPlayerCharacter::DoReload()
{
	if (ADecoyGun* Gun = Cast<ADecoyGun>(CurrentWeapon))
	{
		Gun->Reload();
	}
}

void ADecoyPlayerCharacter::DoToggleDebug()
{
	ADecoyZombie::bShowDebug = !ADecoyZombie::bShowDebug;
}

void ADecoyPlayerCharacter::TickFootsteps(float DeltaSeconds)
{
	if (IsDead() || !GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}

	DistanceSinceStep += GetVelocity().Size2D() * DeltaSeconds;
	if (DistanceSinceStep >= StepLength)
	{
		DistanceSinceStep = 0.0f;
		UDecoyAssets::PlayAt(this, TEXT("S_Step"), 4, GetActorLocation() - FVector(0.0, 0.0, 85.0), IsCrouched() ? 0.2f : IsSprinting() ? 0.85f : 0.5f);
		const float NoiseRange = IsCrouched() ? CrouchNoiseRange : (IsSprinting() ? SprintNoiseRange : WalkNoiseRange);
		DecoyNoise::Report(GetWorld(), GetActorLocation(), NoiseRange, EDecoyNoise::Footstep);
	}
}

AShooterWeapon* ADecoyPlayerCharacter::GetCurrentWeapon() const
{
	return CurrentWeapon;
}
