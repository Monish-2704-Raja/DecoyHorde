// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "ShooterCharacter.h"
#include "DecoyPlayerCharacter.generated.h"

class AShooterWeapon;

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

	bool bWantsToSprint = false;
	float FirstPersonMeshBaseZ = 0.0f;
	float CurrentViewDrop = 0.0f;
	float DistanceSinceStep = 0.0f;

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

	UFUNCTION(BlueprintPure, Category="Weapons")
	AShooterWeapon* GetCurrentWeapon() const;

protected:

	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;

	void GiveStartingWeapon();
	void TickFootsteps(float DeltaSeconds);
};
