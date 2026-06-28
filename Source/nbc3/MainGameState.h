#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "MainGameState.generated.h"

UCLASS()
class NBC3_API AMainGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AMainGameState();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game State")
	int32 CurrentLevel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game State")
	int32 CurrentWave;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game State")
	float RemainingTime;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game State")
	int32 Score;

public:
	UFUNCTION(BlueprintPure, Category = "Game State")
	int32 GetCurrentLevel() const;

	UFUNCTION(BlueprintPure, Category = "Game State")
	int32 GetCurrentWave() const;

	UFUNCTION(BlueprintPure, Category = "Game State")
	float GetRemainingTime() const;

	UFUNCTION(BlueprintPure, Category = "Game State")
	int32 GetScore() const;

	void SetCurrentLevel(int32 NewLevel);
	void SetCurrentWave(int32 NewWave);
	void SetRemainingTime(float NewTime);
	void AddScore(int32 Amount);
	void ResetScore();
};