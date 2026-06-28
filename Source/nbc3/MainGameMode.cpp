#include "MainGameMode.h"

#include "MainGameState.h"
#include "SpawnVolume.h"
#include "nbc3Character.h"

#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AMainGameMode::AMainGameMode()
{
	GameStateClass = AMainGameState::StaticClass();

	CurrentWaveIndex = 0;
	RemainingTime = 0.0f;
	RemainingItemCount = 0;
	bWaveActive = false;
	bWaveTransitioning = false;

	// [추가] 놓친 코인 1개당 체력 20 감소
	// [수정] 놓친 코인 1개당 체력 1칸을 잃습니다.
	DamagePerMissedItem = 1.0f;

	// [추가] 같은 프레임에서 EndWave -> StartWave가 이어지지 않게 합니다.
	WaveTransitionDelay = 0.5f;

	FWaveData Wave1;
	Wave1.TimeLimit = 10.0f;
	Wave1.SpawnCount = 5;

	FWaveData Wave2;
	Wave2.TimeLimit = 10.0f;
	Wave2.SpawnCount = 6;

	FWaveData Wave3;
	Wave3.TimeLimit = 10.0f;
	Wave3.SpawnCount = 7;

	WaveDataList.Add(Wave1);
	WaveDataList.Add(Wave2);
	WaveDataList.Add(Wave3);
}

void AMainGameMode::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogTemp, Warning, TEXT("MainGameMode started"));

	FindSpawnVolume();
	StartWave();
}

void AMainGameMode::StartWave()
{
	// [버그 수정] 이미 웨이브가 실행 중이면 중복 시작을 무시합니다.
	if (bWaveActive)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(NextWaveTimerHandle);
	bWaveTransitioning = false;

	if (!WaveDataList.IsValidIndex(CurrentWaveIndex))
	{
		CompleteLevel();
		return;
	}

	if (!SpawnVolume)
	{
		UE_LOG(LogTemp, Error, TEXT("Cannot start wave: SpawnVolume is missing."));
		return;
	}

	const FWaveData& CurrentWaveData = WaveDataList[CurrentWaveIndex];

	RemainingTime = CurrentWaveData.TimeLimit;
	RemainingItemCount = SpawnVolume->SpawnItems(CurrentWaveData.SpawnCount);

	AMainGameState* MainGameState = GetGameState<AMainGameState>();
	if (MainGameState)
	{
		MainGameState->SetCurrentWave(CurrentWaveIndex + 1);
		MainGameState->SetRemainingTime(RemainingTime);
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Wave %d started. TimeLimit: %.0f, Items: %d"),
		CurrentWaveIndex + 1,
		RemainingTime,
		RemainingItemCount
	);

	if (RemainingItemCount <= 0)
	{
		// [수정] 생성 실패는 시간 초과가 아니므로 데미지 없이 다음 웨이브로 넘어갑니다.
		bWaveActive = true;
		EndWave(false);
		return;
	}

	// [버그 수정] 새 웨이브의 아이템 수가 확정된 뒤에만 수집 이벤트를 받습니다.
	bWaveActive = true;

	GetWorldTimerManager().SetTimer(
		WaveTimerHandle,
		this,
		&AMainGameMode::UpdateWaveTimer,
		1.0f,
		true
	);
}

void AMainGameMode::UpdateWaveTimer()
{
	if (!bWaveActive || bWaveTransitioning)
	{
		return;
	}

	RemainingTime = FMath::Max(0.0f, RemainingTime - 1.0f);

	AMainGameState* MainGameState = GetGameState<AMainGameState>();
	if (MainGameState)
	{
		MainGameState->SetRemainingTime(RemainingTime);
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Wave %d remaining time: %.0f"),
		CurrentWaveIndex + 1,
		RemainingTime
	);

	if (RemainingTime <= 0.0f)
	{
		UE_LOG(LogTemp, Warning, TEXT("Wave time expired."));
		EndWave(true);
	}
}

void AMainGameMode::NotifyItemCollected()
{
	if (!bWaveActive || bWaveTransitioning)
	{
		return;
	}

	RemainingItemCount = FMath::Max(0, RemainingItemCount - 1);

	UE_LOG(LogTemp, Warning, TEXT("Remaining items: %d"), RemainingItemCount);

	if (RemainingItemCount <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("All items collected. Moving to next wave."));
		EndWave(false);
	}
}

