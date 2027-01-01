// Decoy: Horde Protocol

#include "DecoyZombieAnim.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"

namespace
{
	void Sample(UAnimSequence* Sequence, double Time, bool bLoop, FPoseContext& Out)
	{
		FAnimationPoseData PoseData(Out);
		const double Length = FMath::Max(Sequence->GetPlayLength(), 0.01);
		Sequence->GetAnimationPose(PoseData, FAnimExtractContext(bLoop ? FMath::Fmod(Time, Length) : FMath::Min(Time, Length), false));
	}

	/** Blends Other over Base by Weight */
	void Blend(FPoseContext& Base, const FPoseContext& Other, float Weight)
	{
		if (Weight <= 0.001f)
		{
			return;
		}
		for (const FCompactPoseBoneIndex Bone : Base.Pose.ForEachBoneIndex())
		{
			Base.Pose[Bone].BlendWith(Other.Pose[Bone], FMath::Min(Weight, 1.0f));
		}
	}

	/** Turns a bone, and everything below it, around an axis of the character: X is its side, Y is forward, Z is up */
	void Turn(FCompactPose& Pose, FName BoneName, const FVector& Axis, float Degrees)
	{
		const FBoneContainer& Bones = Pose.GetBoneContainer();
		const int32 MeshIndex = Bones.GetPoseBoneIndexForBoneName(BoneName);
		if (MeshIndex == INDEX_NONE || FMath::IsNearlyZero(Degrees, 0.01f))
		{
			return;
		}
		const FCompactPoseBoneIndex Bone = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex));
		if (!Pose.IsValidIndex(Bone))
		{
			return;
		}

		FQuat Parent = FQuat::Identity;
		for (FCompactPoseBoneIndex Up = Bones.GetParentBoneIndex(Bone); Up != INDEX_NONE; Up = Bones.GetParentBoneIndex(Up))
		{
			Parent = Pose[Up].GetRotation() * Parent;
		}
		const FQuat Turned = FQuat(Axis, FMath::DegreesToRadians(Degrees)) * (Parent * Pose[Bone].GetRotation());
		Pose[Bone].SetRotation((Parent.Inverse() * Turned).GetNormalized());
	}
}

void FDecoyZombieAnimProxy::PreUpdate(UAnimInstance* Instance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
	Data = CastChecked<UDecoyZombieAnim>(Instance)->Pose;
}

