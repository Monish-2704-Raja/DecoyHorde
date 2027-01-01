// Decoy: Horde Protocol

#include "DecoyFx.h"
#include "DecoyAssets.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

ADecoyFx::ADecoyFx()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(RootComponent);
	Flash->SetLightColor(FLinearColor(1.0f, 0.68f, 0.35f));
	Flash->SetAttenuationRadius(1400.0f);
	Flash->SetCastShadows(false);
	Flash->SetVisibility(false);
}

ADecoyFx* ADecoyFx::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	TActorIterator<ADecoyFx> It(World);
	return It ? *It : World->SpawnActor<ADecoyFx>();
}

void ADecoyFx::BeginPlay()
{
	Super::BeginPlay();

	const TCHAR* Materials[] = { TEXT("M_FxSmoke"), TEXT("M_FxBlood"), TEXT("M_FxSpark"), TEXT("M_Concrete"), TEXT("M_Brass"), TEXT("M_FxFire") };
	for (int32 Kind = 0; Kind < static_cast<int32>(EDecoyPuff::Count); ++Kind)
	{
		Puffs[Kind].SetNum(PoolSize);

		UInstancedStaticMeshComponent* Pool = NewObject<UInstancedStaticMeshComponent>(this);
		Pool->SetupAttachment(RootComponent);
		Pool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Pool->SetCastShadow(false);
		Pool->SetNumCustomDataFloats(1);
		const bool bSolid = Kind == static_cast<int32>(EDecoyPuff::Chip);
		const bool bShell = Kind == static_cast<int32>(EDecoyPuff::Shell);
		Pool->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, bShell ? TEXT("/Engine/BasicShapes/Cylinder.Cylinder") : bSolid ? TEXT("/Engine/BasicShapes/Cube.Cube") : TEXT("/Engine/BasicShapes/Plane.Plane")));
		if (UMaterialInterface* Material = UDecoyAssets::Material(this, Materials[Kind]))
		{
			Pool->SetMaterial(0, Material);
		}
		Pool->RegisterComponent();
		TArray<FTransform> Empty;
		Empty.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), PoolSize);
		Pool->AddInstances(Empty, false, true);
		Pools.Add(Pool);
	}
}

ADecoyFx::FPuff& ADecoyFx::Add(EDecoyPuff Kind)
{
	const int32 Index = static_cast<int32>(Kind);
	FPuff& Puff = Puffs[Index][NextPuff[Index]];
	NextPuff[Index] = (NextPuff[Index] + 1) % PoolSize;
	Puff = FPuff();
	Puff.Rotation = FRotator(FMath::FRandRange(0.0f, 360.0f), FMath::FRandRange(0.0f, 360.0f), FMath::FRandRange(0.0f, 360.0f));
	return Puff;
}

void ADecoyFx::MuzzleFlash(const FVector& Muzzle, const FVector& Direction, bool bBig)
{
	Flash->SetWorldLocation(Muzzle + Direction * 30.0f);
	Flash->SetIntensity(bBig ? 20000.0f : 10000.0f);
	Flash->SetVisibility(true);
	FlashLeft = bBig ? 0.07f : 0.05f;
	FlashTotal = 0.0f;
	Flash->SetAttenuationRadius(1400.0f);

	for (int32 i = 0; i < (bBig ? 7 : 4); ++i)
	{
		FPuff& Puff = Add(EDecoyPuff::Smoke);
		Puff.Location = Muzzle + Direction * (8.0f * i);
		Puff.Velocity = Direction * FMath::FRandRange(40.0f, bBig ? 260.0f : 150.0f) + FMath::VRand() * 14.0f + FVector(0.0, 0.0, 16.0);
		Puff.Life = FMath::FRandRange(0.7f, 1.5f);
		Puff.StartSize = 5.0f;
		Puff.EndSize = bBig ? 60.0f : 36.0f;
		Puff.Drag = 3.5f;
		Puff.Alpha = bBig ? 0.35f : 0.24f;
	}
}

void ADecoyFx::EjectShell(const FVector& Location, const FVector& Right, const FVector& Inherit, bool bBig)
{
	FPuff& Puff = Add(EDecoyPuff::Shell);
	Puff.Location = Location;
	Puff.Velocity = Inherit + Right * FMath::FRandRange(110.0f, 180.0f) + FVector(0.0, 0.0, FMath::FRandRange(110.0f, 170.0f));
	Puff.Spin = FRotator(FMath::FRandRange(400.0f, 1100.0f), 300.0f, FMath::FRandRange(-600.0f, 600.0f));
	Puff.Life = 6.0f;
	Puff.StartSize = Puff.EndSize = bBig ? 2.0f : 1.0f;
	Puff.Gravity = 980.0f;
}

