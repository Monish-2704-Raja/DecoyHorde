// Decoy: Horde Protocol

#include "DecoyInteract.h"
#include "DecoyAssets.h"
#include "DecoyFx.h"
#include "DecoyHorde.h"
#include "DecoyNoise.h"
#include "DecoyPlayerCharacter.h"
#include "DecoyRound.h"
#include "DecoyZombie.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

// ---------- car

ADecoyCar::ADecoyCar()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Lower = CreateDefaultSubobject<UBoxComponent>(TEXT("Lower"));
	Lower->SetupAttachment(RootComponent);
	Cabin = CreateDefaultSubobject<UBoxComponent>(TEXT("Cabin"));
	Cabin->SetupAttachment(RootComponent);
	for (UBoxComponent* Part : { Lower.Get(), Cabin.Get() })
	{
		Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Part->SetCollisionObjectType(ECC_WorldStatic);
		Part->SetCollisionResponseToAllChannels(ECR_Block);
		// bullets and sight go by the shell that can be seen
		Part->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Part->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Part->SetCanEverAffectNavigation(true);
		Part->SetGenerateOverlapEvents(false);
		Part->CanCharacterStepUpOn = ECB_No;
	}

	auto Make = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetCollisionProfileName(FName("BlockAll"));
		return Part;
	};
	Body = Make(TEXT("Body"));
	Glass = Make(TEXT("Glass"));
	Wheel0 = Make(TEXT("Wheel0"));
	Wheel1 = Make(TEXT("Wheel1"));
	Wheel2 = Make(TEXT("Wheel2"));
	Wheel3 = Make(TEXT("Wheel3"));
}

FVector ADecoyCar::NearestPoint(const FVector& From) const
{
	const FTransform Place = Lower->GetComponentTransform();
	const FVector Extent = Lower->GetUnscaledBoxExtent();
	return Place.TransformPosition(FBox(-Extent, Extent).GetClosestPointTo(Place.InverseTransformPosition(From)));
}

void ADecoyCar::Use(ADecoyPlayerCharacter& Player)
{
	if (!CanUse())
	{
		return;
	}
	bAlarmWorks = false;
	AlarmLeft = AlarmTime;
	NextNoise = 0.0;
	SetActorTickEnabled(true);
	UE_LOG(LogDecoyHorde, Log, TEXT("ROUND car alarm at %s"), *GetActorLocation().ToCompactString());

	const FVector Extent = Lower->GetScaledBoxExtent();
	for (const float End : { 1.0f, -1.0f })
	{
		UPointLightComponent* Blinker = NewObject<UPointLightComponent>(this);
		Blinker->SetupAttachment(Lower);
		Blinker->RegisterComponent();
		Blinker->SetRelativeLocation(FVector(End * (Extent.X + 18.0), 0.0, 10.0));
		Blinker->SetIntensityUnits(ELightUnits::Candelas);
		Blinker->SetIntensity(60.0f);
		Blinker->SetAttenuationRadius(700.0f);
		Blinker->SetLightColor(FLinearColor(1.0f, 0.38f, 0.05f));
		Blinker->SetCastShadows(false);
		Blinker->SetVolumetricScatteringIntensity(2.5f);
		Blinkers.Add(Blinker);
	}
	if (USoundBase* Sound = UDecoyAssets::Sound(this, TEXT("S_CarAlarmLoop")))
	{
		Horn = UGameplayStatics::SpawnSoundAttached(Sound, RootComponent, NAME_None, FVector(0.0, 0.0, 80.0), EAttachLocation::KeepRelativeOffset, false, 0.9f, 1.0f, 0.0f, UDecoyAssets::Get(this)->GetAttenuation(true));
	}
	if (ADecoyRound* Round = ADecoyRound::Get(this))
	{
		Round->OnAlarm(GetActorLocation(), AlarmTime);
	}
}

void ADecoyCar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AlarmLeft -= DeltaSeconds;
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bLit = FMath::Frac(Now * 2.2) < 0.5;
	for (UPointLightComponent* Blinker : Blinkers)
	{
		Blinker->SetVisibility(bLit && AlarmLeft > 0.0f);
	}
	if (AlarmLeft <= 0.0f)
	{
		if (Horn)
		{
			Horn->FadeOut(0.15f, 0.0f);
		}
		SetActorTickEnabled(false);
		return;
	}
	if (Now >= NextNoise)
	{
		NextNoise = Now + 1.2;
		DecoyNoise::Report(GetWorld(), GetActorLocation(), AlarmRange, EDecoyNoise::Alarm);
	}
}

// ---------- barrel

