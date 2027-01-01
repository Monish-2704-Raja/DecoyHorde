// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DecoyNoise.h"
#include "DecoyZombie.generated.h"

class AAIController;
class AShooterCharacter;
class UAnimSequence;

UENUM(BlueprintType)
enum class EDecoyZombieState : uint8
{
	Wander,
	Investigate,
	Search,
	/** Smelled or saw the player: turns towards them before the chase starts */
	Notice,
	Chase,
	Hit,
	Dead
};

/**
 *  Infected enemy. Finds the player by hearing, smell and sight.
 *  A gunshot pulls every zombie that hears it to the place where it was fired.
 */
UCLASS(abstract)
class DECOYHORDE_API ADecoyZombie : public ACharacter
{
	GENERATED_BODY()

protected:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Health")
	float Health = 100.0f;

	/** Hitting any of these bones kills at once */
	UPROPERTY(EditAnywhere, Category="Health")
	TArray<FName> HeadBones = { FName("head"), FName("neck_01"), FName("neck_02") };

	UPROPERTY(EditAnywhere, Category="Health", meta = (Units = "s"))
	float StaggerTime = 0.6f;

	/** Small hits closer together than this do not stop it again */
	UPROPERTY(EditAnywhere, Category="Health", meta = (Units = "s"))
	float StaggerCooldown = 1.3f;

	/** How long the body stays after death */
	UPROPERTY(EditAnywhere, Category="Health", meta = (Units = "s"))
	float BodyLifetime = 90.0f;

	/** The player is smelled inside this distance */
	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "cm"))
	float SmellRadius = 500.0f;

	/** Time spent turning towards the player before the chase */
	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "s"))
	float NoticeTime = 0.45f;

	/** Sees the player in front of it up to here. Crouching halves it */
	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "cm"))
	float SightRange = 1000.0f;

	/** Half of the angle it sees in */
	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "Degrees"))
	float SightAngle = 55.0f;

	/** The player has to stay in view this long */
	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "s"))
	float SightTime = 0.35f;

	/** A chasing zombie calls others inside this distance */
	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "cm"))
	float PackAlertRadius = 1400.0f;

	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "s"))
	float PackAlertInterval = 2.0f;

	/** The chase ends when the player stays further away than this for LoseTime */
	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "cm"))
	float LoseRadius = 1800.0f;

	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "s"))
	float LoseTime = 5.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm/s"))
	float WanderSpeed = 110.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm/s"))
	float InvestigateSpeed = 300.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm/s"))
	float ChaseSpeed = 430.0f;

	/** How far it strolls from where it started. 0 keeps it in place */
	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm"))
	float WanderRadius = 500.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm"))
	float SearchRadius = 400.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "s"))
	float SearchTime = 10.0f;

	UPROPERTY(EditAnywhere, Category="Attack")
	float AttackDamage = 18.0f;

	/** Distance between centres at which an attack starts */
	UPROPERTY(EditAnywhere, Category="Attack", meta = (Units = "cm"))
	float AttackRange = 150.0f;

	/** The attack still lands if the player is inside this distance when the arm comes down */
	UPROPERTY(EditAnywhere, Category="Attack", meta = (Units = "cm"))
	float AttackReach = 190.0f;

	/** Time from the start of the attack to the hit, so the player can step back */
	UPROPERTY(EditAnywhere, Category="Attack", meta = (Units = "s"))
	float AttackWindup = 0.4f;

	/** Time from the start of one attack to the start of the next */
	UPROPERTY(EditAnywhere, Category="Attack", meta = (Units = "s"))
	float AttackInterval = 1.25f;

	UPROPERTY(EditAnywhere, Category="Animation")
	TArray<TObjectPtr<UAnimSequence>> StaggerAnims;

	UPROPERTY(EditAnywhere, Category="Animation")
	TArray<TObjectPtr<UAnimSequence>> AttackAnims;

	UPROPERTY(EditAnywhere, Category="Animation")
	FName AnimSlot = FName("DefaultSlot");

	/** Skeletal meshes named SKM_Zombie_1, _2, ... in /Game/Decoy/Zombies */
	UPROPERTY(EditAnywhere, Category="Looks")
	int32 LookCount = 4;

	UPROPERTY()
	TArray<TObjectPtr<UAnimSequence>> DeathAnims;

	int32 Stage = 1;
	int32 VoiceSet = 1;
	bool bActive = true;
	bool bRagdoll = false;
	double RagdollTime = 0.0;
	double RagdollStart = 0.0;
	bool bPooled = false;
	bool bSettled = false;
	bool bBrute = false;

	/** How it was moving when it died; the body slides on */
	FVector DeathVelocity = FVector::ZeroVector;

	/** Where each physics body was one frame ago, so that the fall goes on at the speed of the animation */
	TArray<FTransform> LastBones;
	float LastBonesDelta = 0.0f;
	void RememberBones(float DeltaSeconds);
	void TickDead(float DeltaSeconds);
	double NextVoiceTime = 0.0;
	float StepDistance = 0.0f;
	FVector DeathImpulse = FVector::ZeroVector;
	FName DeathBone;

	EDecoyZombieState State = EDecoyZombieState::Wander;
	EDecoyZombieState StateAfterHit = EDecoyZombieState::Search;
	double StateStartTime = 0.0;

	/** Where the zombie started */
	FVector HomeLocation = FVector::ZeroVector;

	/** Where it is heading, or the last known place of the player */
	FVector TargetLocation = FVector::ZeroVector;

	double NextStrollTime = 0.0;
	double NextPackAlertTime = 0.0;
	double NextRepathTime = 0.0;
	double LastNearPlayerTime = 0.0;
	double NextAttackTime = 0.0;
	double AttackHitTime = 0.0;
	bool bAttacking = false;

	bool bSeesPlayer = false;
	float SeenFor = 0.0f;
	double NextLookTime = 0.0;
	double NextStaggerTime = 0.0;

	/** -1 or 1: the side on which it comes round */
	float FlankSide = 1.0f;
	bool bFollowing = false;
	double SidestepUntil = 0.0;
	double LastProgressTime = 0.0;
	FVector LastProgressLocation = FVector::ZeroVector;

	/** What it is reacting to now */
	EDecoyNoise CurrentLure = EDecoyNoise::None;

	/** Last noise heard, for the debug view */
	EDecoyNoise LastHeard = EDecoyNoise::None;
	FVector LastHeardLocation = FVector::ZeroVector;
	double LastHeardTime = 0.0;

