// Decoy: Horde Protocol

#include "DecoyAssets.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "ShooterWeapon.h"
#include "DecoyHorde.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

void UDecoyAssets::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	auto Make = [this](float Inner, float Falloff)
	{
		USoundAttenuation* Result = NewObject<USoundAttenuation>(this);
		Result->Attenuation.bAttenuate = true;
		Result->Attenuation.bSpatialize = true;
		Result->Attenuation.AttenuationShapeExtents = FVector(Inner, 0.0f, 0.0f);
		Result->Attenuation.FalloffDistance = Falloff;
		Result->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
		Result->Attenuation.dBAttenuationAtMax = -50.0f;
		return Result;
	};
	NearAttenuation = Make(150.0f, 2600.0f);
	FarAttenuation = Make(600.0f, 9000.0f);
}

UDecoyAssets* UDecoyAssets::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UDecoyAssets>() : nullptr;
}

UObject* UDecoyAssets::Find(const TCHAR* Folder, const FString& Name)
{
	const FString Path = FString::Printf(TEXT("/Game/Decoy/%s/%s.%s"), Folder, *Name, *Name);
	if (const TObjectPtr<UObject>* Known = Loaded.Find(Path))
	{
		return *Known;
	}
	UObject* Asset = StaticLoadObject(UObject::StaticClass(), nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Asset)
	{
		UE_LOG(LogDecoyHorde, Warning, TEXT("Missing asset %s"), *Path);
	}
	Loaded.Add(Path, Asset);
	return Asset;
}

void UDecoyAssets::Preload()
{
	const double Start = FPlatformTime::Seconds();
	FARFilter Filter;
	Filter.PackagePaths = { FName("/Game/Decoy/Sounds"), FName("/Game/Decoy/Materials"), FName("/Game/Decoy/Zombies"), FName("/Game/Decoy/Blueprints"), FName("/Game/Characters/Mannequins/Anims/Death") };
	TArray<FAssetData> Found;
	FAssetRegistryModule::GetRegistry().GetAssets(Filter, Found);
	int32 Count = 0;
	for (const FAssetData& Data : Found)
	{
		const FString Path = Data.GetObjectPathString();
		if (!Loaded.Contains(Path))
		{
			UObject* Asset = Data.GetAsset();
			Loaded.Add(Path, Asset);
			++Count;
			if (USoundBase* Noise = Cast<USoundBase>(Asset))
			{
				UGameplayStatics::PrimeSound(Noise);
			}
		}
	}
	UE_LOG(LogDecoyHorde, Log, TEXT("Preloaded %d of %d assets in %.0f ms"), Count, Found.Num(), (FPlatformTime::Seconds() - Start) * 1000.0);
}

USoundBase* UDecoyAssets::Sound(const UObject* WorldContext, const FString& Name)
{
	UDecoyAssets* Assets = Get(WorldContext);
	return Assets ? Cast<USoundBase>(Assets->Find(TEXT("Sounds"), Name)) : nullptr;
}

UMaterialInterface* UDecoyAssets::Material(const UObject* WorldContext, const FString& Name)
{
	UDecoyAssets* Assets = Get(WorldContext);
	return Assets ? Cast<UMaterialInterface>(Assets->Find(TEXT("Materials"), Name)) : nullptr;
}

UStaticMesh* UDecoyAssets::Mesh(const UObject* WorldContext, const FString& Name)
{
	UDecoyAssets* Assets = Get(WorldContext);
	return Assets ? Cast<UStaticMesh>(Assets->Find(TEXT("Meshes"), Name)) : nullptr;
}

void UDecoyAssets::PlayAt(const UObject* WorldContext, const FString& Name, int32 Count, const FVector& Location, float Volume, bool bFar)
{
	const FString Pick = Count > 0 ? FString::Printf(TEXT("%s_%d"), *Name, FMath::RandRange(1, Count)) : Name;
	UDecoyAssets* Assets = Get(WorldContext);
	if (USoundBase* Found = Sound(WorldContext, Pick))
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContext, Found, Location, Volume, FMath::FRandRange(0.94f, 1.06f), 0.0f, Assets->GetAttenuation(bFar));
	}
}

void UDecoyAssets::Play2D(const UObject* WorldContext, const FString& Name, int32 Count, float Volume)
{
	const FString Pick = Count > 0 ? FString::Printf(TEXT("%s_%d"), *Name, FMath::RandRange(1, Count)) : Name;
	if (USoundBase* Found = Sound(WorldContext, Pick))
	{
		UGameplayStatics::PlaySound2D(WorldContext, Found, Volume, Count > 0 ? FMath::FRandRange(0.95f, 1.05f) : 1.0f);
	}
}