ADecoyBarrel::ADecoyBarrel()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionProfileName(FName("BlockAll"));
}

float ADecoyBarrel::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bBlown || Damage <= 0.0f)
	{
		return 0.0f;
	}
	Health -= Damage;
	if (Health <= 0.0f)
	{
		bBlown = true;
		Shooter = EventInstigator;
		// a chain goes off one after the other
		GetWorldTimerManager().SetTimer(Fuse, this, &ADecoyBarrel::Explode, FMath::FRandRange(0.06f, 0.2f), false);
	}
	return Damage;
}

void ADecoyBarrel::Explode()
{
	const FVector Center = GetActorLocation() + FVector(0.0, 0.0, 50.0);
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
	UE_LOG(LogDecoyHorde, Log, TEXT("ROUND barrel blew up at %s"), *Center.ToCompactString());

	if (ADecoyFx* Fx = ADecoyFx::Get(this))
	{
		Fx->Explosion(Center);
	}
	UDecoyAssets::PlayAt(this, TEXT("S_Explosion"), 0, Center, 1.0f, true);

	auto Behind = [&](const FVector& Point, const AActor* Other)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DecoyBlast), true, this);
		Params.AddIgnoredActor(Other);
		for (TActorIterator<APawn> It(GetWorld()); It; ++It)
		{
			Params.AddIgnoredActor(*It);
		}
		return GetWorld()->LineTraceTestByChannel(Center, Point, ECC_Visibility, Params);
	};
	auto Share = [&](const AActor* Other) { return 1.0f - FMath::Clamp(FVector::Dist(Other->GetActorLocation(), Center) / BlastRadius, 0.0f, 1.0f); };

	for (TActorIterator<ADecoyZombie> It(GetWorld()); It; ++It)
	{
		const float Near = Share(*It);
		if (!It->IsDead() && Near > 0.0f && !Behind(It->GetActorLocation(), *It))
		{
			It->Blast(Center, 60.0f + 160.0f * Near, Shooter);
		}
	}
	for (TActorIterator<ADecoyBarrel> It(GetWorld()); It; ++It)
	{
		if (*It != this && Share(*It) > 0.35f)
		{
			It->TakeDamage(100.0f, FDamageEvent(), Shooter, this);
		}
	}
	if (ADecoyPlayerCharacter* Player = Cast<ADecoyPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		const float Near = Share(Player);
		if (Near > 0.0f && !Behind(Player->GetActorLocation(), Player))
		{
			Player->TakeDamage(12.0f + 45.0f * Near, FDamageEvent(), nullptr, this);
		}
		Player->Shake(FMath::GetMappedRangeValueClamped(FVector2f(300.0f, 2500.0f), FVector2f(6.0f, 0.6f), static_cast<float>(FVector::Dist(Player->GetActorLocation(), Center))));
	}
	DecoyNoise::Report(GetWorld(), Center, 4000.0f, EDecoyNoise::Gunshot);
	if (ADecoyRound* Round = ADecoyRound::Get(this))
	{
		Round->OnLoudNoise(Center);
	}
	SetLifeSpan(0.5f);
}

// ---------- generator

ADecoyGenerator::ADecoyGenerator()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	UseRange = 190.0f;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionProfileName(FName("BlockAll"));

	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(RootComponent);
	Lamp->SetRelativeLocation(FVector(0.0, -75.0, 165.0));
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(4.0f);
	Lamp->SetAttenuationRadius(600.0f);
	Lamp->SetLightColor(FLinearColor(1.0f, 0.06f, 0.03f));
	Lamp->SetCastShadows(false);
	Lamp->SetVolumetricScatteringIntensity(2.0f);
}

bool ADecoyGenerator::CanUse() const
{
	const ADecoyRound* Round = ADecoyRound::Get(this);
	return !bRunning && Round && Round->GetPhase() == EDecoyPhase::Playing;
}

void ADecoyGenerator::Use(ADecoyPlayerCharacter& Player)
{
	if (!CanUse())
	{
		return;
	}
	bRunning = true;
	NoiseUntil = GetWorld()->GetTimeSeconds() + 14.0;
	SetActorTickEnabled(true);
	Lamp->SetLightColor(FLinearColor(0.15f, 1.0f, 0.25f));
	Lamp->SetIntensity(5.0f);
	UDecoyAssets::PlayAt(this, TEXT("S_GeneratorStart"), 0, GetActorLocation(), 1.0f, true);
	if (USoundBase* Sound = UDecoyAssets::Sound(this, TEXT("S_GeneratorLoop")))
	{
		UGameplayStatics::SpawnSoundAttached(Sound, RootComponent, NAME_None, FVector(0.0, 0.0, 80.0), EAttachLocation::KeepRelativeOffset, false, 0.9f, 1.0f, 0.0f, UDecoyAssets::Get(this)->GetAttenuation(true));
	}
	if (ADecoyRound* Round = ADecoyRound::Get(this))
	{
		Round->OnGenerator(GetActorLocation());
	}
}

