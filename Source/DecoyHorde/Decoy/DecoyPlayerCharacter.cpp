// Decoy: Horde Protocol

#include "DecoyPlayerCharacter.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "DecoyGun.h"
#include "DecoyHorde.h"
#include "DecoyInteract.h"
#include "EngineUtils.h"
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
	if (IsDead())
	{
		return;
	}

	// in a later level the player still has what was carried out of the first
	const ADecoyRound* Round = ADecoyRound::Get(this);
	const UDecoyAssets* Assets = UDecoyAssets::Get(this);
	if (Round && Round->IsYard())
	{
		if (Assets && Assets->Loadout.bValid)
		{
			const FDecoyLoadout& Kept = Assets->Loadout;
			for (const FDecoySavedGun& Saved : Kept.Guns)
			{
				AddWeaponClass(Saved.Class);
				if (ADecoyGun* Gun = Cast<ADecoyGun>(FindWeaponOfType(Saved.Class)))
				{
					// a fresh magazine and two more, whatever the last round cost
					Gun->Restore(Gun->GetMagazineSize(), FMath::Max(Saved.Spare, Gun->GetMagazineSize() * 2));
				}
			}
			for (int32 i = 0; i < 5; ++i)
			{
				Pending[i] = Kept.Pending[i];
			}
		}
		else if (StartingWeaponClass)
		{
			AddWeaponClass(StartingWeaponClass);
		}

		// every round hands over its gun, and any that was missed on the way
		const TCHAR* Given[] = { TEXT("Shotgun"), TEXT("Rifle"), TEXT("Storm") };
		const int32 Level = FMath::Clamp(Round->GetLevel(), 1, 3);
		for (int32 i = 0; i < Level; ++i)
		{
			UClass* Class = LoadClass<AShooterWeapon>(nullptr, *FString::Printf(TEXT("/Game/Decoy/Blueprints/BP_Decoy%s.BP_Decoy%s_C"), Given[i], Given[i]));
			if (!Class)
			{
				UE_LOG(LogDecoyHorde, Error, TEXT("Missing asset: BP_Decoy%s"), Given[i]);
			}
			else if (!FindWeaponOfType(Class))
			{
				const FString Text = TakeWeapon(Class);
				UE_LOG(LogDecoyHorde, Log, TEXT("ROUND given %s"), *Text);
				if (i == Level - 1)
				{
					Tell(Text);
				}
			}
		}
		CurrentHP = 100.0f;
		SelectSlot(Level + 1);
		return;
	}
	if (StartingWeaponClass)
	{
		AddWeaponClass(StartingWeaponClass);
	}
}

ADecoyGun* ADecoyPlayerCharacter::GunInSlot(int32 Slot) const
{
	for (AShooterWeapon* Weapon : OwnedWeapons)
	{
		ADecoyGun* Gun = Cast<ADecoyGun>(Weapon);
		if (Gun && Gun->GetSlot() == Slot)
		{
			return Gun;
		}
	}
	return nullptr;
}

void ADecoyPlayerCharacter::SelectSlot(int32 Slot)
{
	ADecoyGun* Gun = GunInSlot(Slot);
	if (Gun && Gun != CurrentWeapon && !IsDead())
	{
		if (CurrentWeapon)
		{
			CurrentWeapon->DeactivateWeapon();
		}
		CurrentWeapon = Gun;
		CurrentWeapon->ActivateWeapon(PlayerTag);
	}
}

void ADecoyPlayerCharacter::AddAmmo(int32 Slot, int32 Rounds)
{
	if (ADecoyGun* Gun = GunInSlot(Slot))
	{
		Gun->AddSpare(Rounds);
	}
	else if (Slot >= 1 && Slot <= 4)
	{
		Pending[Slot] += Rounds;
	}
}

FString ADecoyPlayerCharacter::TakeWeapon(const TSubclassOf<AShooterWeapon>& WeaponClass)
{
	if (!WeaponClass)
	{
		return FString();
	}
	if (ADecoyGun* Owned = Cast<ADecoyGun>(FindWeaponOfType(WeaponClass)))
	{
		Owned->AddSpare(Owned->GetMagazineSize());
		return FString::Printf(TEXT("+%d ROUNDS FOR THE %s"), Owned->GetMagazineSize(), *Owned->GetDisplayName().ToUpper());
	}
	AddWeaponClass(WeaponClass);
	ADecoyGun* Gun = Cast<ADecoyGun>(FindWeaponOfType(WeaponClass));
	if (!Gun)
	{
		return FString();
	}
	const int32 Slot = FMath::Clamp(Gun->GetSlot(), 1, 4);
	Gun->AddSpare(Pending[Slot]);
	Pending[Slot] = 0;
	return FString::Printf(TEXT("%s   -   KEY %d"), *Gun->GetDisplayName().ToUpper(), Slot);
}

bool ADecoyPlayerCharacter::Heal(float Points)
{
	if (IsDead() || CurrentHP >= 99.5f)
	{
		return false;
	}
	CurrentHP = FMath::Min(100.0f, CurrentHP + Points);
	return true;
}

void ADecoyPlayerCharacter::Tell(const FString& Text) const
{
	const APlayerController* PC = Cast<APlayerController>(Controller);
	if (ADecoyHUD* HUD = PC ? PC->GetHUD<ADecoyHUD>() : nullptr)
	{
		HUD->AddMessage(Text);
	}
}

