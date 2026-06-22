
#pragma once

#include "CoreMinimal.h"
#include "SpartaGameInstance.h"
#include "GameFramework/GameState.h"
#include "SpartaGameState.generated.h"

USTRUCT(BlueprintType)
struct FWaveData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	float WaveDuration;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	int32 ItemSpawnCount;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	float SpawnInterval;

	FWaveData()
		: WaveDuration(30.f),
		  SpawnInterval(1.f)
	{
	}

	FWaveData(float InWaveDuration, float InSpawnInterval)
		: WaveDuration(InWaveDuration),
		  SpawnInterval(InSpawnInterval)
	{
	}
};

UCLASS()
class SPARTA5_API ASpartaGameState : public AGameState
{
	GENERATED_BODY()

public:
	ASpartaGameState();
	
	virtual void BeginPlay() override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Score")
	int32 Score;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coin")
	int32 SpawnedCoinCount;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coin")
	int32 CollectedCoinCount;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Level")
	float LevelDuration;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Level")
	int32 CurrentLevelIndex;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Level")
	int32 MaxLevels;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	TArray<FName> LevelMapNames;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	TArray<FWaveData> Waves;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave")
	int32 CurrentWaveIndex;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave")
	int32 SpawnedItemCount;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave")
	bool bFinishedSpawningCurrentWave;
	
	FTimerHandle LevelTimerHandle;
	FTimerHandle WaveTimerHandle;
	FTimerHandle ItemSpawnTimerHandle;
	FTimerHandle HUDUpdateTimerHandle;
	
	UFUNCTION(BlueprintPure, Category = "Score")
	int32 GetScore() const { return Score; }
	UFUNCTION(BlueprintCallable, Category = "Score")
	void AddScore(int32 Amount);
	UFUNCTION(BlueprintCallable, Category = "Level")
	void OnGameOver();
	
	
	void StartLevel();
	void OnLevelTimeUp();
	void StartWave();
	void OnWaveTimeUp();
	void EndWave();
	void ClearActiveItems();
	void SpawnWaveItem();
	void OnCoinCollected();
	
	void EndLevel();
	void UpdateHUD();
};