void ADecoyFx::BulletImpact(const FHitResult& Hit, const FVector& Direction)
{
	const FVector Bounce = FMath::GetReflectionVector(Direction, Hit.ImpactNormal);
	for (int32 i = 0; i < 4; ++i)
	{
		FPuff& Spark = Add(EDecoyPuff::Spark);
		Spark.Location = Hit.ImpactPoint + Hit.ImpactNormal * 2.0f;
		Spark.Velocity = FMath::VRandCone(Bounce, 0.7f) * FMath::FRandRange(150.0f, 480.0f);
		Spark.Life = FMath::FRandRange(0.12f, 0.35f);
		Spark.StartSize = 2.2f;
		Spark.EndSize = 0.4f;
		Spark.Gravity = 700.0f;
	}
	for (int32 i = 0; i < 4; ++i)
	{
		FPuff& Chip = Add(EDecoyPuff::Chip);
		Chip.Location = Hit.ImpactPoint + Hit.ImpactNormal * 2.0f;
		Chip.Velocity = FMath::VRandCone(Hit.ImpactNormal, 0.9f) * FMath::FRandRange(70.0f, 230.0f);
		Chip.Spin = FRotator(500.0f, 300.0f, 200.0f);
		Chip.Life = 1.4f;
		Chip.StartSize = FMath::FRandRange(0.6f, 1.8f);
		Chip.EndSize = Chip.StartSize * 0.6f;
		Chip.Gravity = 980.0f;
	}
	FPuff& Dust = Add(EDecoyPuff::Smoke);
	Dust.Location = Hit.ImpactPoint + Hit.ImpactNormal * 6.0f;
	Dust.Velocity = Hit.ImpactNormal * 50.0f;
	Dust.Life = 0.9f;
	Dust.StartSize = 6.0f;
	Dust.EndSize = 34.0f;
	Dust.Drag = 2.0f;
	Dust.Alpha = 0.3f;

	if (UMaterialInterface* Hole = UDecoyAssets::Material(this, TEXT("M_DecalBullet")))
	{
		UGameplayStatics::SpawnDecalAtLocation(this, Hole, FVector(4.0, 2.8, 2.8), Hit.ImpactPoint, (-Hit.ImpactNormal).Rotation(), 30.0f);
	}
	UDecoyAssets::PlayAt(this, TEXT("S_Impact"), 3, Hit.ImpactPoint, 0.5f);
}

void ADecoyFx::BloodHit(const FVector& Location, const FVector& Direction, bool bHeadshot)
{
	for (int32 i = 0; i < (bHeadshot ? 14 : 8); ++i)
	{
		FPuff& Puff = Add(EDecoyPuff::Blood);
		Puff.Location = Location;
		const bool bMist = i % 3 == 0;
		Puff.Velocity = FMath::VRandCone(Direction + FVector(0.0, 0.0, 0.25), bHeadshot ? 0.9f : 0.6f) * FMath::FRandRange(60.0f, bMist ? 130.0f : 340.0f);
		Puff.Life = bMist ? 0.5f : FMath::FRandRange(0.35f, 0.8f);
		Puff.StartSize = bMist ? 8.0f : FMath::FRandRange(2.0f, 6.0f);
		Puff.EndSize = bMist ? 38.0f : Puff.StartSize * 0.8f;
		Puff.Gravity = bMist ? 60.0f : 900.0f;
		Puff.Alpha = bMist ? 0.5f : 1.0f;
	}

	// splatter on whatever is behind, and on the ground
	FCollisionObjectQueryParams Static(ECC_WorldStatic);
	FHitResult Hit;
	if (UMaterialInterface* Splat = UDecoyAssets::Material(this, TEXT("M_DecalBlood")))
	{
		const FVector Ends[] = { Location + Direction * 260.0f, Location + FVector(Direction.X * 60.0, Direction.Y * 60.0, -260.0) };
		for (const FVector& End : Ends)
		{
			if (GetWorld()->LineTraceSingleByObjectType(Hit, Location, End, Static))
			{
				const float Size = FMath::FRandRange(22.0f, bHeadshot ? 60.0f : 38.0f);
				FRotator Rotation = (-Hit.ImpactNormal).Rotation();
				Rotation.Roll = FMath::FRandRange(0.0f, 360.0f);
				UGameplayStatics::SpawnDecalAtLocation(this, Splat, FVector(8.0, Size, Size), Hit.ImpactPoint, Rotation, 45.0f);
			}
		}
	}
	UDecoyAssets::PlayAt(this, TEXT("S_Flesh"), 3, Location, bHeadshot ? 1.0f : 0.75f);
}

