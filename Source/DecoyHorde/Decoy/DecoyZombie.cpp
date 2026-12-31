// Decoy: Horde Protocol

#include "DecoyZombie.h"
#include "DecoyHorde.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

ADecoyZombie::ADecoyZombie()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 90.0f);

	// bullets pass the capsule and hit the body, so that we know which bone was hit
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	GetMesh()->SetCollisionProfileName(FName("CharacterMesh"));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -90.0f), FRotator(0.0f, -90.0f, 0.0f));

	// hit bones must follow the animation even when the zombie is off screen
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 240.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = 120.0f;
}

bool ADecoyZombie::IsStaggered() const
{
	return !bDead && GetWorld() && GetWorld()->GetTimeSeconds() < StaggerEndTime;
}

float ADecoyZombie::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	FName Bone = NAME_None;
	FVector Impulse = FVector::ZeroVector;
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& Point = static_cast<const FPointDamageEvent&>(DamageEvent);
		Bone = Point.HitInfo.BoneName;
		Impulse = Point.ShotDirection * 6000.0f;
	}

	const bool bHeadshot = HeadBones.Contains(Bone);
	Health = bHeadshot ? 0.0f : FMath::Max(0.0f, Health - Applied);

	UE_LOG(LogDecoyHorde, Log, TEXT("%s took %.0f damage on %s, health %.0f%s"), *GetName(), Applied, *Bone.ToString(), Health, bHeadshot ? TEXT(" (headshot)") : TEXT(""));

	if (Health <= 0.0f)
	{
		Die(Impulse, Bone);
	}
	else
	{
		Stagger();
	}

	return Applied;
}

void ADecoyZombie::Stagger()
{
	StaggerEndTime = GetWorld()->GetTimeSeconds() + StaggerTime;
	GetCharacterMovement()->StopMovementImmediately();

	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (Anim && StaggerAnims.Num() > 0)
	{
		if (UAnimSequence* Sequence = StaggerAnims[FMath::RandRange(0, StaggerAnims.Num() - 1)])
		{
			Anim->PlaySlotAnimationAsDynamicMontage(Sequence, AnimSlot, 0.1f, 0.2f);
		}
	}
}

void ADecoyZombie::Die(const FVector& Impulse, FName Bone)
{
	bDead = true;

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	GetMesh()->SetCollisionProfileName(FName("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
	if (!Impulse.IsNearlyZero())
	{
		GetMesh()->AddImpulse(Impulse, Bone);
	}

	SetLifeSpan(BodyLifetime);
}
