// Decoy: Horde Protocol

#include "DecoyZombie.h"
#include "DecoyHorde.h"
#include "ShooterCharacter.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"

bool ADecoyZombie::bShowDebug = false;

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
	AIControllerClass = AAIController::StaticClass();
	bUseControllerRotationYaw = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.0f, 240.0f, 0.0f);
	Move->MaxWalkSpeed = WanderSpeed;

	// keeps a horde from pushing into one spot
	Move->bUseRVOAvoidance = true;
	Move->AvoidanceConsiderationRadius = 150.0f;
}

void ADecoyZombie::BeginPlay()
{
	Super::BeginPlay();

	HomeLocation = GetActorLocation();
	TargetLocation = HomeLocation;
	SetState(EDecoyZombieState::Wander);
}

void ADecoyZombie::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsDead())
	{
		return;
	}

	AShooterCharacter* Player = FindPlayer();

	// smell works in every calm state
	const bool bCalm = State == EDecoyZombieState::Wander || State == EDecoyZombieState::Investigate || State == EDecoyZombieState::Search;
	if (bCalm && Player && FVector::DistSquared(GetActorLocation(), Player->GetActorLocation()) <= FMath::Square(SmellRadius))
	{
		SetState(EDecoyZombieState::Notice);
	}

	switch (State)
	{
	case EDecoyZombieState::Wander:			TickWander(); break;
	case EDecoyZombieState::Investigate:	TickInvestigate(); break;
	case EDecoyZombieState::Search:			TickSearch(); break;
	case EDecoyZombieState::Notice:			TickNotice(DeltaSeconds, Player); break;
	case EDecoyZombieState::Chase:			TickChase(DeltaSeconds, Player); break;
	case EDecoyZombieState::Hit:			TickHit(); break;
	default: break;
	}

	if (bShowDebug)
	{
		DrawDebug();
	}
}

void ADecoyZombie::SetState(EDecoyZombieState NewState)
{
	if (State != NewState)
	{
		UE_LOG(LogDecoyHorde, Log, TEXT("%s: %s -> %s"), *GetName(),
			*StaticEnum<EDecoyZombieState>()->GetNameStringByValue(static_cast<int64>(State)),
			*StaticEnum<EDecoyZombieState>()->GetNameStringByValue(static_cast<int64>(NewState)));
	}

	const double Now = GetWorld()->GetTimeSeconds();
	State = NewState;
	StateStartTime = Now;
	bAttacking = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	switch (NewState)
	{
	case EDecoyZombieState::Wander:
		Move->MaxWalkSpeed = WanderSpeed;
		CurrentLure = EDecoyNoise::None;
		StopMoving();
		NextStrollTime = Now + FMath::FRandRange(0.5f, 3.0f);
		break;

	case EDecoyZombieState::Investigate:
	{
		Move->MaxWalkSpeed = InvestigateSpeed;

		// spread the horde out a little instead of sending everyone to one point
		FVector Goal = TargetLocation;
		FNavLocation Reachable;
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		if (Nav && Nav->GetRandomReachablePointInRadius(TargetLocation, 150.0f, Reachable))
		{
			Goal = Reachable.Location;
		}
		if (AAIController* AI = GetAI())
		{
			AI->MoveToLocation(Goal, 50.0f, true, true, true);
		}
		break;
	}

	case EDecoyZombieState::Search:
		Move->MaxWalkSpeed = WanderSpeed;
		StopMoving();
		NextStrollTime = Now + 1.0;
		break;

	case EDecoyZombieState::Notice:
		StopMoving();
		break;

	case EDecoyZombieState::Chase:
		Move->MaxWalkSpeed = ChaseSpeed;
		CurrentLure = EDecoyNoise::None;
		LastNearPlayerTime = Now;
		NextRepathTime = 0.0;
		NextPackAlertTime = 0.0;
		break;

	default:
		StopMoving();
		break;
	}
}

double ADecoyZombie::TimeInState() const
{
	return GetWorld()->GetTimeSeconds() - StateStartTime;
}

void ADecoyZombie::TickWander()
{
	if (WanderRadius > 0.0f && !IsMoving() && GetWorld()->GetTimeSeconds() >= NextStrollTime)
	{
		Stroll(HomeLocation, WanderRadius);
		NextStrollTime = GetWorld()->GetTimeSeconds() + FMath::FRandRange(3.0f, 7.0f);
	}
}

void ADecoyZombie::TickInvestigate()
{
	// arrived, or no way to get there
	if (!IsMoving())
	{
		SetState(EDecoyZombieState::Search);
	}
}