void ADecoyFx::Explosion(const FVector& Center)
{
	Flash->SetWorldLocation(Center + FVector(0.0, 0.0, 60.0));
	FlashPeak = 90000.0f;
	Flash->SetIntensity(FlashPeak);
	Flash->SetAttenuationRadius(2600.0f);
	Flash->SetVisibility(true);
	FlashLeft = FlashTotal = 0.55f;

	for (int32 i = 0; i < 16; ++i)
	{
		FPuff& Ball = Add(EDecoyPuff::Fire);
		Ball.Location = Center + FMath::VRand() * 35.0f;
		Ball.Velocity = FMath::VRand() * FMath::FRandRange(80.0f, 420.0f) + FVector(0.0, 0.0, 190.0);
		Ball.Drag = 3.2f;
		Ball.Life = FMath::FRandRange(0.35f, 0.85f);
		Ball.StartSize = FMath::FRandRange(50.0f, 90.0f);
		Ball.EndSize = FMath::FRandRange(190.0f, 320.0f);
	}
	for (int32 i = 0; i < 16; ++i)
	{
		FPuff& Cloud = Add(EDecoyPuff::Smoke);
		Cloud.Location = Center + FMath::VRand() * 60.0f + FVector(0.0, 0.0, 40.0);
		Cloud.Velocity = FMath::VRand() * FMath::FRandRange(40.0f, 260.0f) + FVector(0.0, 0.0, FMath::FRandRange(80.0f, 240.0f));
		Cloud.Drag = 1.3f;
		Cloud.Life = FMath::FRandRange(2.0f, 4.5f);
		Cloud.StartSize = 90.0f;
		Cloud.EndSize = FMath::FRandRange(300.0f, 520.0f);
		Cloud.Alpha = 0.55f;
	}
	for (int32 i = 0; i < 30; ++i)
	{
		FPuff& Spark = Add(EDecoyPuff::Spark);
		Spark.Location = Center;
		Spark.Velocity = FMath::VRand() * FMath::FRandRange(300.0f, 1300.0f) + FVector(0.0, 0.0, 250.0);
		Spark.Life = FMath::FRandRange(0.4f, 1.3f);
		Spark.StartSize = 4.5f;
		Spark.EndSize = 0.8f;
		Spark.Gravity = 800.0f;
	}
	for (int32 i = 0; i < 20; ++i)
	{
		FPuff& Chip = Add(EDecoyPuff::Chip);
		Chip.Location = Center;
		Chip.Velocity = FMath::VRand() * FMath::FRandRange(200.0f, 800.0f) + FVector(0.0, 0.0, 300.0);
		Chip.Spin = FRotator(700.0f, 500.0f, 300.0f);
		Chip.Life = 3.5f;
		Chip.StartSize = Chip.EndSize = FMath::FRandRange(3.0f, 10.0f);
		Chip.Gravity = 980.0f;
	}

	FHitResult Floor;
	UMaterialInterface* Scorch = UDecoyAssets::Material(this, TEXT("M_DecalScorch"));
	if (Scorch && GetWorld()->LineTraceSingleByObjectType(Floor, Center, Center - FVector(0.0, 0.0, 250.0), FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		UGameplayStatics::SpawnDecalAtLocation(this, Scorch, FVector(30.0, 170.0, 170.0), Floor.ImpactPoint, FRotator(-90.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), 0.0f);
	}
}

void ADecoyFx::Smoke(const FVector& Location, float Alpha, float Size)
{
	FPuff& Puff = Add(EDecoyPuff::Smoke);
	Puff.Location = Location + FMath::VRand() * 4.0f;
	Puff.Velocity = FVector(FMath::FRandRange(-12.0f, 12.0f), FMath::FRandRange(-12.0f, 12.0f), FMath::FRandRange(50.0f, 85.0f));
	Puff.Life = FMath::FRandRange(1.6f, 2.6f);
	Puff.StartSize = Size * 0.3f;
	Puff.EndSize = Size * 1.7f;
	Puff.Alpha = Alpha;
}

void ADecoyFx::Ember(const FVector& Location)
{
	FPuff& Spark = Add(EDecoyPuff::Spark);
	Spark.Location = Location + FMath::VRand() * 10.0f;
	Spark.Velocity = FVector(FMath::FRandRange(-45.0f, 45.0f), FMath::FRandRange(-45.0f, 45.0f), FMath::FRandRange(70.0f, 170.0f));
	Spark.Life = FMath::FRandRange(0.7f, 1.6f);
	Spark.StartSize = 1.1f;
	Spark.EndSize = 0.3f;
	Spark.Gravity = -20.0f;
}

void ADecoyFx::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (FlashLeft > 0.0f)
	{
		FlashLeft -= DeltaSeconds;
		if (FlashTotal > 0.0f)
		{
			// an explosion dies down; a shot is simply on or off
			Flash->SetIntensity(FlashPeak * FMath::Square(FMath::Max(FlashLeft, 0.0f) / FlashTotal));
		}
		if (FlashLeft <= 0.0f)
		{
			Flash->SetVisibility(false);
		}
	}

	FVector Eye = FVector::ZeroVector;
	FRotator View = FRotator::ZeroRotator;
	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->GetPlayerViewPoint(Eye, View);
	}

	for (int32 Kind = 0; Kind < Pools.Num(); ++Kind)
	{
		bool bDirty = false;
		TArray<FTransform> Transforms;
		Transforms.Reserve(PoolSize);
		const bool bSolid = Kind == static_cast<int32>(EDecoyPuff::Chip) || Kind == static_cast<int32>(EDecoyPuff::Shell);

		for (int32 i = 0; i < PoolSize; ++i)
		{
			FPuff& Puff = Puffs[Kind][i];
			if (Puff.Life <= 0.0f)
			{
				Transforms.Emplace(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
				continue;
			}
			bDirty = true;
			Puff.Age += DeltaSeconds;
			if (Puff.Age >= Puff.Life)
			{
				Puff.Life = 0.0f;
				Transforms.Emplace(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
				continue;
			}

			Puff.Velocity *= FMath::Max(0.0f, 1.0f - Puff.Drag * DeltaSeconds);
			Puff.Velocity.Z -= Puff.Gravity * DeltaSeconds;
			const FVector Next = Puff.Location + Puff.Velocity * DeltaSeconds;
			if (bSolid && !Puff.Velocity.IsNearlyZero())
			{
				FHitResult Hit;
				if (GetWorld()->LineTraceSingleByObjectType(Hit, Puff.Location, Next, FCollisionObjectQueryParams(ECC_WorldStatic)))
				{
					Puff.Location = Hit.ImpactPoint + Hit.ImpactNormal * 0.6f;
					Puff.Velocity = FMath::GetReflectionVector(Puff.Velocity, Hit.ImpactNormal) * 0.35f;
					if (!Puff.bSounded && Kind == static_cast<int32>(EDecoyPuff::Shell))
					{
						Puff.bSounded = true;
						UDecoyAssets::PlayAt(this, TEXT("S_Shell"), 2, Puff.Location, 0.35f);
					}
					if (Puff.Velocity.Size() < 30.0f)
					{
						Puff.Velocity = FVector::ZeroVector;
						Puff.Spin = FRotator::ZeroRotator;
						Puff.Gravity = 0.0f;
						Puff.Rotation = FRotator(90.0f, Puff.Rotation.Yaw, 0.0f);
					}
				}
				else
				{
					Puff.Location = Next;
				}
			}
			else
			{
				Puff.Location = Next;
			}
			Puff.Rotation += Puff.Spin * DeltaSeconds;

			const float T = Puff.Age / Puff.Life;
			const float Size = FMath::Lerp(Puff.StartSize, Puff.EndSize, FMath::Sqrt(T)) / 100.0f;
			if (Kind == static_cast<int32>(EDecoyPuff::Shell))
			{
				Transforms.Emplace(Puff.Rotation.Quaternion(), Puff.Location, FVector(0.9, 0.9, 2.1) * Size);
			}
			else if (bSolid)
			{
				Transforms.Emplace(Puff.Rotation.Quaternion(), Puff.Location, FVector(Size, Size * 0.7, Size * 0.5));
			}
			else
			{
				// the plane faces the camera; sparks stretch along their path
				const FVector ToEye = (Eye - Puff.Location).GetSafeNormal();
				const bool bSpark = Kind == static_cast<int32>(EDecoyPuff::Spark);
				const FVector Along = bSpark ? Puff.Velocity.GetSafeNormal() : View.RotateVector(FVector(0.0, FMath::Cos(Puff.Rotation.Roll), FMath::Sin(Puff.Rotation.Roll)));
				const FQuat Facing = FRotationMatrix::MakeFromZX(ToEye, Along).ToQuat();
				Transforms.Emplace(Facing, Puff.Location, FVector(Size * (bSpark ? 5.0f : 1.0f), Size, Size));
				Pools[Kind]->SetCustomDataValue(i, 0, Puff.Alpha * FMath::Square(1.0f - T), false);
			}
		}
		if (bDirty || Pools[Kind]->IsVisible())
		{
			Pools[Kind]->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
			Pools[Kind]->SetVisibility(bDirty);
		}
	}
}