void ADecoyPlayerCharacter::SaveLoadout(FDecoyLoadout& Out) const
{
	Out = FDecoyLoadout();
	Out.bValid = true;
	Out.Health = CurrentHP;
	for (AShooterWeapon* Weapon : OwnedWeapons)
	{
		if (const ADecoyGun* Gun = Cast<ADecoyGun>(Weapon))
		{
			FDecoySavedGun& Saved = Out.Guns.AddDefaulted_GetRef();
			Saved.Class = Gun->GetClass();
			Saved.Loaded = Gun->GetRoundsInMagazine();
			Saved.Spare = Gun->GetSpareRounds();
			if (Gun == CurrentWeapon)
			{
				Out.Current = Gun->GetSlot();
			}
		}
	}
	for (int32 i = 0; i < 5; ++i)
	{
		Out.Pending[i] = Pending[i];
	}
}

void ADecoyPlayerCharacter::TickFocus()
{
	Focus = nullptr;
	const ADecoyRound* Round = ADecoyRound::Get(this);
	if (IsDead() || !Round || Round->GetPhase() != EDecoyPhase::Playing)
	{
		return;
	}
	const FVector Eye = GetFirstPersonCameraComponent()->GetComponentLocation();
	const FVector View = GetBaseAimRotation().Vector();
	float Best = 1e6f;
	for (TActorIterator<ADecoyUsable> It(GetWorld()); It; ++It)
	{
		if (!It->CanUse())
		{
			continue;
		}
		const FVector Near = It->NearestPoint(GetActorLocation());
		const float Distance = FVector::Dist2D(Near, GetActorLocation());
		const FVector Middle = It->GetComponentsBoundingBox().GetCenter();
		const bool bLooking = ((Near - Eye).GetSafeNormal2D() | View.GetSafeNormal2D()) > 0.55 || ((Middle - Eye).GetSafeNormal2D() | View.GetSafeNormal2D()) > 0.75;
		if (Distance < It->UseRange && Distance < Best && bLooking)
		{
			Best = Distance;
			Focus = *It;
		}
	}
}

void ADecoyPlayerCharacter::DoUse()
{
	TickFocus();
	if (ADecoyUsable* Thing = Focus.Get())
	{
		UDecoyAssets::Play2D(this, TEXT("S_Click"), 0, 0.8f);
		Thing->Use(*this);
		Focus = nullptr;
	}
}

void ADecoyPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	GetCharacterMovement()->MaxWalkSpeed = IsSprinting() ? SprintSpeed : WalkSpeed;
	TickFootsteps(DeltaSeconds);

	TickFocus();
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
	ShakeAmount = FMath::FInterpTo(ShakeAmount, 0.0f, DeltaSeconds, 5.0f);
	GetFirstPersonCameraComponent()->SetRelativeLocation(FVector(-2.8 + GunView.X, 5.89 - GunView.Y, 0.0) + FMath::VRand() * ShakeAmount);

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

void ADecoyPlayerCharacter::OnShotFired(float Kick, bool bHitZombie, bool bKilled)
{
	RecoilKick += Kick;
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
	const TCHAR* Path = Cast<ADecoyGun>(CurrentWeapon) && Cast<ADecoyGun>(CurrentWeapon)->IsLongGun()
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

	// the template also swaps guns on E and uses left shift for the weapon; here those keys mean use and sprint
	if (UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		TArray<uint32> Unwanted;
		for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : Enhanced->GetActionEventBindings())
		{
			if (Binding->GetAction() && (Binding->GetAction() == FireAction || Binding->GetAction() == SwitchWeaponAction))
			{
				Unwanted.Add(Binding->GetHandle());
			}
		}
		for (const uint32 Handle : Unwanted)
		{
			Enhanced->RemoveBindingByHandle(Handle);
		}
		UE_LOG(LogDecoyHorde, Log, TEXT("ROUND keys: removed %d template bindings"), Unwanted.Num());
	}
	for (const FKey& Key : { EKeys::LeftMouseButton, EKeys::Gamepad_RightTrigger })
	{
		PlayerInputComponent->BindKey(Key, IE_Pressed, this, &ADecoyPlayerCharacter::DoStartFiring);
		PlayerInputComponent->BindKey(Key, IE_Released, this, &ADecoyPlayerCharacter::DoStopFiring);
	}
	PlayerInputComponent->BindKey(EKeys::Gamepad_FaceButton_Top, IE_Pressed, this, &ADecoyPlayerCharacter::DoSwitchWeapon);

	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &ADecoyPlayerCharacter::DoSprintStart);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &ADecoyPlayerCharacter::DoSprintEnd);
	PlayerInputComponent->BindKey(EKeys::One, IE_Pressed, this, &ADecoyPlayerCharacter::SelectPistol);
	PlayerInputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ADecoyPlayerCharacter::SelectShotgun);
	PlayerInputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ADecoyPlayerCharacter::SelectRifle);
	PlayerInputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ADecoyPlayerCharacter::SelectHeavy);
	PlayerInputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ADecoyPlayerCharacter::DoSwitchWeapon);
	PlayerInputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ADecoyPlayerCharacter::DoSwitchWeapon);
	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &ADecoyPlayerCharacter::DoUse);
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