void ADecoyZombie::TickSearch()
{
	if (TimeInState() >= SearchTime)
	{
		SetState(EDecoyZombieState::Wander);
	}
	else if (!IsMoving() && GetWorld()->GetTimeSeconds() >= NextStrollTime)
	{
		Stroll(TargetLocation, SearchRadius);
		NextStrollTime = GetWorld()->GetTimeSeconds() + FMath::FRandRange(1.0f, 2.5f);
	}
}

void ADecoyZombie::TickNotice(float DeltaSeconds, const AShooterCharacter* Player)
{
	if (!Player)
	{
		SetState(EDecoyZombieState::Search);
		return;
	}

	TargetLocation = Player->GetActorLocation();
	FaceTowards(TargetLocation, DeltaSeconds);

	if (TimeInState() >= NoticeTime)
	{
		SetState(EDecoyZombieState::Chase);
	}
}

void ADecoyZombie::TickChase(float DeltaSeconds, AShooterCharacter* Player)
{
	if (!Player)
	{
		SetState(EDecoyZombieState::Search);
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	const FVector PlayerLocation = Player->GetActorLocation();
	const float Distance = FVector::Dist(GetActorLocation(), PlayerLocation);

	// far away for long enough: search the last place where the player was close
	if (Distance <= LoseRadius)
	{
		LastNearPlayerTime = Now;
		TargetLocation = PlayerLocation;
	}
	else if (Now - LastNearPlayerTime >= LoseTime)
	{
		SetState(EDecoyZombieState::Investigate);
		return;
	}

	if (Now >= NextPackAlertTime)
	{
		NextPackAlertTime = Now + PackAlertInterval;
		DecoyNoise::Report(GetWorld(), GetActorLocation(), PackAlertRadius, EDecoyNoise::PackAlert);
	}

	if (bAttacking)
	{
		FaceTowards(PlayerLocation, DeltaSeconds);
		if (AttackHitTime > 0.0 && Now >= AttackHitTime)
		{
			AttackHitTime = 0.0;
			LandAttack(Player);
		}
		if (Now >= NextAttackTime)
		{
			bAttacking = false;
		}
		return;
	}

	if (Distance <= AttackRange)
	{
		StopMoving();
		StartAttack();
	}
	else if (Now >= NextRepathTime && !IsMoving())
	{
		// MoveToActor follows the player by itself; ask again only when it stopped
		NextRepathTime = Now + 0.5;
		if (AAIController* AI = GetAI())
		{
			AI->MoveToActor(Player, 40.0f);
		}
	}
}

void ADecoyZombie::TickHit()
{
	if (TimeInState() >= StaggerTime)
	{
		SetState(StateAfterHit);
	}
}

void ADecoyZombie::StartAttack()
{
	const double Now = GetWorld()->GetTimeSeconds();
	bAttacking = true;
	AttackHitTime = Now + AttackWindup;
	NextAttackTime = Now + FMath::Max(AttackInterval, AttackWindup);
	PlayRandom(AttackAnims);
}

void ADecoyZombie::LandAttack(AShooterCharacter* Player)
{
	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const bool bInReach = ToPlayer.SizeSquared() <= FMath::Square(AttackReach);
	const bool bInFront = (ToPlayer.GetSafeNormal2D() | GetActorForwardVector()) > 0.5f;

	// no hits through walls
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DecoyMelee), false, this);
	Params.AddIgnoredActor(Player);
	const bool bBlocked = GetWorld()->LineTraceTestByObjectType(GetActorLocation(), Player->GetActorLocation(), FCollisionObjectQueryParams(ECC_WorldStatic), Params);

	if (bInReach && bInFront && !bBlocked)
	{
		UE_LOG(LogDecoyHorde, Log, TEXT("%s hit the player for %.0f"), *GetName(), AttackDamage);
		UGameplayStatics::ApplyDamage(Player, AttackDamage, GetController(), this, UDamageType::StaticClass());
	}
}

void ADecoyZombie::HearNoise(const FVector& Location, EDecoyNoise Kind)
{
	if (IsDead())
	{
		return;
	}

	const AShooterCharacter* Player = FindPlayer();

	// the pack alert carries the caller's position; what matters is where the player is
	const FVector Source = (Kind == EDecoyNoise::PackAlert && Player) ? Player->GetActorLocation() : Location;

	// a chaser close enough to smell the player does not get distracted
	const bool bOnPlayer = State == EDecoyZombieState::Notice || State == EDecoyZombieState::Chase
		|| (State == EDecoyZombieState::Hit && StateAfterHit == EDecoyZombieState::Chase);
	const bool bSmellsPlayer = Player && FVector::DistSquared(GetActorLocation(), Player->GetActorLocation()) <= FMath::Square(SmellRadius);

	if (bOnPlayer && (Kind != EDecoyNoise::Gunshot || bSmellsPlayer))
	{
		return;
	}

	// a gunshot beats everything else until the zombie has checked it
	if (CurrentLure == EDecoyNoise::Gunshot && Kind != EDecoyNoise::Gunshot)
	{
		return;
	}

	LastHeard = Kind;
	LastHeardLocation = Source;
	LastHeardTime = GetWorld()->GetTimeSeconds();
	CurrentLure = Kind;
	TargetLocation = Source;

	if (State == EDecoyZombieState::Hit)
	{
		StateAfterHit = EDecoyZombieState::Investigate;
	}
	else
	{
		SetState(EDecoyZombieState::Investigate);
	}
}