void AMainGameMode::EndWave(bool bTimeExpired)
{
	if (!bWaveActive || bWaveTransitioning)
	{
		return;
	}

	bWaveActive = false;
	bWaveTransitioning = true;

	GetWorldTimerManager().ClearTimer(WaveTimerHandle);
	GetWorldTimerManager().ClearTimer(NextWaveTimerHandle);

	// [추가] 시간 초과일 때만 놓친 코인 수만큼 데미지를 적용합니다.
	if (bTimeExpired && RemainingItemCount > 0)
	{
		ApplyMissedItemDamage();
	}

	Anbc3Character* PlayerCharacter = Cast<Anbc3Character>(
		UGameplayStatics::GetPlayerCharacter(this, 0)
	);

	if (SpawnVolume)
	{
		SpawnVolume->ClearSpawnedItems();
	}

	RemainingItemCount = 0;

	UE_LOG(LogTemp, Warning, TEXT("Wave %d ended."), CurrentWaveIndex + 1);

	if (PlayerCharacter && PlayerCharacter->IsDead())
	{
		bWaveTransitioning = false;

		UE_LOG(LogTemp, Error, TEXT("Player died. Game over."));
		ShowGameOver();
		return;
	}

	CurrentWaveIndex++;

	if (!WaveDataList.IsValidIndex(CurrentWaveIndex))
	{
		bWaveTransitioning = false;
		CompleteLevel();
		return;
	}

	// [버그 수정] 다음 웨이브는 짧은 지연 뒤 시작해서 이전 overlap 이벤트와 분리합니다.
	GetWorldTimerManager().SetTimer(
		NextWaveTimerHandle,
		this,
		&AMainGameMode::StartWave,
		WaveTransitionDelay,
		false
	);
}

// [추가] 놓친 코인 수에 따른 데미지 계산
void AMainGameMode::ApplyMissedItemDamage()
{
	if (RemainingItemCount <= 0)
	{
		return;
	}

	const float TotalDamage = RemainingItemCount * DamagePerMissedItem;

	Anbc3Character* PlayerCharacter = Cast<Anbc3Character>(
		UGameplayStatics::GetPlayerCharacter(this, 0)
	);

	if (!PlayerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("Cannot apply damage: player character is missing."));
		return;
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Missed %d items. Damage: %.0f"),
		RemainingItemCount,
		TotalDamage
	);

	PlayerCharacter->ApplyDamageAmount(TotalDamage);
}

void AMainGameMode::CompleteLevel()
{
	bWaveActive = false;
	bWaveTransitioning = false;

	GetWorldTimerManager().ClearTimer(WaveTimerHandle);
	GetWorldTimerManager().ClearTimer(NextWaveTimerHandle);

	if (SpawnVolume)
	{
		SpawnVolume->ClearSpawnedItems();
	}

	const FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(this);
	FName NextLevelName = NAME_None;

	if (CurrentLevelName == TEXT("Level_01"))
	{
		NextLevelName = TEXT("Level_02");
	}
	else if (CurrentLevelName == TEXT("Level_02"))
	{
		NextLevelName = TEXT("Level_03");
	}
	else if (CurrentLevelName == TEXT("Level_03"))
	{
		NextLevelName = TEXT("MainMenu");
	}

	UE_LOG(LogTemp, Warning, TEXT("All waves completed in %s."), *CurrentLevelName);

	if (NextLevelName != NAME_None)
	{
		UE_LOG(LogTemp, Warning, TEXT("Opening next level: %s"), *NextLevelName.ToString());
		UGameplayStatics::OpenLevel(this, NextLevelName);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("No next level configured."));
	}
}

void AMainGameMode::FindSpawnVolume()
{
	AActor* FoundActor = UGameplayStatics::GetActorOfClass(
		this,
		ASpawnVolume::StaticClass()
	);

	SpawnVolume = Cast<ASpawnVolume>(FoundActor);

	if (SpawnVolume)
	{
		UE_LOG(LogTemp, Warning, TEXT("SpawnVolume found."));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("SpawnVolume not found."));
	}
}

void AMainGameMode::ShowGameOver()
{
	if (GameOverWidget)
	{
		return;
	}

	if (!GameOverWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("GameOverWidgetClass is not assigned in BP_MainGameMode."));
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!PlayerController)
	{
		UE_LOG(LogTemp, Error, TEXT("Cannot show GameOver UI: player controller is missing."));
		return;
	}

	GameOverWidget = CreateWidget<UUserWidget>(PlayerController, GameOverWidgetClass);
	if (!GameOverWidget)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to create GameOver widget."));
		return;
	}

	GameOverWidget->AddToViewport(100);

	PlayerController->SetShowMouseCursor(true);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(GameOverWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PlayerController->SetInputMode(InputMode);

	UGameplayStatics::SetGamePaused(this, true);

	UE_LOG(LogTemp, Warning, TEXT("GameOver UI shown."));
}
