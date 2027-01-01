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
	Won,
	Lost
};

/**
 *  Runs one round: title, four stages, timer, win and lose.
 *  Spawns zombies at actors tagged Z1, Z2 and Z3 (by stage), and reinforcements at Z4.
 *  Zones are actors tagged StageStreet, StageGate, DecoyZone and Exit; the actor's X, or its box, is what counts.
 */
UCLASS()
class DECOYHORDE_API ADecoyRound : public AGameModeBase
{
	GENERATED_BODY()

public:

	ADecoyRound();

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
	float GetRoundTime() const { return RoundLength - TimeLeft; }

	FText GetObjective() const;
	FText GetHint() const;

	void OnPlayerDied();
	void OnZombieDied(ADecoyZombie* Zombie);
	void OnGunshot(const FVector& Location);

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
	float ReinforceDelay = 1.0f;

	EDecoyPhase Phase = EDecoyPhase::Title;
	int32 Stage = 1;
	double LastScreenWidth = 0.0;
	float TimeLeft = 180.0f;
	double PhaseStart = 0.0;
	double StageStart = 0.0;
	double NextDirectorTime = 0.0;
	double NextReinforceTime = 0.0;
	double LureUntil = 0.0;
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