float ADecoyZombie::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (IsDead() || DamageAmount <= 0.0f)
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
	// a zombie that was after the player carries on; any other goes to look around
	// (the gunshot itself is reported right after the hit and sends it to the shooter)
	if (State == EDecoyZombieState::Notice || State == EDecoyZombieState::Chase)
	{
		StateAfterHit = EDecoyZombieState::Chase;
	}
	else if (State != EDecoyZombieState::Hit)
	{
		StateAfterHit = EDecoyZombieState::Search;
	}

	SetState(EDecoyZombieState::Hit);
	GetCharacterMovement()->StopMovementImmediately();
	PlayRandom(StaggerAnims);
}

void ADecoyZombie::Die(const FVector& Impulse, FName Bone)
{
	SetState(EDecoyZombieState::Dead);

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->SetAvoidanceEnabled(false);

	GetMesh()->SetCollisionProfileName(FName("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
	if (!Impulse.IsNearlyZero())
	{
		GetMesh()->AddImpulse(Impulse, Bone);
	}

	SetLifeSpan(BodyLifetime);
}

AShooterCharacter* ADecoyZombie::FindPlayer() const
{
	AShooterCharacter* Player = Cast<AShooterCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	return Player && !Player->IsDead() ? Player : nullptr;
}

AAIController* ADecoyZombie::GetAI() const
{
	return Cast<AAIController>(GetController());
}

bool ADecoyZombie::IsMoving() const
{
	const AAIController* AI = GetAI();
	return AI && AI->GetMoveStatus() != EPathFollowingStatus::Idle;
}

void ADecoyZombie::StopMoving()
{
	if (AAIController* AI = GetAI())
	{
		AI->StopMovement();
	}
}

void ADecoyZombie::Stroll(const FVector& Center, float Radius)
{
	FNavLocation Point;
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	AAIController* AI = GetAI();
	if (Nav && AI && Nav->GetRandomReachablePointInRadius(Center, Radius, Point))
	{
		AI->MoveToLocation(Point.Location, 50.0f);
	}
}

void ADecoyZombie::FaceTowards(const FVector& Location, float DeltaSeconds)
{
	const FRotator Wanted(0.0f, (Location - GetActorLocation()).Rotation().Yaw, 0.0f);
	SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Wanted, DeltaSeconds, 240.0f));
}

void ADecoyZombie::PlayRandom(const TArray<TObjectPtr<UAnimSequence>>& Anims)
{
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (Anim && Anims.Num() > 0)
	{
		if (UAnimSequence* Sequence = Anims[FMath::RandRange(0, Anims.Num() - 1)])
		{
			Anim->PlaySlotAnimationAsDynamicMontage(Sequence, AnimSlot, 0.1f, 0.2f);
		}
	}
}

void ADecoyZombie::DrawDebug() const
{
#if ENABLE_DRAW_DEBUG
	const UWorld* World = GetWorld();
	const FVector Feet = GetActorLocation() - FVector(0.0f, 0.0f, 85.0f);
	const bool bOnPlayer = State == EDecoyZombieState::Notice || State == EDecoyZombieState::Chase;

	DrawDebugCircle(World, Feet, SmellRadius, 48, bOnPlayer ? FColor::Red : FColor::Green, false, -1.0f, 0, 3.0f,
		FVector::ForwardVector, FVector::RightVector, false);

	FString Text = StaticEnum<EDecoyZombieState>()->GetNameStringByValue(static_cast<int64>(State));
	if (LastHeard != EDecoyNoise::None)
	{
		Text += FString::Printf(TEXT("\nHeard %s, %.0f m away, %.0f s ago"),
			*StaticEnum<EDecoyNoise>()->GetNameStringByValue(static_cast<int64>(LastHeard)),
			FVector::Dist(GetActorLocation(), LastHeardLocation) / 100.0f,
			World->GetTimeSeconds() - LastHeardTime);
		DrawDebugLine(World, GetActorLocation(), LastHeardLocation, FColor::Yellow, false, -1.0f, 0, 2.0f);
	}
	DrawDebugString(World, GetActorLocation() + FVector(0.0f, 0.0f, 120.0f), Text, nullptr, FColor::White, 0.0f, true);
#endif
}
