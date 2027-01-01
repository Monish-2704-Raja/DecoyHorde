// Decoy: Horde Protocol

#include "DecoyZombie.h"
#include "DecoyHorde.h"
#include "DecoyAssets.h"
#include "DecoyRound.h"
#include "DecoyZombieAnim.h"
#include "ShooterCharacter.h"
#include "Engine/SkeletalMesh.h"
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
	Move->RotationRate = FRotator(0.0f, 360.0f, 0.0f);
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

	GetMesh()->SetAnimInstanceClass(UDecoyZombieAnim::StaticClass());
	for (const TCHAR* Name : { TEXT("MM_Death_Front_01"), TEXT("MM_Death_Front_02"), TEXT("MM_Death_Front_03") })
	{
		if (UAnimSequence* Sequence = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Characters/Mannequins/Anims/Death/%s.%s"), Name, Name)))
		{
			DeathAnims.Add(Sequence);
		}
	}
	SetState(EDecoyZombieState::Wander);
}

void ADecoyZombie::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsDead())
	{
		if (!bRagdoll && GetWorld()->GetTimeSeconds() >= RagdollTime)
		{
			StartRagdoll();
		}
		return;
	}
	if (!bActive)
	{
		return;
	}
	TickVoice();
	TickSteps(DeltaSeconds);

	AShooterCharacter* Player = FindPlayer();
	TickSight(Player);

	// smell and sight work in every calm state
	const bool bCalm = State == EDecoyZombieState::Wander || State == EDecoyZombieState::Investigate || State == EDecoyZombieState::Search;
	if (bCalm && Player && (SeenFor >= SightTime || FVector::DistSquared(GetActorLocation(), Player->GetActorLocation()) <= FMath::Square(SmellRadius)))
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
	const bool bFresh = State != NewState;
	State = NewState;
	if (UDecoyZombieAnim* Anim = GetAnim())
	{
		Anim->bHunting = IsOnPlayer();
	}
	if (bFresh && NewState == EDecoyZombieState::Notice)
	{
		Say(TEXT("S_ZombieAlert"), 3, 1.0f);
	}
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
		FlankSide = FMath::RandBool() ? 1.0f : -1.0f;
		bFollowing = false;
		LastProgressTime = Now;
		LastProgressLocation = GetActorLocation();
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

void ADecoyZombie::Setup(int32 Look, int32 InStage)
{
	Stage = InStage;
	VoiceSet = 1 + Look % 3;

	const int32 Body = 1 + Look % FMath::Max(1, LookCount);
	if (USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Decoy/Zombies/SKM_Zombie_%d.SKM_Zombie_%d"), Body, Body), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		GetMesh()->SetSkeletalMeshAsset(Mesh);
	}

	// no two are the same height
	FRandomStream Random(Look * 31 + 7);
	SetActorScale3D(FVector(Random.FRandRange(0.95f, 1.04f)));

	// and no two walk at the same pace
	const float Pace = Random.FRandRange(0.92f, 1.08f);
	WanderSpeed *= Pace;
	InvestigateSpeed *= Pace;
	ChaseSpeed *= Pace;
	GetCharacterMovement()->MaxWalkSpeed = WanderSpeed;
	if (UDecoyZombieAnim* Anim = GetAnim())
	{
		Anim->SetLook(Look);
	}
	if (InStage >= 3)
	{
		WanderRadius = 130.0f;
	}
}

void ADecoyZombie::SetActive(bool bNewActive)
{
	if (bActive == bNewActive || IsDead())
	{
		return;
	}
	bActive = bNewActive;
	if (!bActive)
	{
		SetState(EDecoyZombieState::Wander);
	}
}

void ADecoyZombie::SetHome(const FVector& Location)
{
	HomeLocation = Location;
	TargetLocation = Location;
	SetState(EDecoyZombieState::Investigate);
}

UDecoyZombieAnim* ADecoyZombie::GetAnim() const
{
	return Cast<UDecoyZombieAnim>(GetMesh()->GetAnimInstance());
}

void ADecoyZombie::Say(const TCHAR* Kind, int32 Count, float Volume)
{
	UDecoyAssets::PlayAt(this, Kind, Count, GetActorLocation() + FVector(0.0, 0.0, 65.0), Volume);
	NextVoiceTime = GetWorld()->GetTimeSeconds() + FMath::FRandRange(2.5f, 6.0f);
}

void ADecoyZombie::TickVoice()
{
	if (GetWorld()->GetTimeSeconds() >= NextVoiceTime)
	{
		if (NextVoiceTime > 0.0)
		{
			Say(IsOnPlayer() ? TEXT("S_ZombieChase") : TEXT("S_ZombieGroan"), IsOnPlayer() ? 3 : 4, IsOnPlayer() ? 0.9f : 0.6f);
		}
		NextVoiceTime = GetWorld()->GetTimeSeconds() + (IsOnPlayer() ? FMath::FRandRange(1.4f, 3.0f) : FMath::FRandRange(3.0f, 9.0f));
	}
}

