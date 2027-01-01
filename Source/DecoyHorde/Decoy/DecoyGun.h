// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "ShooterWeapon.h"
#include "DecoyGun.generated.h"

class UStaticMeshComponent;

/** Hitscan gun with a limited magazine and limited spare rounds. */
UCLASS(abstract)
class DECOYHORDE_API ADecoyGun : public AShooterWeapon
{
	GENERATED_BODY()

protected:

	/** Rounds carried outside the magazine at the start */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ammo", meta = (ClampMin = 0))
	int32 SpareRounds = 24;

	UPROPERTY(EditAnywhere, Category="Ammo", meta = (ClampMin = 0, Units = "s"))
	float ReloadTime = 1.5f;

	/** Damage per pellet */
	UPROPERTY(EditAnywhere, Category="Damage", meta = (ClampMin = 0))
	float Damage = 34.0f;

	/** Rays per shot. One for a pistol, several for a shotgun */
	UPROPERTY(EditAnywhere, Category="Damage", meta = (ClampMin = 1, ClampMax = 20))
	int32 PelletsPerShot = 1;

	/** Cone half-angle of the shot */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 45, Units = "Degrees"))
	float SpreadHalfAngle = 0.4f;

	UPROPERTY(EditAnywhere, Category="Aim", meta = (Units = "cm"))
	float Range = 8000.0f;

	/** Shown on the HUD */
	UPROPERTY(EditAnywhere, Category="Looks")
	FString DisplayName = TEXT("Pistol");

	/** Static mesh shown in the hands instead of the skeletal one. Asset name in /Game/Decoy/Meshes */
	UPROPERTY(EditAnywhere, Category="Looks")
	FString MeshName;

	UPROPERTY(EditAnywhere, Category="Looks")
	FTransform MeshOffset;

	/** Muzzle and ejection port, relative to the gun mesh */
	UPROPERTY(EditAnywhere, Category="Looks")
	FVector MuzzleOffsetLocal = FVector(0.0, 19.0, 9.5);

	UPROPERTY(EditAnywhere, Category="Looks")
	FVector EjectOffsetLocal = FVector(-2.0, 6.0, 9.5);

	/** A heavy gun kicks more, flashes more and throws a bigger shell */
	UPROPERTY(EditAnywhere, Category="Looks")
	bool bHeavy = false;

	/** Camera shift that keeps the near arm of a long gun out of the picture: up, back */
	UPROPERTY(EditAnywhere, Category="Looks")
	FVector2D LongGunView = FVector2D(7.5, 0.0);

	/** Held with two hands: uses the view shift and the rifle reload */
	UPROPERTY(EditAnywhere, Category="Looks")
	bool bLongGun = false;

	/** Key that selects it, and the kind of ammunition it takes: 1 pistol, 2 shotgun, 3 rifle, 4 machine gun */
	UPROPERTY(EditAnywhere, Category="Ammo")
	int32 Slot = 1;

	/** How many more of them one bullet goes through */
	UPROPERTY(EditAnywhere, Category="Aim")
	int32 Pierce = 0;

	/** View kick per shot in degrees */
	UPROPERTY(EditAnywhere, Category="Aim")
	float Kick = 1.7f;

	/** The cone grows with each shot and closes again */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (Units = "Degrees"))
	float BloomPerShot = 0.0f;

	UPROPERTY(EditAnywhere, Category="Aim", meta = (Units = "Degrees"))
	float BloomMax = 3.0f;

	float Bloom = 0.0f;

public:
	FVector2D ViewShift() const { return bHeavy || bLongGun ? LongGunView : FVector2D::ZeroVector; }

protected:
	UPROPERTY(EditAnywhere, Category="Looks")
	FString FireSound = TEXT("S_PistolShot");

	UPROPERTY(EditAnywhere, Category="Looks")
	FString ReloadSound = TEXT("S_PistolReload");

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> StaticGun;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> FlashCard;

	float FlashLeft = 0.0f;
	bool bReloading = false;
	FTimerHandle ReloadTimer;

public:

	/** Starts a reload if there is room in the magazine and spare ammo */
	UFUNCTION(BlueprintCallable, Category="Ammo")
	void Reload();

	UFUNCTION(BlueprintPure, Category="Ammo")
	bool IsReloading() const { return bReloading; }

	UFUNCTION(BlueprintPure, Category="Ammo")
	int32 GetSpareRounds() const { return SpareRounds; }

	UFUNCTION(BlueprintPure, Category="Ammo")
	int32 GetRoundsInMagazine() const { return CurrentBullets; }

	const FString& GetDisplayName() const { return DisplayName; }
	float GetSpread() const { return SpreadHalfAngle + Bloom; }
	bool IsHeavy() const { return bHeavy; }
	bool IsLongGun() const { return bHeavy || bLongGun; }
	int32 GetSlot() const { return Slot; }

	void AddSpare(int32 Rounds) { SpareRounds += Rounds; }

	/** Sets the ammunition when the gun comes from the level before */
	void Restore(int32 Loaded, int32 Spare);

	virtual void DeactivateWeapon() override;

	virtual void Tick(float DeltaSeconds) override;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;
	virtual void Fire() override;
	virtual void FireProjectile(const FVector& TargetLocation) override;

	void FinishReload();
	void ShowShot(const FVector& ViewDirection);
	USceneComponent* GunMesh() const;
};