void ADecoyGenerator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	const ADecoyRound* Round = ADecoyRound::Get(this);
	if (Now >= NextNoise && Round && (Round->GetStage() == 3 || (Round->GetStage() < 3 && Now < NoiseUntil)))
	{
		NextNoise = Now + 2.0;
		DecoyNoise::Report(GetWorld(), GetActorLocation(), 6000.0f, EDecoyNoise::Alarm);
	}
	if (Now >= NextPuff)
	{
		NextPuff = Now + 0.22;
		if (ADecoyFx* Fx = ADecoyFx::Get(this))
		{
			Fx->Smoke(GetActorTransform().TransformPosition(FVector(70.0, 0.0, 190.0)), 0.16f, 46.0f);
		}
	}
}

// ---------- gate

ADecoyRollGate::ADecoyRollGate()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(FName("BlockAll"));
}

void ADecoyRollGate::Open(float Seconds)
{
	if (Speed <= 0.0f)
	{
		Closed = GetActorLocation();
		Speed = 1.0f / FMath::Max(Seconds, 0.1f);
		SetActorTickEnabled(true);
	}
}

void ADecoyRollGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Up = FMath::Min(1.0f, Up + Speed * DeltaSeconds);
	SetActorLocation(Closed + FVector(0.0, 0.0, Lift * Up));
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now >= NextClank)
	{
		NextClank = Now + 0.5;
		UDecoyAssets::PlayAt(this, TEXT("S_GateClank"), 2, Closed + FVector(0.0, 0.0, 150.0), 0.9f, true);
	}
	if (Up >= 1.0f)
	{
		SetActorTickEnabled(false);
	}
}

// ---------- fire

ADecoyFire::ADecoyFire()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0.0, 0.0, 45.0));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(55.0f);
	Light->SetAttenuationRadius(1100.0f);
	Light->SetLightColor(FLinearColor(1.0f, 0.36f, 0.08f));
	Light->SetSourceRadius(14.0f);
	Light->SetCastShadows(false);
	Light->SetVolumetricScatteringIntensity(1.6f);

	auto Make = [this](const TCHAR* Name, float Yaw)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(RootComponent);
		Part->SetRelativeLocationAndRotation(FVector(0.0, 0.0, 38.0), FRotator(0.0f, Yaw, 90.0f));
		Part->SetRelativeScale3D(FVector(0.55, 0.95, 1.0));
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		return Part;
	};
	FlameA = Make(TEXT("FlameA"), 0.0f);
	FlameB = Make(TEXT("FlameB"), 90.0f);
}

void ADecoyFire::BeginPlay()
{
	Super::BeginPlay();
	Base = Light->Intensity;
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	for (UStaticMeshComponent* Part : { FlameA.Get(), FlameB.Get() })
	{
		Part->SetStaticMesh(Plane);
		Part->SetMaterial(0, UDecoyAssets::Material(this, TEXT("M_Fire")));
	}
	if (USoundBase* Sound = UDecoyAssets::Sound(this, TEXT("S_FireLoop")))
	{
		UGameplayStatics::SpawnSoundAttached(Sound, RootComponent, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, false, 0.7f, 1.0f, 0.0f, UDecoyAssets::Get(this)->GetAttenuation(false));
	}
}

void ADecoyFire::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float T = GetWorld()->GetTimeSeconds() + GetUniqueID() % 97;
	Light->SetIntensity(Base * (0.82f + 0.12f * FMath::Sin(T * 11.0f) + 0.09f * FMath::Sin(T * 23.7f) + 0.08f * FMath::Sin(T * 5.3f)));
	if (T >= NextPuff)
	{
		NextPuff = T + FMath::FRandRange(0.35f, 0.7f);
		const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
		ADecoyFx* Fx = Player && FVector::DistSquared(Player->GetActorLocation(), GetActorLocation()) < FMath::Square(3000.0) ? ADecoyFx::Get(this) : nullptr;
		if (Fx)
		{
			Fx->Smoke(GetActorLocation() + FVector(0.0, 0.0, 85.0), 0.1f, 60.0f);
			Fx->Ember(GetActorLocation() + FVector(0.0, 0.0, 40.0));
		}
	}
}
