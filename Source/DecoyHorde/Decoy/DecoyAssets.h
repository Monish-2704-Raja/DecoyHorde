// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DecoyAssets.generated.h"

class USoundBase;
class UMaterialInterface;
class UStaticMesh;
class USoundAttenuation;
class UAudioComponent;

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

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	static UDecoyAssets* Get(const UObject* WorldContext);

	static USoundBase* Sound(const UObject* WorldContext, const FString& Name);
	static UMaterialInterface* Material(const UObject* WorldContext, const FString& Name);
	static UStaticMesh* Mesh(const UObject* WorldContext, const FString& Name);

	/** Plays a random variation: Name_1 .. Name_Count, or Name if Count is 0 */
	static void PlayAt(const UObject* WorldContext, const FString& Name, int32 Count, const FVector& Location, float Volume = 1.0f, bool bFar = false);
	static void Play2D(const UObject* WorldContext, const FString& Name, int32 Count = 0, float Volume = 1.0f);

	USoundAttenuation* GetAttenuation(bool bFar) const { return bFar ? FarAttenuation : NearAttenuation; }
};
