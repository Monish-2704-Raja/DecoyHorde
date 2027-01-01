// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DecoyInteract.generated.h"

class ADecoyPlayerCharacter;
class UAudioComponent;
class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** Something the player can use with E */
UCLASS(abstract)
class DECOYHORDE_API ADecoyUsable : public AActor
{
	GENERATED_BODY()

public:

	/** How far away it can be used, from the nearest part of it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Use", meta = (Units = "cm"))
	float UseRange = 130.0f;

	virtual bool CanUse() const { return false; }
	virtual FString GetPrompt() const { return FString(); }
	virtual void Use(ADecoyPlayerCharacter& Player) {}
	virtual FVector NearestPoint(const FVector& From) const { return GetComponentsBoundingBox().GetClosestPointTo(From); }
};

/** A parked car. Solid everywhere. The alarm can be set off once, as a decoy */
UCLASS()
class DECOYHORDE_API ADecoyCar : public ADecoyUsable
{
	GENERATED_BODY()

public:

	ADecoyCar();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Car")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Car")
	TObjectPtr<UStaticMeshComponent> Glass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Car")
	TObjectPtr<UStaticMeshComponent> Wheel0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Car")
	TObjectPtr<UStaticMeshComponent> Wheel1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Car")
	TObjectPtr<UStaticMeshComponent> Wheel2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Car")
	TObjectPtr<UStaticMeshComponent> Wheel3;

	/** Solid blocks inside the shell: bumper to bumper, and the cabin */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Car")
	TObjectPtr<UBoxComponent> Lower;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Car")
	TObjectPtr<UBoxComponent> Cabin;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Car")
	bool bAlarmWorks = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Car", meta = (Units = "s"))
	float AlarmTime = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Car", meta = (Units = "cm"))
	float AlarmRange = 2600.0f;

	bool IsAlarmOn() const { return AlarmLeft > 0.0f; }

	virtual bool CanUse() const override { return bAlarmWorks && AlarmLeft <= 0.0f; }
	virtual FVector NearestPoint(const FVector& From) const override;
	virtual FString GetPrompt() const override { return TEXT("SET OFF THE CAR ALARM"); }
	virtual void Use(ADecoyPlayerCharacter& Player) override;
	virtual void Tick(float DeltaSeconds) override;

protected:

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Blinkers;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Horn;

	float AlarmLeft = 0.0f;
	double NextNoise = 0.0;
};

/** A fuel barrel. Shoot it and it blows up, and so do the ones next to it */
UCLASS()
class DECOYHORDE_API ADecoyBarrel : public AActor
{
	GENERATED_BODY()

public:

	ADecoyBarrel();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Barrel")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Barrel")
	float Health = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Barrel", meta = (Units = "cm"))
	float BlastRadius = 480.0f;

	virtual float TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:

	bool bBlown = false;
	FTimerHandle Fuse;

	UPROPERTY()
	TObjectPtr<AController> Shooter;

	void Explode();
};

/** Stage two: starts the exit gate, and wakes everything that can hear */
UCLASS()
class DECOYHORDE_API ADecoyGenerator : public ADecoyUsable
{
	GENERATED_BODY()

public:

	ADecoyGenerator();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Generator")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Generator")
	TObjectPtr<UPointLightComponent> Lamp;

	bool IsRunning() const { return bRunning; }

	virtual bool CanUse() const override;
	virtual FString GetPrompt() const override { return TEXT("START THE GENERATOR"); }
	virtual void Use(ADecoyPlayerCharacter& Player) override;
	virtual void Tick(float DeltaSeconds) override;

protected:

	bool bRunning = false;
	double NextNoise = 0.0;
	double NoiseUntil = 0.0;
	double NextPuff = 0.0;
};

/** A steel gate that slides up out of the way. Solid until it is up */
UCLASS()
class DECOYHORDE_API ADecoyRollGate : public AActor
{
	GENERATED_BODY()

public:

	ADecoyRollGate();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Gate")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gate", meta = (Units = "cm"))
	float Lift = 330.0f;

	/** Starts to move; it is fully open after this many seconds */
	void Open(float Seconds);
	bool IsOpen() const { return Up >= 1.0f; }

	virtual void Tick(float DeltaSeconds) override;

protected:

	float Up = 0.0f;
	float Speed = 0.0f;
	double NextClank = 0.0;
	FVector Closed = FVector::ZeroVector;
};

/** Fire in a barrel: flames, smoke and a light that flickers */
UCLASS()
class DECOYHORDE_API ADecoyFire : public AActor
{
	GENERATED_BODY()

public:

	ADecoyFire();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Fire")
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Fire")
	TObjectPtr<UStaticMeshComponent> FlameA;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Fire")
	TObjectPtr<UStaticMeshComponent> FlameB;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:

	float Base = 0.0f;
	double NextPuff = 0.0;
	double NextCrackle = 0.0;
};
