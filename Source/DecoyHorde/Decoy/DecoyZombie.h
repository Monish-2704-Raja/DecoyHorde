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
	/** Smelled the player: turns towards them before the chase starts */
	Notice,
	Chase,
	Hit,
	Dead
};

/**
 *  Infected enemy. Finds the player by hearing and smell, not by sight.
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
	float StaggerTime = 0.8f;

	/** How long the body stays after death */
	UPROPERTY(EditAnywhere, Category="Health", meta = (Units = "s"))
	float BodyLifetime = 20.0f;

	/** The player is smelled inside this distance */
	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "cm"))
	float SmellRadius = 500.0f;

	/** Time spent turning towards the player before the chase */
	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "s"))
	float NoticeTime = 1.0f;

	/** A chasing zombie calls others inside this distance */
	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "cm"))
	float PackAlertRadius = 1000.0f;

	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "s"))
	float PackAlertInterval = 2.0f;

	/** The chase ends when the player stays further away than this for LoseTime */
	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "cm"))
	float LoseRadius = 1200.0f;

	UPROPERTY(EditAnywhere, Category="Senses", meta = (Units = "s"))
	float LoseTime = 3.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm/s"))
	float WanderSpeed = 80.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm/s"))
	float InvestigateSpeed = 220.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm/s"))
	float ChaseSpeed = 380.0f;

	/** How far it strolls from where it started. 0 keeps it in place */
	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm"))
	float WanderRadius = 500.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "cm"))
	float SearchRadius = 400.0f;

	UPROPERTY(EditAnywhere, Category="Movement", meta = (Units = "s"))
	float SearchTime = 8.0f;

	UPROPERTY(EditAnywhere, Category="Attack")
	float AttackDamage = 20.0f;

	/** Distance between centres at which an attack starts */
	UPROPERTY(EditAnywhere, Category="Attack", meta = (Units = "cm"))
	float AttackRange = 150.0f;

	/** The attack still lands if the player is inside this distance when the arm comes down */
	UPROPERTY(EditAnywhere, Category="Attack", meta = (Units = "cm"))
	float AttackReach = 190.0f;

	/** Time from the start of the attack to the hit, so the player can step back */
	UPROPERTY(EditAnywhere, Category="Attack", meta = (Units = "s"))
	float AttackWindup = 0.5f;

	/** Time from the start of one attack to the start of the next */
	UPROPERTY(EditAnywhere, Category="Attack", meta = (Units = "s"))
	float AttackInterval = 1.6f;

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
	void Setup(int32 Look, int32 InStage);

	/** An inactive zombie stands idle and hears nothing */
	void SetActive(bool bNewActive);
	bool IsActive() const { return bActive; }

	int32 GetStage() const { return Stage; }
	bool IsOnPlayer() const { return State == EDecoyZombieState::Notice || State == EDecoyZombieState::Chase || (State == EDecoyZombieState::Hit && StateAfterHit == EDecoyZombieState::Chase); }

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

	void StartAttack();
	void LandAttack(AShooterCharacter* Player);

	void StartRagdoll();
	void TickVoice();
	void TickSteps(float DeltaSeconds);
	void Say(const TCHAR* Kind, int32 Count, float Volume);
	class UDecoyZombieAnim* GetAnim() const;

	void Stagger();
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
