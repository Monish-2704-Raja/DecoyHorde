// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DecoyFx.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UDecalComponent;
class UMaterialInterface;

enum class EDecoyPuff : uint8
{
	Smoke,
	Blood,
	Spark,
	Chip,
	Shell,
	Fire,
	Mist,
	Splash,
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

	/** Marks left on walls, floors and bodies. Made once; the oldest one is used again, so a fight never creates components. */
	struct FMarks
	{
		TArray<UDecalComponent*> Items;
		int32 Next = 0;
	};

	/** Blood that keeps running out of a wound for a moment */
	struct FBleed
	{
		TWeakObjectPtr<USceneComponent> Body;
		FName Bone;
		FVector Offset = FVector::ZeroVector;
		FVector Out = FVector::ZeroVector;
		float Left = 0.0f;
		float Total = 1.0f;
		float Next = 0.0f;
		float Speed = 60.0f;
	};

	/** A pool spreading under a body */
	struct FSpread
	{
		UDecalComponent* Mark = nullptr;
		float Age = 0.0f;
		float Time = 6.0f;
		float Size = 50.0f;
	};

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Pools;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Flash;

	TArray<FPuff> Puffs[static_cast<int32>(EDecoyPuff::Count)];
	int32 NextPuff[static_cast<int32>(EDecoyPuff::Count)] = {};
	float FlashLeft = 0.0f;
	float FlashTotal = 0.05f;
	float FlashPeak = 0.0f;

	/** Everything is drawn once, tiny, at the start of a round, so that the first shot does not wait for a shader */
	float WarmLeft = 1.5f;

	UPROPERTY()
	TArray<TObjectPtr<UDecalComponent>> AllMarks;

	FMarks Splats;
	FMarks Drips;
	FMarks Holes;
	FMarks Wounds;
	FMarks BodyPools;
	TArray<FBleed> Bleeds;
	TArray<FSpread> Spreads;
	TArray<FTransform> Scratch;

	FPuff& Add(EDecoyPuff Kind);
	void MakeMarks(FMarks& Marks, const TCHAR* Material, int32 Count);
	UDecalComponent* PlaceMark(FMarks& Marks, const FVector& Location, const FVector& Normal, float Size, float Depth = 8.0f);
	void Drop(const FVector& Location, const FVector& Velocity, float Size);

public:

	ADecoyFx();

	static ADecoyFx* Get(const UObject* WorldContext);

	void MuzzleFlash(const FVector& Muzzle, const FVector& Direction, bool bBig);
	void EjectShell(const FVector& Location, const FVector& Right, const FVector& Inherit, bool bBig);
	void BulletImpact(const FHitResult& Hit, const FVector& Direction);

	/** Blood bursts from the wound and out of the far side, splashes what is behind, marks the body and keeps running. Amount is 1 for a rifle bullet, less for one pellet. */
	void BloodHit(const FHitResult& Hit, const FVector& Direction, bool bHeadshot, float Amount = 1.0f, bool bSound = true);

	/** A wet pool grows under a body that has come to rest */
	void BloodPool(const FVector& Location, float Size);

	/** Fireball, smoke, sparks, chips and a scorch mark */
	void Explosion(const FVector& Center);
	void Smoke(const FVector& Location, float Alpha, float Size);
	void Ember(const FVector& Location);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
};