public:

	/** Draws the smell ring, the state and the last noise of every zombie */
	static bool bShowDebug;

	ADecoyZombie();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Picks the body, clothes and voice, and remembers the stage it belongs to */
	void Setup(int32 Look, int32 InStage, int32 Level = 1);
	bool IsBrute() const { return bBrute; }
	bool IsHead(FName Bone) const { return HeadBones.Contains(Bone); }

	/** An inactive zombie stands idle and hears nothing */
	void SetActive(bool bNewActive);
	bool IsActive() const { return bActive; }

	int32 GetStage() const { return Stage; }
	bool IsOnPlayer() const { return State == EDecoyZombieState::Notice || State == EDecoyZombieState::Chase || (State == EDecoyZombieState::Hit && StateAfterHit == EDecoyZombieState::Chase); }

	/** Thrown back by an explosion */
	void Blast(const FVector& Center, float Damage, AController* By);

	/** Sends it to a new place to stand around */
	void SetHome(const FVector& Location);

	/** Called by DecoyNoise::Report when a noise is in range */
	void HearNoise(const FVector& Location, EDecoyNoise Kind);

	UFUNCTION(BlueprintPure, Category="AI")
	EDecoyZombieState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category="AI")
	EDecoyNoise GetLastHeard() const { return LastHeard; }

	UFUNCTION(BlueprintPure, Category="AI")
	FVector GetGoalLocation() const { return TargetLocation; }

	UFUNCTION(BlueprintPure, Category="Health")
	bool IsDead() const { return State == EDecoyZombieState::Dead; }

	UFUNCTION(BlueprintPure, Category="Health")
	bool IsStaggered() const { return State == EDecoyZombieState::Hit; }

	UFUNCTION(BlueprintPure, Category="Health")
	float GetHealth() const { return Health; }

protected:

	virtual void BeginPlay() override;

	void SetState(EDecoyZombieState NewState);
	double TimeInState() const;

	void TickWander();
	void TickInvestigate();
	void TickSearch();
	void TickNotice(float DeltaSeconds, const AShooterCharacter* Player);
	void TickChase(float DeltaSeconds, AShooterCharacter* Player);
	void TickHit();

	/** Updates bSeesPlayer and SeenFor a few times a second */
	void TickSight(const AShooterCharacter* Player);

	/** Nothing solid between the head and the player */
	bool IsClearTo(const AShooterCharacter* Player) const;

	/** Walks straight at the player when close, and ahead of or around them when further away */
	void ChaseMove(AShooterCharacter* Player, float Distance);

	void StartAttack();
	void LandAttack(AShooterCharacter* Player);

	void StartRagdoll();
	void TickVoice();
	void TickSteps(float DeltaSeconds);
	void Say(const TCHAR* Kind, int32 Count, float Volume);
	class UDecoyZombieAnim* GetAnim() const;

	void Stagger(const FVector& Push = FVector::ZeroVector);
	void Die(const FVector& Impulse, FName Bone);

	/** The living player, or null */
	AShooterCharacter* FindPlayer() const;

	AAIController* GetAI() const;
	bool IsMoving() const;
	void StopMoving();
	void Stroll(const FVector& Center, float Radius);
	void FaceTowards(const FVector& Location, float DeltaSeconds);
	void PlayRandom(const TArray<TObjectPtr<UAnimSequence>>& Anims);
	void DrawDebug() const;
};
