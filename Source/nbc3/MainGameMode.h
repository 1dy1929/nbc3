#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MainGameMode.generated.h"

class ASpawnVolume;
class UUserWidget;

USTRUCT(BlueprintType)
struct FWaveData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	float TimeLimit = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	int32 SpawnCount = 10;
};

UCLASS()
class NBC3_API AMainGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMainGameMode();

	UFUNCTION()
	void NotifyItemCollected();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	TArray<FWaveData> WaveDataList;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave")
	int32 CurrentWaveIndex;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave")
	float RemainingTime;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave")
	bool bWaveActive;

	// [버그 수정] 웨이브 정리 중 overlap/타이머가 다음 웨이브를 건드리지 못하게 막습니다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave")
	bool bWaveTransitioning;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wave")
	int32 RemainingItemCount;

	// [추가] 놓친 코인 한 개당 데미지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	float DamagePerMissedItem;

	// [추가] 다음 웨이브 시작 전 짧은 정리 시간입니다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	float WaveTransitionDelay;

	// [추가] BP_MainGameMode에서 WBP_GameOver를 지정합니다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> GameOverWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> GameOverWidget;

	UPROPERTY()
	TObjectPtr<ASpawnVolume> SpawnVolume;

	FTimerHandle WaveTimerHandle;
	FTimerHandle NextWaveTimerHandle;

	void FindSpawnVolume();
	void StartWave();
	void UpdateWaveTimer();

	// [수정] 시간 종료 여부를 받아 데미지를 구분
	void EndWave(bool bTimeExpired);

	void CompleteLevel();

	// [추가] 놓친 코인 수에 따라 플레이어에게 데미지 적용
	void ApplyMissedItemDamage();
	void ShowGameOver();
};
