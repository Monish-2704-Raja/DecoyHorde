// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/SubclassOf.h"
#include "DecoyAssets.generated.h"

class USoundBase;
class UMaterialInterface;
class UStaticMesh;
class USoundAttenuation;
class UAudioComponent;

class AShooterWeapon;

/** One gun carried from the street to the yard */
USTRUCT()
struct FDecoySavedGun
{
	GENERATED_BODY()

	UPROPERTY()
	TSubclassOf<AShooterWeapon> Class;

	UPROPERTY()
	int32 Loaded = 0;

	UPROPERTY()
	int32 Spare = 0;
};

/** What the player takes along to the second level */
USTRUCT()
struct FDecoyLoadout
{
	GENERATED_BODY()

	UPROPERTY()
	bool bValid = false;

	UPROPERTY()
	TArray<FDecoySavedGun> Guns;

	UPROPERTY()
	int32 Current = 0;

	UPROPERTY()
	float Health = 100.0f;

	/** Ammunition found before the gun for it, by slot */
	UPROPERTY()
	int32 Pending[5] = {};

	UPROPERTY()
	int32 Kills = 0;

	UPROPERTY()
	int32 Shots = 0;

	UPROPERTY()
	float Time = 0.0f;
};

/** Loads /Game/Decoy assets by name once and keeps them in memory. A missing asset gives null, never a crash. */
UCLASS()
class DECOYHORDE_API UDecoyAssets : public UGameInstanceSubsystem
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FString, TObjectPtr<UObject>> Loaded;

	UPROPERTY()
	TObjectPtr<USoundAttenuation> NearAttenuation;

	UPROPERTY()
	TObjectPtr<USoundAttenuation> FarAttenuation;

	UObject* Find(const TCHAR* Folder, const FString& Name);

public:

	UPROPERTY()
	FDecoyLoadout Loadout;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	static UDecoyAssets* Get(const UObject* WorldContext);

	/** Loads everything a fight needs before it starts, so that the first shot or the first death does not stall */
	void Preload();

	static USoundBase* Sound(const UObject* WorldContext, const FString& Name);
	static UMaterialInterface* Material(const UObject* WorldContext, const FString& Name);
	static UStaticMesh* Mesh(const UObject* WorldContext, const FString& Name);

	/** Plays a random variation: Name_1 .. Name_Count, or Name if Count is 0 */
	static void PlayAt(const UObject* WorldContext, const FString& Name, int32 Count, const FVector& Location, float Volume = 1.0f, bool bFar = false);
	static void Play2D(const UObject* WorldContext, const FString& Name, int32 Count = 0, float Volume = 1.0f);

	USoundAttenuation* GetAttenuation(bool bFar) const { return bFar ? FarAttenuation : NearAttenuation; }
};