bool FDecoyZombieAnimProxy::Evaluate(FPoseContext& Output)
{
	if (!Data.Idle)
	{
		Output.ResetToRefPose();
		return true;
	}

	Sample(Data.Idle, Data.IdleTime, true, Output);
	if (Data.Walk && Data.WalkWeight > 0.001f)
	{
		FPoseContext Walk(Output);
		Sample(Data.Walk, Data.WalkTime, true, Walk);
		Blend(Output, Walk, Data.WalkWeight);
	}
	if (Data.Run && Data.RunWeight > 0.001f)
	{
		FPoseContext Run(Output);
		Sample(Data.Run, Data.RunTime, true, Run);
		Blend(Output, Run, Data.RunWeight);
	}

	// infected posture; an action takes over most of it
	FCompactPose& Pose = Output.Pose;
	const float R = Data.Reach;
	const FVector Side(1.0, 0.0, 0.0);
	const FVector Forward(0.0, 1.0, 0.0);
	const FVector Up(0.0, 0.0, 1.0);

	const float Hunch = 9.0f + 4.0f * Data.Lean + 5.0f * R;
	Turn(Pose, FName("spine_01"), Side, -Hunch * 0.6f);
	Turn(Pose, FName("spine_02"), Side, -Hunch * 0.8f);
	Turn(Pose, FName("spine_02"), Forward, 4.0f * Data.Tilt + 4.0f * Data.Sway);
	Turn(Pose, FName("spine_03"), Side, -Hunch * 0.8f);
	Turn(Pose, FName("spine_04"), Up, 7.0f * Data.Tilt + 5.0f * Data.Sway);

	// the head hangs while it wanders and comes up when it hunts
	Turn(Pose, FName("neck_01"), Side, FMath::Lerp(5.0f, 15.0f, R));
	Turn(Pose, FName("neck_02"), Forward, 14.0f * Data.Tilt + 9.0f * Data.Twitch);
	Turn(Pose, FName("head"), Side, FMath::Lerp(6.0f, 18.0f, R));
	Turn(Pose, FName("head"), Forward, 10.0f * Data.Tilt + 14.0f * Data.Twitch);
	Turn(Pose, FName("head"), Up, 16.0f * Data.Twitch);

	// uneven shoulders, arms hanging in front, then reaching
	Turn(Pose, FName("clavicle_l"), Forward, 7.0f * Data.Tilt);
	Turn(Pose, FName("clavicle_r"), Forward, 7.0f * Data.Tilt);
	const float ArmL = 12.0f + 8.0f * Data.Lean + R * (62.0f + 14.0f * Data.Tilt) + 5.0f * Data.Sway;
	const float ArmR = 12.0f - 8.0f * Data.Lean + R * (62.0f - 14.0f * Data.Tilt) - 5.0f * Data.Sway;
	Turn(Pose, FName("upperarm_l"), Side, ArmL);
	Turn(Pose, FName("upperarm_r"), Side, ArmR);
	Turn(Pose, FName("lowerarm_l"), Side, 18.0f + 14.0f * R + 10.0f * Data.Tilt);
	Turn(Pose, FName("lowerarm_r"), Side, 18.0f + 14.0f * R - 10.0f * Data.Tilt);
	Turn(Pose, FName("hand_l"), Side, FMath::Lerp(-16.0f, -38.0f, R));
	Turn(Pose, FName("hand_r"), Side, FMath::Lerp(-24.0f, -30.0f, R));

	auto Play = [&](UAnimSequence* Clip, double Time, float Weight)
	{
		if (!Clip || Weight <= 0.001f)
		{
			return;
		}
		FPoseContext Layer(Output);
		if (Clip->IsValidAdditive())
		{
			// the hit clips hold only the difference to a pose, so they go on top of what it is doing
			Layer.ResetToAdditiveIdentity();
			Sample(Clip, Time, false, Layer);
			FAnimationPoseData Base(Output);
			const FAnimationPoseData Extra(Layer);
			FAnimationRuntime::AccumulateAdditivePose(Base, Extra, FMath::Min(Weight, 1.0f), Clip->GetAdditiveAnimType());
			Output.Pose.NormalizeRotations();
			return;
		}
		Sample(Clip, Time, false, Layer);
		Turn(Layer.Pose, FName("spine_02"), Side, -8.0f);
		Turn(Layer.Pose, FName("head"), Forward, 16.0f * Data.Tilt);
		Blend(Output, Layer, Weight);
	};
	Play(Data.Last, Data.LastTime, Data.LastWeight);
	Play(Data.Action, Data.ActionTime, Data.ActionWeight);

	// the push of a bullet runs up the spine and whips the head
	const float Push = Data.Flinch.Size();
	if (Push > 0.1f)
	{
		const FVector Axis = Data.Flinch / Push;
		Turn(Pose, FName("spine_01"), Axis, Push * 0.25f);
		Turn(Pose, FName("spine_03"), Axis, Push * 0.5f);
		Turn(Pose, FName("neck_01"), Axis, Push * 0.3f);
		Turn(Pose, FName("head"), Axis, Push * 0.45f);
		Turn(Pose, FName("upperarm_l"), Axis, -Push * 0.35f);
		Turn(Pose, FName("upperarm_r"), Axis, -Push * 0.35f);
	}

	// the capsule moves the zombie, so the clip must not
	const FCompactPoseBoneIndex Root(0);
	Pose[Root] = Pose.GetRefPose(Root);
	return true;
}

FAnimInstanceProxy* UDecoyZombieAnim::CreateAnimInstanceProxy()
{
	return new FDecoyZombieAnimProxy(this);
}

void UDecoyZombieAnim::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	const FString Root = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/");
	IdleAnim = LoadObject<UAnimSequence>(nullptr, *(Root + TEXT("MM_Idle.MM_Idle")));
	WalkAnim = LoadObject<UAnimSequence>(nullptr, *(Root + TEXT("Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd")));
	RunAnim = LoadObject<UAnimSequence>(nullptr, *(Root + TEXT("Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd")));
	Pose.Idle = IdleAnim;
	Pose.Walk = WalkAnim;
	Pose.Run = RunAnim;

	// walk at the speed the clip was made for, so that the feet do not slide
	auto SpeedOf = [](const UAnimSequence* Sequence, float Fallback)
	{
		if (!Sequence)
		{
			return Fallback;
		}
		const double Length = Sequence->GetPlayLength();
		const double Distance = Sequence->ExtractRootMotionFromRange(0.0, Length, FAnimExtractContext()).GetTranslation().Size2D();
		return Distance > 10.0 ? static_cast<float>(Distance / Length) : Fallback;
	};
	WalkAnimSpeed = SpeedOf(WalkAnim, 180.0f);
	RunAnimSpeed = SpeedOf(RunAnim, 420.0f);
}

void UDecoyZombieAnim::SetLook(int32 Look)
{
	FRandomStream Random(Look * 7919 + 13);
	Pose.Lean = Random.FRandRange(-1.0f, 1.0f);
	Pose.Tilt = Random.FRandRange(0.45f, 1.0f) * (Random.FRand() < 0.5f ? -1.0f : 1.0f);
	Pose.IdleTime = Random.FRandRange(0.0f, 3.0f);
	Pose.WalkTime = Random.FRandRange(0.0f, 1.0f);
	Limp = Random.FRandRange(0.25f, 0.5f);
}

