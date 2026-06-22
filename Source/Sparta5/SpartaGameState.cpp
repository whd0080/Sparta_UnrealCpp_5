
#include "SpartaGameState.h"
#include "BaseItem.h"
#include "Blueprint/UserWidget.h"
#include "SpartaGameInstance.h"
#include "CoinItem.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "SpawnVolume.h"
#include "SpartaCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "SpartaPlayerController.h"


ASpartaGameState::ASpartaGameState()
{
	Score = 0;
	SpawnedCoinCount = 0;
	CollectedCoinCount = 0;
	LevelDuration = 30.f;
	CurrentLevelIndex = 0;
	MaxLevels = 3;
	CurrentWaveIndex = 0;
	SpawnedItemCount = 0;
	bFinishedSpawningCurrentWave = false;

	LevelMapNames.Add(TEXT("/Game/Maps/BasicLevel"));
	LevelMapNames.Add(TEXT("/Game/Maps/IntermedialLevel"));
	LevelMapNames.Add(TEXT("/Game/Maps/AdvancedLevel"));

	Waves.Add(FWaveData(40.f, 0.1f));
	Waves.Add(FWaveData(40.f, 0.05f));
	Waves.Add(FWaveData(40.f, 0.02f));
}

void ASpartaGameState::BeginPlay()
{
	Super::BeginPlay();

	const FString CurrentMapName = GetWorld() ? GetWorld()->GetMapName() : FString();
	if (CurrentMapName.Contains(TEXT("MenuLevel")))
	{
		return;
	}

	StartLevel();

	GetWorldTimerManager().SetTimer(
		HUDUpdateTimerHandle,
		this,
		&ASpartaGameState::UpdateHUD,
		0.1f,
		true
		);
}

void ASpartaGameState::AddScore(int32 Amount)
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		USpartaGameInstance* SpartaGameInstance = Cast<USpartaGameInstance>(GameInstance);
		if (SpartaGameInstance)
		{
			SpartaGameInstance->AddToScore(Amount);
		}
	}
}

void ASpartaGameState::StartLevel()
{
	if (APlayerController* PlayerController = GetWorld()->GetFirstPlayerController())
	{
		if (ASpartaPlayerController* SpartaPlayerController = Cast<ASpartaPlayerController>(PlayerController))
		{
			SpartaPlayerController->ShowGameHUD();
		}
	}
	
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		USpartaGameInstance* SpartaGameInstance = Cast<USpartaGameInstance>(GameInstance);
		if (SpartaGameInstance)
		{
			CurrentLevelIndex = SpartaGameInstance->CurrentLevelIndex;
		}
	}
	SpawnedCoinCount = 0;
	CollectedCoinCount = 0;
	CurrentWaveIndex = 0;
	SpawnedItemCount = 0;
	bFinishedSpawningCurrentWave = false;

	UpdateHUD();
	StartWave();
}

void ASpartaGameState::StartWave()
{
	if (!Waves.IsValidIndex(CurrentWaveIndex))
	{
		EndLevel();
		return;
	}

	ClearActiveItems();

	const FWaveData& CurrentWave = Waves[CurrentWaveIndex];
	GetWorldTimerManager().ClearTimer(ItemSpawnTimerHandle);

	SpawnedItemCount = 0;
	SpawnedCoinCount = 0;
	CollectedCoinCount = 0;
	bFinishedSpawningCurrentWave = false;

	UE_LOG(LogTemp, Warning, TEXT("Wave %d 시작!"), CurrentWaveIndex + 1);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			2.f,
			FColor::Yellow,
			FString::Printf(TEXT("Wave %d 시작!"), CurrentWaveIndex + 1)
		);
	}

	SpawnWaveItem();

	GetWorldTimerManager().SetTimer(
		ItemSpawnTimerHandle,
		this,
		&ASpartaGameState::SpawnWaveItem,
		FMath::Max(0.01f, CurrentWave.SpawnInterval),
		true
		);

	GetWorldTimerManager().SetTimer(
		WaveTimerHandle,
		this,
		&ASpartaGameState::OnWaveTimeUp,
		CurrentWave.WaveDuration,
		false
		);

	UpdateHUD();
}

void ASpartaGameState::OnLevelTimeUp()
{
	EndLevel();
}

void ASpartaGameState::OnWaveTimeUp()
{
	EndWave();
}

void ASpartaGameState::EndWave()
{
	GetWorldTimerManager().ClearTimer(WaveTimerHandle);
	GetWorldTimerManager().ClearTimer(ItemSpawnTimerHandle);
	ClearActiveItems();

	CurrentWaveIndex++;

	if (CurrentWaveIndex >= Waves.Num())
	{
		EndLevel();
		return;
	}

	StartWave();
}

void ASpartaGameState::ClearActiveItems()
{
	TArray<AActor*> FoundItems;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ABaseItem::StaticClass(), FoundItems);

	for (AActor* Item : FoundItems)
	{
		if (IsValid(Item))
		{
			Item->Destroy();
		}
	}
}

