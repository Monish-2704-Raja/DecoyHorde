// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "ShooterWeapon.h"
#include "DecoyGun.generated.h"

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

protected:

	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;
	virtual void Fire() override;
	virtual void FireProjectile(const FVector& TargetLocation) override;

	void FinishReload();
};
