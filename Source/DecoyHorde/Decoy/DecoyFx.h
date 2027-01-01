// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DecoyFx.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;

enum class EDecoyPuff : uint8
{
	Smoke,
	Blood,
	Spark,
	Chip,
	Shell,
	Fire,
	Count
};

/** Small pooled particles: gun smoke, blood, sparks, chips and shells. One actor per level. */
UCLASS()
class DECOYHORDE_API ADecoyFx : public AActor
{
	GENERATED_BODY()

	struct FPuff
	{
		FVector Location = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		FRotator Rotation = FRotator::ZeroRotator;
		FRotator Spin = FRotator::ZeroRotator;
		float Age = 0.0f;
		float Life = 0.0f;
		float StartSize = 10.0f;
		float EndSize = 10.0f;
		float Gravity = 0.0f;
		float Drag = 0.0f;
		float Alpha = 1.0f;
		bool bSounded = false;
	};

	static constexpr int32 PoolSize = 48;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Pools;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Flash;

	TArray<FPuff> Puffs[static_cast<int32>(EDecoyPuff::Count)];
	int32 NextPuff[static_cast<int32>(EDecoyPuff::Count)] = {};
	float FlashLeft = 0.0f;
	float FlashTotal = 0.05f;
	float FlashPeak = 0.0f;

	FPuff& Add(EDecoyPuff Kind);

public:

	ADecoyFx();

	static ADecoyFx* Get(const UObject* WorldContext);

	void MuzzleFlash(const FVector& Muzzle, const FVector& Direction, bool bBig);
	void EjectShell(const FVector& Location, const FVector& Right, const FVector& Inherit, bool bBig);
	void BulletImpact(const FHitResult& Hit, const FVector& Direction);
	void BloodHit(const FVector& Location, const FVector& Direction, bool bHeadshot);

	/** Fireball, smoke, sparks, chips and a scorch mark */
	void Explosion(const FVector& Center);
	void Smoke(const FVector& Location, float Alpha, float Size);
	void Ember(const FVector& Location);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
};
