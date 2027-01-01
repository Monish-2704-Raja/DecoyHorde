// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "ShooterCharacter.h"
#include "DecoyPlayerCharacter.generated.h"

class ADecoyGun;
class ADecoyUsable;
class AShooterWeapon;
struct FDecoyLoadout;
class USpotLightComponent;

/** First person player: walk, sprint, crouch, reload. Starts with a pistol. */
UCLASS(abstract)
class DECOYHORDE_API ADecoyPlayerCharacter : public AShooterCharacter
{
	GENERATED_BODY()

protected:

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm/s"))
	float WalkSpeed = 300.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm/s"))
	float SprintSpeed = 540.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm/s"))
	float CrouchSpeed = 150.0f;

	/** How far the view drops while crouched */
	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm"))
	float CrouchViewDrop = 60.0f;

	/** Distance walked between two footstep noises */
	UPROPERTY(EditAnywhere, Category="Noise", meta = (Units = "cm"))
	float StepLength = 150.0f;

	/** How far zombies hear footsteps */
	UPROPERTY(EditAnywhere, Category="Noise", meta = (Units = "cm"))
	float WalkNoiseRange = 700.0f;

	UPROPERTY(EditAnywhere, Category="Noise", meta = (Units = "cm"))
	float SprintNoiseRange = 1400.0f;

	UPROPERTY(EditAnywhere, Category="Noise", meta = (Units = "cm"))
	float CrouchNoiseRange = 200.0f;

	/** Weapon given to the player at the start of the round */
	UPROPERTY(EditAnywhere, Category="Weapons")
	TSubclassOf<AShooterWeapon> StartingWeaponClass;

	/** Carried light, always on */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USpotLightComponent> Flashlight;

	bool bWantsToSprint = false;
	float BobPhase = 0.0f;
	float BobAmount = 0.0f;
	float DamageFlash = 0.0f;
	float SmoothSpread = 0.0f;
	float RecoilKick = 0.0f;
	float RecoilReturn = 0.0f;
	FVector FirstPersonMeshBase = FVector::ZeroVector;
	FRotator LightLag = FRotator::ZeroRotator;
	float FirstPersonMeshBaseZ = 0.0f;
	FVector2D GunView = FVector2D::ZeroVector;
	float CurrentViewDrop = 0.0f;
	float DistanceSinceStep = 0.0f;
	float ShakeAmount = 0.0f;

	/** Ammunition found before the gun for it, by slot */
	int32 Pending[5] = {};

	/** What E would use now */
	TWeakObjectPtr<ADecoyUsable> Focus;

	ADecoyGun* GunInSlot(int32 Slot) const;
	void SelectSlot(int32 Slot);
	void SelectPistol() { SelectSlot(1); }
	void SelectShotgun() { SelectSlot(2); }
	void SelectRifle() { SelectSlot(3); }
	void SelectHeavy() { SelectSlot(4); }
	void TickFocus();

public:

	ADecoyPlayerCharacter();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category="Movement")
	bool IsSprinting() const;

	UFUNCTION(BlueprintCallable, Category="Input")
	void DoSprintStart();

	UFUNCTION(BlueprintCallable, Category="Input")
	void DoSprintEnd();

	UFUNCTION(BlueprintCallable, Category="Input")
	void DoCrouchToggle();

	UFUNCTION(BlueprintCallable, Category="Input")
	void DoReload();

	/** Shows or hides what the zombies smell and hear */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoToggleDebug();

	UFUNCTION(BlueprintPure, Category="Health")
	float GetHealth() const { return CurrentHP; }

	/** How far the crosshair is open, in degrees */
	float GetAimSpread() const { return SmoothSpread; }

	/** Called by the gun for each shot and reload */
	void OnShotFired(float Kick, bool bHitZombie, bool bKilled);
	void OnReload(float Seconds);

	/** Uses the thing in front: car alarm, generator */
	void DoUse();
	ADecoyUsable* GetFocus() const { return Focus.Get(); }

	void AddAmmo(int32 Slot, int32 Rounds);
	int32 GetPending(int32 Slot) const { return Pending[FMath::Clamp(Slot, 0, 4)]; }

	/** Gives the gun, or ammunition for it when it is already there. Returns the message for the screen */
	FString TakeWeapon(const TSubclassOf<AShooterWeapon>& WeaponClass);

	/** False if the player is not hurt */
	bool Heal(float Points);

	void Shake(float Strength) { ShakeAmount = FMath::Max(ShakeAmount, Strength); }

	/** A short message on the screen */
	void Tell(const FString& Text) const;

	void SaveLoadout(FDecoyLoadout& Out) const;

	virtual float TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void PlayFiringMontage(UAnimMontage* Montage) override;

	UFUNCTION(BlueprintPure, Category="Weapons")
	AShooterWeapon* GetCurrentWeapon() const;

protected:

	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;

	virtual void Die() override;

	void TickView(float DeltaSeconds);
	void GiveStartingWeapon();
	void TickFootsteps(float DeltaSeconds);
};
