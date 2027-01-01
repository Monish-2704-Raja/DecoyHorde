// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "DecoyZombieAnim.generated.h"

class UAnimSequence;

/** What the animation thread needs for one frame */
struct FDecoyZombiePose
{
	UAnimSequence* Idle = nullptr;
	UAnimSequence* Walk = nullptr;
	UAnimSequence* Run = nullptr;
	UAnimSequence* Action = nullptr;
	double IdleTime = 0.0;
	double WalkTime = 0.0;
	double RunTime = 0.0;
	double ActionTime = 0.0;
	float WalkWeight = 0.0f;
	float RunWeight = 0.0f;
	float ActionWeight = 0.0f;
	/** The action before, fading out under the new one, so that two quick hits do not jump */
	UAnimSequence* Last = nullptr;
	double LastTime = 0.0;
	float LastWeight = 0.0f;
	/** The body gives way to a bullet: turn axis and degrees, in the space of the mesh */
	FVector Flinch = FVector::ZeroVector;
	/** 0 shambling, 1 reaching for the player */
	float Reach = 0.0f;
	float Twitch = 0.0f;
	float Sway = 0.0f;
	/** Per-zombie posture, -1 to 1 */
	float Lean = 0.0f;
	float Tilt = 0.0f;
};

struct FDecoyZombieAnimProxy : public FAnimInstanceProxy
{
	FDecoyZombiePose Data;

	FDecoyZombieAnimProxy() = default;
	FDecoyZombieAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;
};

/**
 *  Blends idle, walk and run by speed, plays one action on top (attack, hit, death),
 *  then bends the body into an infected posture: hunched, head hanging, arms reaching, limping.
 */
UCLASS(transient)
class DECOYHORDE_API UDecoyZombieAnim : public UAnimInstance
{
	GENERATED_BODY()

public:

	FDecoyZombiePose Pose;

	/** Reaching arms and a deeper lean while it is after the player */
	bool bHunting = false;

	void SetLook(int32 Look);

	/** Plays once. bHold keeps the last frame, for death */
	void PlayAction(UAnimSequence* Sequence, float Rate = 1.0f, bool bHold = false);

	/** A bullet pushes the upper body. Push is in world space, its length the strength, 1 for a rifle bullet */
	void Hit(const FVector& Push, float Side);

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:

	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

	UPROPERTY()
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> WalkAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> RunAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> ActionAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> LastAnim;

	FVector FlinchSpeed = FVector::ZeroVector;
	float BlendIn = 0.12f;

	float WalkAnimSpeed = 180.0f;
	float RunAnimSpeed = 420.0f;
	float ActionRate = 1.0f;
	bool bHoldAction = false;
	float Limp = 0.35f;
	double NextTwitch = 2.0;
	float TwitchTarget = 0.0f;
};
