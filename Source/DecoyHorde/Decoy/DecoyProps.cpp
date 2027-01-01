// Decoy: Horde Protocol

#include "DecoyProps.h"
#include "DecoyAssets.h"
#include "DecoyHorde.h"
#include "DecoyPlayerCharacter.h"
#include "ShooterWeapon.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

ADecoyLamp::ADecoyLamp()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Light = CreateDefaultSubobject<USpotLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	Light->SetIntensityUnits(ELightUnits::Candelas);

	Cone = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cone"));
	Cone->SetupAttachment(RootComponent);
	Cone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cone->SetCastShadow(false);

	Bulb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bulb"));
	Bulb->SetupAttachment(RootComponent);
	Bulb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bulb->SetCastShadow(false);
}

void ADecoyLamp::BeginPlay()
{
	Super::BeginPlay();
	Random.Initialize(GetTypeHash(GetName()));
	BaseIntensity = Light->Intensity;
	for (UStaticMeshComponent* Part : { Cone.Get(), Bulb.Get() })
	{
		if (Part->GetStaticMesh() && Part->GetMaterial(0))
		{
			Glow.Add(Part->CreateDynamicMaterialInstance(0));
		}
	}
	if (bBuzz)
	{
		if (USoundBase* Buzz = UDecoyAssets::Sound(this, TEXT("S_BuzzLoop")))
		{
			UGameplayStatics::SpawnSoundAttached(Buzz, RootComponent, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, false, 0.5f, 1.0f, 0.0f, UDecoyAssets::Get(this)->GetAttenuation(false));
		}
	}
	SetActorTickEnabled(Fault > 0.0f);
}

void ADecoyLamp::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextChange)
	{
		return;
	}

	// mostly on, with bursts of dropouts
	if (Random.FRand() < Fault)
	{
		Level = Random.FRandRange(0.02f, 0.7f);
		NextChange = Now + Random.FRandRange(0.03f, 0.12f);
	}
	else
	{
		Level = Random.FRandRange(0.92f, 1.0f);
		NextChange = Now + Random.FRandRange(0.1f, 1.6f) * (1.1f - Fault);
	}
	Light->SetIntensity(BaseIntensity * Level);
	for (UMaterialInstanceDynamic* Material : Glow)
	{
		Material->SetScalarParameterValue(FName("Level"), Level);
	}
}

ADecoyRain::ADecoyRain()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	auto Make = [this](const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* Result = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Result->SetupAttachment(RootComponent);
		Result->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Result->SetCastShadow(false);
		Result->SetNumCustomDataFloats(1);
		return Result;
	};
	Cards = Make(TEXT("Cards"));
	Splashes = Make(TEXT("Splashes"));
}

void ADecoyRain::BeginPlay()
{
	Super::BeginPlay();

	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	Cards->SetStaticMesh(Plane);
	Splashes->SetStaticMesh(Plane);
	Cards->SetMaterial(0, UDecoyAssets::Material(this, TEXT("M_Rain")));
	Splashes->SetMaterial(0, UDecoyAssets::Material(this, TEXT("M_RainSplash")));

	FRandomStream Random(41);
	for (const FBox& Area : Areas)
	{
		const float Hundreds = Area.GetSize().X * Area.GetSize().Y / 1e6f;
		for (int32 i = 0; i < FMath::RoundToInt(Hundreds * CardsPer100); ++i)
		{
			// a card standing upright, 3 m wide and 9 m tall, turned at random
			const FVector At(Random.FRandRange(Area.Min.X, Area.Max.X), Random.FRandRange(Area.Min.Y, Area.Max.Y), Area.Min.Z + 440.0);
			const FQuat Turn = FRotator(0.0f, Random.FRandRange(0.0f, 360.0f), 0.0f).Quaternion() * FRotator(0.0f, 0.0f, 90.0f).Quaternion();
			const int32 Index = Cards->AddInstance(FTransform(Turn, At, FVector(3.0, 9.0, 1.0)), true);
			Cards->SetCustomDataValue(Index, 0, Random.FRand(), false);
		}
		for (int32 i = 0; i < FMath::RoundToInt(Hundreds * SplashesPer100); ++i)
		{
			const FVector At(Random.FRandRange(Area.Min.X, Area.Max.X), Random.FRandRange(Area.Min.Y, Area.Max.Y), Area.Min.Z + 1.2);
			const int32 Index = Splashes->AddInstance(FTransform(FRotator(0.0f, Random.FRandRange(0.0f, 360.0f), 0.0f), At, FVector(Random.FRandRange(0.06f, 0.13f))), true);
			Splashes->SetCustomDataValue(Index, 0, Random.FRand(), false);
		}
	}
}

ADecoyPickup::ADecoyPickup()
{
	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	RootComponent = Trigger;
	Trigger->SetSphereRadius(130.0f);
	Trigger->SetCollisionProfileName(FName("OverlapAllDynamic"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ADecoyPickup::NotifyActorBeginOverlap(AActor* Other)
{
	Super::NotifyActorBeginOverlap(Other);

	ADecoyPlayerCharacter* Player = Cast<ADecoyPlayerCharacter>(Other);
	if (Player && !Player->IsDead() && WeaponClass)
	{
		UE_LOG(LogDecoyHorde, Log, TEXT("ROUND picked up %s"), *WeaponClass->GetName());
		UDecoyAssets::Play2D(this, TEXT("S_ShotgunReload"), 0, 1.0f);
		Player->AddWeaponClass(WeaponClass);
		Destroy();
	}
}
