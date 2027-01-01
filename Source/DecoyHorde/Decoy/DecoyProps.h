// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DecoyProps.generated.h"

class AShooterWeapon;
class UInstancedStaticMeshComponent;
class USphereComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/** A lamp: mesh, spot light with a visible cone, and an optional fault that makes it flicker */
UCLASS()
class DECOYHORDE_API ADecoyLamp : public AActor
{
	GENERATED_BODY()

public:

	ADecoyLamp();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Lamp")
	TObjectPtr<USpotLightComponent> Light;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Lamp")
	TObjectPtr<UStaticMeshComponent> Cone;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Lamp")
	TObjectPtr<UStaticMeshComponent> Bulb;

	/** 0 steady, 1 nearly broken */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamp")
	float Fault = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamp")
	bool bBuzz = false;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:

	float BaseIntensity = 0.0f;
	float Level = 1.0f;
	double NextChange = 0.0;
	FRandomStream Random;

	UPROPERTY()
	TArray<TObjectPtr<class UMaterialInstanceDynamic>> Glow;
};

/** Falling streaks and ground splashes inside the given outdoor areas */
UCLASS()
class DECOYHORDE_API ADecoyRain : public AActor
{
	GENERATED_BODY()

public:

	ADecoyRain();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rain")
	TArray<FBox> Areas;

	/** Streak cards and splashes for every 100 square metres */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rain")
	float CardsPer100 = 11.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rain")
	float SplashesPer100 = 130.0f;

	virtual void BeginPlay() override;

protected:

	UPROPERTY(VisibleAnywhere, Category="Rain")
	TObjectPtr<UInstancedStaticMeshComponent> Cards;

	UPROPERTY(VisibleAnywhere, Category="Rain")
	TObjectPtr<UInstancedStaticMeshComponent> Splashes;

	/** Water running off ledges and awnings */
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Drips;
};

/** Gives a weapon when the player walks over it */
UCLASS()
class DECOYHORDE_API ADecoyPickup : public AActor
{
	GENERATED_BODY()

public:

	ADecoyPickup();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pickup")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pickup")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pickup")
	TSubclassOf<AShooterWeapon> WeaponClass;

	virtual void NotifyActorBeginOverlap(AActor* Other) override;
};
