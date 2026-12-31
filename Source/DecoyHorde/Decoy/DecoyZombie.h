// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DecoyZombie.generated.h"

class UAnimSequence;

/** Infected enemy. Phase 1: takes damage, staggers and dies. */
UCLASS(abstract)
class DECOYHORDE_API ADecoyZombie : public ACharacter
{
	GENERATED_BODY()

protected:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Health")
	float Health = 100.0f;

	/** Hitting any of these bones kills at once */
	UPROPERTY(EditAnywhere, Category="Health")
	TArray<FName> HeadBones = { FName("head"), FName("neck_01"), FName("neck_02") };

	UPROPERTY(EditAnywhere, Category="Health", meta = (Units = "s"))
	float StaggerTime = 0.8f;

	/** How long the body stays after death */
	UPROPERTY(EditAnywhere, Category="Health", meta = (Units = "s"))
	float BodyLifetime = 20.0f;

	UPROPERTY(EditAnywhere, Category="Animation")
	TArray<TObjectPtr<UAnimSequence>> StaggerAnims;

	UPROPERTY(EditAnywhere, Category="Animation")
	FName AnimSlot = FName("DefaultSlot");

	bool bDead = false;
	float StaggerEndTime = -1.0f;

public:

	ADecoyZombie();

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category="Health")
	bool IsDead() const { return bDead; }

	UFUNCTION(BlueprintPure, Category="Health")
	bool IsStaggered() const;

	UFUNCTION(BlueprintPure, Category="Health")
	float GetHealth() const { return Health; }

protected:

	virtual void Stagger();
	virtual void Die(const FVector& Impulse, FName Bone);
};