void ASpartaGameState::SpawnWaveItem()
{
	if (!Waves.IsValidIndex(CurrentWaveIndex))
	{
		GetWorldTimerManager().ClearTimer(ItemSpawnTimerHandle);
		return;
	}

	TArray<AActor*> FoundVolumes;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASpawnVolume::StaticClass(), FoundVolumes);

	if (FoundVolumes.Num() <= 0)
	{
		return;
	}

	const int32 RandomIndex = FMath::RandRange(0, FoundVolumes.Num() - 1);
	ASpawnVolume* SpawnVolume = Cast<ASpawnVolume>(FoundVolumes[RandomIndex]);
	if (!SpawnVolume)
	{
		return;
	}

	AActor* SpawnedActor = SpawnVolume->SpawnRandomItem();
	if (!SpawnedActor)
	{
		return;
	}

	SpawnedItemCount++;

	if (SpawnedActor->IsA(ACoinItem::StaticClass()))
	{
		SpawnedCoinCount++;
	}

	UpdateHUD();
}

void ASpartaGameState::OnCoinCollected()
{
	CollectedCoinCount++;

	UpdateHUD();
}

void ASpartaGameState::EndLevel()
{
	GetWorldTimerManager().ClearTimer(LevelTimerHandle);
	GetWorldTimerManager().ClearTimer(WaveTimerHandle);
	GetWorldTimerManager().ClearTimer(ItemSpawnTimerHandle);
	ClearActiveItems();
	CurrentLevelIndex++;
	
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		USpartaGameInstance* SpartaGameInstance = Cast<USpartaGameInstance>(GameInstance);
		if (SpartaGameInstance)
		{
			SpartaGameInstance->CurrentLevelIndex = CurrentLevelIndex;
		}
	}

	if (CurrentLevelIndex >= MaxLevels)
	{
		OnGameOver();
		return;
	}

	if (LevelMapNames.IsValidIndex(CurrentLevelIndex))
	{
		UGameplayStatics::OpenLevel(GetWorld(), LevelMapNames[CurrentLevelIndex]);
	}
	else
	{
		OnGameOver();
	}
}

void ASpartaGameState::UpdateHUD()
{
	if (APlayerController* PlayerController = GetWorld()->GetFirstPlayerController())
	{
		if (ASpartaPlayerController* SpartaPlayerController = Cast<ASpartaPlayerController>(PlayerController))
		{
			if (UUserWidget* HUDWidget = SpartaPlayerController->GetHUDWidget())
			{
				if (UTextBlock* TimeText = Cast<UTextBlock>(HUDWidget->GetWidgetFromName(TEXT("Time"))))
				{
					float RemainingTime = GetWorldTimerManager().GetTimerRemaining(WaveTimerHandle);
					TimeText->SetText(FText::FromString(FString::Printf(TEXT("Time: %.1f"), RemainingTime)));
				}
				
				if (UTextBlock* ScoreText = Cast<UTextBlock>(HUDWidget->GetWidgetFromName(TEXT("Score"))))
				{
					if (UGameInstance* GameInstance = GetGameInstance())
					{
						USpartaGameInstance* SpartaGameInstance = Cast<USpartaGameInstance>(GameInstance);
						if (SpartaGameInstance)
						{
							ScoreText->SetText(FText::FromString(FString::Printf(TEXT("Score: %d"), SpartaGameInstance->TotalScore)));
						}
					}					
				}
				
				if (UTextBlock* LevelIndexText = Cast<UTextBlock>(HUDWidget->GetWidgetFromName(TEXT("Level"))))
				{
					LevelIndexText->SetText(FText::FromString(FString::Printf(TEXT("Level: %d"),CurrentLevelIndex + 1)));
				}

				if (UTextBlock* WaveText = Cast<UTextBlock>(HUDWidget->GetWidgetFromName(TEXT("Wave"))))
				{
					WaveText->SetText(FText::FromString(FString::Printf(TEXT("Wave: %d / %d"), CurrentWaveIndex + 1, Waves.Num())));
				}

				if (ASpartaCharacter* PlayerCharacter = Cast<ASpartaCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
				{
					if (UTextBlock* HPText = Cast<UTextBlock>(HUDWidget->GetWidgetFromName(TEXT("HP"))))
					{
						HPText->SetText(FText::FromString(FString::Printf(TEXT("HP: %.0f / %.0f"), PlayerCharacter->GetHealth(), PlayerCharacter->GetMaxHealth())));
					}

					if (UProgressBar* HPBar = Cast<UProgressBar>(HUDWidget->GetWidgetFromName(TEXT("HPBar"))))
					{
						HPBar->SetPercent(PlayerCharacter->GetHealthPercent());
					}
				}
			}
		}	
	}
}


void ASpartaGameState::OnGameOver()
{
	GetWorldTimerManager().ClearTimer(LevelTimerHandle);
	GetWorldTimerManager().ClearTimer(WaveTimerHandle);
	GetWorldTimerManager().ClearTimer(ItemSpawnTimerHandle);
	
	if (APlayerController* PlayerController = GetWorld()->GetFirstPlayerController())
	{
		if (ASpartaPlayerController* SpartaPlayerController = Cast<ASpartaPlayerController>(PlayerController))
		{
			SpartaPlayerController->ShowMainMenu(true);
		}
	}
}
