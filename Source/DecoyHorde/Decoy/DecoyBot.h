// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DecoyBot.generated.h"

class ADecoyRound;
class ADecoyPlayerCharacter;
class ADecoyZombie;

/**
 *  Test player, only with -DecoyBot=win|death|timeout|action|tour on the command line.
 *  Presses the real keys through the player controller; only the view direction is set directly.
 */
UCLASS()
class DECOYHORDE_API UDecoyBot : public UActorComponent
{
	GENERATED_BODY()

public:

	UDecoyBot();

	FString Plan;

	virtual void TickComponent(float DeltaSeconds, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:

	int32 Step = 0;
	double StepStart = 0.0;
	int32 LastPhase = -1;
	int32 LastStage = 0;
	double NextShotTime = 0.0;
	double NextClickTime = 0.0;
	double NextPathTime = 0.0;
	double LastGoTime = 0.0;
	double StuckTime = 0.0;
	FVector StuckLocation = FVector::ZeroVector;
	TArray<FVector> Path;
	TMap<FKey, bool> Keys;
	TArray<float> Frames;
	double LastFrame = 0.0;

	void Hold(const FKey& Key, bool bDown);
	void Tap(const FKey& Key);
	void Snap(const FString& Name);
	void ReportFrames(const TCHAR* What);
	void NextStep();

	/** Walks along the navigation path; true when there */
	bool GoTo(const FVector& Goal, bool bSprint, float DeltaSeconds, bool bAim = true);
	bool Fight(float Range, float DeltaSeconds);
	void LookAt(const FVector& Point, float DeltaSeconds, float Speed);

	void PlayWin(ADecoyRound& Round, ADecoyPlayerCharacter& Player, float DeltaSeconds);
	void PlayDeath(ADecoyRound& Round, ADecoyPlayerCharacter& Player, float DeltaSeconds);
	void PlaySiege(float DeltaSeconds);

	/** The same for the second level */
	int32 GeneratorsSeen = 0;
	double SnapTime = 0.0;

	void PlayYard(ADecoyRound& Round, ADecoyPlayerCharacter& Player, float DeltaSeconds);

	/** Car alarm, barrel, every pickup, all three guns */
	void PlayInteract(ADecoyPlayerCharacter& Player, float DeltaSeconds);
	void Tour();

	/** Something solid: an upright box that no body may ever be inside */
	struct FSolid
	{
		FString Name;
		TWeakObjectPtr<AActor> Actor;
		FTransform Frame;
		FVector Half;
		float Top = 0.0f;
	};
	TArray<FSolid> Solids;
	TSet<FString> Inside;
	int32 PushIndex = -1;
	int32 PushRuns = 0;
	double PushStart = 0.0;
	FVector PushWay = FVector::ZeroVector;
	void FindSolids();
	/** In every plan: logs any player or zombie that is inside something solid */
	void WatchSolids();
	/** Runs the player into every solid thing from eight sides */
	void PlayPush(ADecoyPlayerCharacter& Player);
	/** Close pictures of hits, attacks, the debug ring, the shotgun and reloading */
	void PlayAction(ADecoyPlayerCharacter& Player, float DeltaSeconds);
	ADecoyZombie* Nearest(const FVector& From, float Range) const;
	int32 Burst = 0;
	bool bClicked = false;
	bool MarkerAt(const TCHAR* Tag, FVector& Out) const;
};
