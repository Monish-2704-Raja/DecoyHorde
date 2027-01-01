// Decoy: Horde Protocol

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DecoyNoise.h"
#include "DecoyRound.generated.h"

class ADecoyPlayerCharacter;
class ADecoyZombie;
class UAudioComponent;
class ACameraActor;

UENUM(BlueprintType)
enum class EDecoyPhase : uint8
{
	Title,
	HowToPlay,
	Playing,
	/** Through the first gate: a short pause before the second level */
	Cleared,
	Won,
	Lost
};

/**
 *  Runs one level: title, four stages, timer, win and lose.
 *  The street (L_Street) leads to the freight yard (L_Depot), and that to the quarantine camp (L_Camp).
 *  Each is harder than the one before, and each has a new gun. Guns, ammunition and health go along.
 *  Spawns zombies at actors tagged Z1, Z2 and Z3 (by stage), and reinforcements at Z4.
 *  Zones are actors tagged StageStreet, StageGate, DecoyZone and Exit; the actor's X, or its box, is what counts.
 */
UCLASS()
class DECOYHORDE_API ADecoyRound : public AGameModeBase
{
	GENERATED_BODY()

public:

	ADecoyRound();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Menu confirm: title, then how to play, then the round; on an end screen it retries */
	UFUNCTION(BlueprintCallable, Category="Round")
	void Confirm();

	/** Menu cancel: back to the title, or quit from the title */
	UFUNCTION(BlueprintCallable, Category="Round")
	void Cancel();

	UFUNCTION(BlueprintPure, Category="Round")
	EDecoyPhase GetPhase() const { return Phase; }

	UFUNCTION(BlueprintPure, Category="Round")
	int32 GetStage() const { return Stage; }

	UFUNCTION(BlueprintPure, Category="Round")
	float GetTimeLeft() const { return TimeLeft; }

	void SetTimeLeft(float Seconds) { TimeLeft = Seconds; }

	double GetPhaseStartTime() const { return PhaseStart; }
	double GetStageStartTime() const { return StageStart; }
	const FString& GetEndReason() const { return EndReason; }
	int32 GetKills() const { return Kills; }
	int32 GetShots() const { return Shots; }
	float GetRoundTime() const { return TimeBefore + RoundLength - TimeLeft; }

	/** 1 the street, 2 the freight yard, 3 the quarantine camp */
	int32 GetLevel() const { return Level; }

	/** A level with generators and a steel gate: 2 or 3 */
	bool IsYard() const { return Level >= 2; }

	int32 GetGeneratorsOn() const { return GeneratorsOn; }
	int32 GetGeneratorCount() const { return GeneratorCount; }
	static const TCHAR* LevelName(int32 InLevel);

	/** 0 to 1 while the yard gate goes up */
	float GetGateProgress() const;

	FText GetObjective() const;
	FText GetHint() const;

	void OnPlayerDied();
	void OnZombieDied(ADecoyZombie* Zombie);
	void OnGunshot(const FVector& Location);

	/** An explosion pulls them like a shot */
	void OnLoudNoise(const FVector& Location);

	/** A car alarm keeps them away from the gate for its time */
	void OnAlarm(const FVector& Location, float Seconds);

	/** The yard: the gate starts to open and everything comes */
	void OnGenerator(const FVector& Location);

	/** True once most of the horde has left the gate */
	bool IsGateClear() const;

	static ADecoyRound* Get(const UObject* WorldContext);

protected:

	UPROPERTY(EditAnywhere, Category="Round", meta = (Units = "s"))
	float RoundLength = 180.0f;

	UPROPERTY(EditAnywhere, Category="Round")
	int32 MaxActiveZombies = 6;

	UPROPERTY(EditAnywhere, Category="Round")
	int32 MaxZombies = 10;

	/** Seconds after a zombie dies at the gate until another one comes out of the fog */
	UPROPERTY(EditAnywhere, Category="Round", meta = (Units = "s"))
	float ReinforceDelay = 1.6f;

	EDecoyPhase Phase = EDecoyPhase::Title;
	int32 Stage = 1;
	double LastScreenWidth = 0.0;
	float TimeLeft = 180.0f;
	double PhaseStart = 0.0;
	double StageStart = 0.0;
	double NextDirectorTime = 0.0;
	double NextReinforceTime = 0.0;
	double LureUntil = 0.0;
	double GateStart = 0.0;
	double NextFlash = 15.0;
	double FlashStart = -10.0;
	double ThunderAt = 0.0;
	float MoonIntensity = 0.0f;
	float TimeBefore = 0.0f;

	/** Seconds the yard gate needs */
	UPROPERTY(EditAnywhere, Category="Round", meta = (Units = "s"))
	float GateTime = 25.0f;

	int32 Level = 1;
	int32 GeneratorCount = 1;
	int32 GeneratorsOn = 0;
	float ReinforceScale = 1.0f;

	/** Markers never move or go away, so each is looked up once */
	mutable TMap<FName, TWeakObjectPtr<AActor>> Markers;

	/** Bodies on the ground, oldest first */
	TArray<TWeakObjectPtr<ADecoyZombie>> Corpses;

	UPROPERTY()
	TObjectPtr<class ULightComponent> Moon;

	void TickLightning();
	FString EndReason;
	int32 Kills = 0;
	int32 Shots = 0;
	int32 NextLook = 0;

	UPROPERTY()
	TArray<TObjectPtr<ADecoyZombie>> Zombies;

	UPROPERTY()
	TArray<TObjectPtr<UAudioComponent>> Loops;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Heartbeat;

	UPROPERTY()
	TObjectPtr<AActor> TitleCamera;

	virtual void BeginPlay() override;

	void SetPhase(EDecoyPhase NewPhase);
	void SetStage(int32 NewStage);
	void EndRound(bool bWon, const FString& Reason);
	void Restart(bool bSkipTitle);

	void SpawnStage(FName Tag, int32 ForStage);
	ADecoyZombie* SpawnZombie(const FVector& Location, float Yaw, int32 ForStage);
	void TickDirector();
	void TickHeartbeat(float DeltaSeconds);
	void TickTitleCamera();
	void StartLoop(const TCHAR* Name, float Volume);

	AActor* Marker(FName Tag) const;
	bool InMarker(FName Tag, const FVector& Location) const;
	ADecoyPlayerCharacter* Player() const;
};