void ADecoyZombie::TickSteps(float DeltaSeconds)
{
	StepDistance += GetVelocity().Size2D() * DeltaSeconds;
	if (StepDistance > 95.0f)
	{
		StepDistance = 0.0f;
		UDecoyAssets::PlayAt(this, TEXT("S_Step"), 4, GetActorLocation() - FVector(0.0, 0.0, 85.0), 0.35f);
	}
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
	if (Distance <= LoseRadius || bSeesPlayer)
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
		if (AttackHitTime > 0.0 && Distance > 105.0f)
		{
			// keeps coming while the arm goes up
			AddMovementInput((PlayerLocation - GetActorLocation()).GetSafeNormal2D(), 0.55f);
		}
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

	// somebody standing on a car is still in reach of the hands
	const bool bAbove = FMath::Abs(PlayerLocation.Z - GetActorLocation().Z) > 60.0;
	if (Distance <= AttackRange + (bAbove ? 60.0f : 0.0f) && IsClearTo(Player))
	{
		StopMoving();
		bFollowing = false;
		StartAttack();
		return;
	}
	ChaseMove(Player, Distance);
}

void ADecoyZombie::ChaseMove(AShooterCharacter* Player, float Distance)
{
	const double Now = GetWorld()->GetTimeSeconds();
	AAIController* AI = GetAI();
	if (!AI)
	{
		return;
	}

	// held up by something: step to one side and try again
	if (FVector::Dist2D(GetActorLocation(), LastProgressLocation) > 45.0)
	{
		LastProgressLocation = GetActorLocation();
		LastProgressTime = Now;
	}
	else if (Now - LastProgressTime > 0.9 && Now >= SidestepUntil)
	{
		LastProgressTime = Now;
		SidestepUntil = Now + 0.6;
		bFollowing = false;
		FlankSide = -FlankSide;
		Stroll(GetActorLocation(), 220.0f);
	}
	if (Now < SidestepUntil || Now < NextRepathTime)
	{
		return;
	}
	NextRepathTime = Now + FMath::FRandRange(0.3f, 0.45f);

	if (Distance > 350.0f)
	{
		// heads for where the player will be, each from its own side
		const FVector At = Player->GetActorLocation();
		const FVector Side = FVector::CrossProduct(FVector::UpVector, (At - GetActorLocation()).GetSafeNormal2D()) * FlankSide;
		const float Lead = FMath::Min(Distance / ChaseSpeed, 1.2f) * 0.6f;
		const FVector Goal = At + Player->GetVelocity() * Lead + Side * FMath::Min(Distance * 0.22f, 230.0f);
		FNavLocation Point;
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		if (Nav && Nav->ProjectPointToNavigation(Goal, Point, FVector(150.0, 150.0, 250.0))
			&& AI->MoveToLocation(Point.Location, 50.0f, true, true, false, true, nullptr, false) != EPathFollowingRequestResult::Failed)
		{
			bFollowing = false;
			return;
		}
	}
	if (!bFollowing || !IsMoving())
	{
		bFollowing = true;
		AI->MoveToActor(Player, 40.0f);
	}
}

bool ADecoyZombie::IsClearTo(const AShooterCharacter* Player) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DecoySight), false, this);
	Params.AddIgnoredActor(Player);
	return !GetWorld()->LineTraceTestByObjectType(GetActorLocation() + FVector(0.0, 0.0, 65.0), Player->GetPawnViewLocation() - FVector(0.0, 0.0, 15.0), FCollisionObjectQueryParams(ECC_WorldStatic), Params);
}

void ADecoyZombie::TickSight(const AShooterCharacter* Player)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextLookTime)
	{
		return;
	}
	constexpr float Interval = 0.12f;
	NextLookTime = Now + Interval;

	bSeesPlayer = false;
	if (Player)
	{
		const FVector To = Player->GetActorLocation() - GetActorLocation();
		const float Range = Player->IsCrouched() ? SightRange * 0.5f : SightRange;
		const float Cone = FMath::Cos(FMath::DegreesToRadians(SightAngle));
		bSeesPlayer = To.SizeSquared() <= FMath::Square(IsOnPlayer() ? LoseRadius : Range)
			&& (IsOnPlayer() || (To.GetSafeNormal2D() | GetActorForwardVector()) > Cone) && IsClearTo(Player);
	}
	SeenFor = bSeesPlayer ? SeenFor + Interval : 0.0f;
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
	Say(TEXT("S_ZombieAttack"), 3, 1.0f);
}

void ADecoyZombie::LandAttack(AShooterCharacter* Player)
{
	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const bool bInReach = ToPlayer.SizeSquared() <= FMath::Square(AttackReach + (FMath::Abs(ToPlayer.Z) > 60.0 ? 40.0f : 0.0f));
	const bool bInFront = (ToPlayer.GetSafeNormal2D() | GetActorForwardVector()) > 0.5f;

	// no hits through walls or cars
	if (bInReach && bInFront && IsClearTo(Player))
	{
		UE_LOG(LogDecoyHorde, Log, TEXT("%s hit the player for %.0f"), *GetName(), AttackDamage);
		UDecoyAssets::PlayAt(this, TEXT("S_Flesh"), 3, Player->GetActorLocation(), 0.9f);
		UGameplayStatics::ApplyDamage(Player, AttackDamage, GetController(), this, UDamageType::StaticClass());
	}
}