void UDecoyZombieAnim::PlayAction(UAnimSequence* Sequence, float Rate, bool bHold)
{
	if (!Sequence)
	{
		return;
	}
	if (Pose.Action && Pose.ActionWeight > 0.05f)
	{
		LastAnim = ActionAnim;
		Pose.Last = ActionAnim;
		Pose.LastTime = Pose.ActionTime;
		Pose.LastWeight = Pose.ActionWeight;
	}
	BlendIn = bHold ? 0.16f : 0.12f;
	Pose.ActionWeight = 0.0f;
	ActionAnim = Sequence;
	Pose.Action = Sequence;
	Pose.ActionTime = 0.0;
	ActionRate = Rate;
	bHoldAction = bHold;
}

void UDecoyZombieAnim::Hit(const FVector& Push, float Side)
{
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	if (!Mesh)
	{
		return;
	}
	const FVector Local = Mesh->GetComponentTransform().InverseTransformVectorNoScale(Push);
	FlinchSpeed += (FVector(0.0, 0.0, 1.0) ^ Local) * 520.0 + FVector(0.0, 0.0, Side * 260.0f * Push.Size());
	FlinchSpeed = FlinchSpeed.GetClampedToMaxSize(900.0);
}

void UDecoyZombieAnim::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const APawn* Owner = TryGetPawnOwner();
	const float Speed = Owner ? Owner->GetVelocity().Size2D() : 0.0f;
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	Pose.WalkWeight = FMath::FInterpTo(Pose.WalkWeight, FMath::Clamp(Speed / 50.0f, 0.0f, 1.0f), DeltaSeconds, 7.0f);
	Pose.RunWeight = FMath::FInterpTo(Pose.RunWeight, FMath::GetMappedRangeValueClamped(FVector2f(300.0f, 440.0f), FVector2f(0.0f, 0.65f), Speed), DeltaSeconds, 6.0f);
	Pose.Reach = FMath::FInterpTo(Pose.Reach, bHunting ? 1.0f : 0.0f, DeltaSeconds, 3.0f);

	Pose.IdleTime += DeltaSeconds * 0.7;
	if (WalkAnim)
	{
		// one leg is slower than the other
		const double Phase = Pose.WalkTime / WalkAnim->GetPlayLength() * UE_TWO_PI;
		const float Uneven = 1.0f + Limp * FMath::Sin(Phase);
		Pose.WalkTime += DeltaSeconds * FMath::Clamp(Speed / WalkAnimSpeed, 0.35f, 2.1f) * Uneven;
		Pose.Sway = FMath::Sin(Phase) * Pose.WalkWeight;
	}
	Pose.RunTime += DeltaSeconds * FMath::Clamp(Speed / RunAnimSpeed, 0.5f, 1.3f);

	if (Now >= NextTwitch)
	{
		TwitchTarget = TwitchTarget != 0.0f ? 0.0f : FMath::FRandRange(-1.0f, 1.0f);
		NextTwitch = Now + (TwitchTarget != 0.0f ? FMath::FRandRange(0.1f, 0.3f) : FMath::FRandRange(0.8f, 4.0f));
	}
	Pose.Twitch = FMath::FInterpTo(Pose.Twitch, TwitchTarget, DeltaSeconds, 18.0f);

	// a damped spring, in small steps so that a slow frame does not blow it up
	for (float Left = FMath::Min(DeltaSeconds, 0.1f); Left > 0.0f; Left -= 0.01f)
	{
		const float Step = FMath::Min(Left, 0.01f);
		FlinchSpeed += (Pose.Flinch * -190.0 - FlinchSpeed * 15.0) * Step;
		Pose.Flinch += FlinchSpeed * Step;
	}

	if (Pose.Last)
	{
		Pose.LastTime += DeltaSeconds * 0.6;
		Pose.LastWeight -= DeltaSeconds / 0.2f;
		if (Pose.LastWeight <= 0.0f)
		{
			Pose.Last = nullptr;
			Pose.LastWeight = 0.0f;
		}
	}

	if (Pose.Action)
	{
		Pose.ActionTime += DeltaSeconds * ActionRate;
		const double Left = (ActionAnim->GetPlayLength() - Pose.ActionTime) / FMath::Max(ActionRate, 0.01f);
		const float In = FMath::SmoothStep(0.0f, 1.0f, static_cast<float>(FMath::Clamp(Pose.ActionTime / ActionRate / BlendIn, 0.0, 1.0)));
		const float Out = bHoldAction ? 1.0f : FMath::Clamp(Left / 0.25, 0.0, 1.0);
		Pose.ActionWeight = In * Out;
		if (Left <= 0.0 && !bHoldAction)
		{
			Pose.Action = nullptr;
			Pose.ActionWeight = 0.0f;
		}
	}
}