void ADecoyZombie::HearNoise(const FVector& Location, EDecoyNoise Kind)
{
	if (IsDead() || !bActive)
	{
		return;
	}

	const AShooterCharacter* Player = FindPlayer();

	// the pack alert carries the caller's position; what matters is where the player is
	const FVector Source = (Kind == EDecoyNoise::PackAlert && Player) ? Player->GetActorLocation() : Location;

	// a chaser close enough to smell the player does not get distracted
	const bool bOnPlayer = State == EDecoyZombieState::Notice || State == EDecoyZombieState::Chase
		|| (State == EDecoyZombieState::Hit && StateAfterHit == EDecoyZombieState::Chase);
	const bool bLoud = Kind == EDecoyNoise::Gunshot || Kind == EDecoyNoise::Alarm;
	const bool bSmellsPlayer = bSeesPlayer || Player && FVector::DistSquared(GetActorLocation(), Player->GetActorLocation()) <= FMath::Square(SmellRadius);

	if (bOnPlayer && (!bLoud || bSmellsPlayer))
	{
		return;
	}

	// a gunshot beats everything else until the zombie has checked it
	if ((CurrentLure == EDecoyNoise::Gunshot || CurrentLure == EDecoyNoise::Alarm) && !bLoud)
	{
		return;
	}

	// an alarm goes on and on at one place: carry on to it, and stay there while it sounds
	if (CurrentLure == Kind && FVector::DistSquared2D(Source, LastHeardLocation) < FMath::Square(200.0)
		&& (State == EDecoyZombieState::Investigate || State == EDecoyZombieState::Search))
	{
		LastHeardTime = GetWorld()->GetTimeSeconds();
		if (State == EDecoyZombieState::Search)
		{
			StateStartTime = LastHeardTime;
		}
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

void ADecoyZombie::Blast(const FVector& Center, float Damage, AController* By)
{
	if (IsDead() || Damage <= 0.0f)
	{
		return;
	}
	Health = FMath::Max(0.0f, Health - Damage);
	UE_LOG(LogDecoyHorde, Log, TEXT("%s took %.0f from an explosion, health %.0f"), *GetName(), Damage, Health);
	if (Health <= 0.0f)
	{
		Die((GetActorLocation() - Center + FVector(0.0, 0.0, 120.0)).GetSafeNormal() * 24000.0, FName("spine_03"));
	}
	else
	{
		NextStaggerTime = 0.0;
		Stagger();
	}
}

void ADecoyZombie::Stagger()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextStaggerTime)
	{
		// bullets close together do not hold it in place
		if (State != EDecoyZombieState::Hit && !IsOnPlayer())
		{
			SetState(EDecoyZombieState::Notice);
		}
		return;
	}
	NextStaggerTime = Now + StaggerCooldown;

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
	Say(TEXT("S_ZombieHit"), 2, 0.9f);
}

void ADecoyZombie::Die(const FVector& Impulse, FName Bone)
{
	SetState(EDecoyZombieState::Dead);

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->SetAvoidanceEnabled(false);

	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

	// falls by itself for a moment, then physics takes over
	DeathImpulse = Impulse;
	DeathBone = Bone;
	RagdollTime = GetWorld()->GetTimeSeconds() + 0.45;
	UDecoyZombieAnim* Anim = GetAnim();
	if (Anim && DeathAnims.Num() > 0)
	{
		Anim->PlayAction(DeathAnims[FMath::RandRange(0, DeathAnims.Num() - 1)], 1.25f, true);
	}
	else
	{
		RagdollTime = 0.0;
	}

	Say(TEXT("S_ZombieDeath"), 2, 1.0f);
	SetLifeSpan(BodyLifetime);
	if (ADecoyRound* Round = ADecoyRound::Get(this))
	{
		Round->OnZombieDied(this);
	}
}

void ADecoyZombie::StartRagdoll()
{
	bRagdoll = true;
	GetMesh()->SetCollisionProfileName(FName("Ragdoll"));
	GetMesh()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetSimulatePhysics(true);
	if (!DeathImpulse.IsNearlyZero())
	{
		GetMesh()->AddImpulse(DeathImpulse * 0.5f, DeathBone);
	}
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
	SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Wanted, DeltaSeconds, 360.0f));
}

void ADecoyZombie::PlayRandom(const TArray<TObjectPtr<UAnimSequence>>& Anims)
{
	UDecoyZombieAnim* Anim = GetAnim();
	if (Anim && Anims.Num() > 0)
	{
		Anim->PlayAction(Anims[FMath::RandRange(0, Anims.Num() - 1)]);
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
