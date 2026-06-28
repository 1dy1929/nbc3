#include "MainGameState.h"

AMainGameState::AMainGameState()
{
	CurrentLevel = 1;
	CurrentWave = 0;
	RemainingTime = 0.0f;
	Score = 0;
}

int32 AMainGameState::GetCurrentLevel() const
{
	return CurrentLevel;
}

int32 AMainGameState::GetCurrentWave() const
{
	return CurrentWave;
}

float AMainGameState::GetRemainingTime() const
{
	return RemainingTime;
}

int32 AMainGameState::GetScore() const
{
	return Score;
}

void AMainGameState::SetCurrentLevel(int32 NewLevel)
{
	CurrentLevel = FMath::Max(1, NewLevel);
}

void AMainGameState::SetCurrentWave(int32 NewWave)
{
	CurrentWave = FMath::Max(0, NewWave);
}

void AMainGameState::SetRemainingTime(float NewTime)
{
	RemainingTime = FMath::Max(0.0f, NewTime);
}

void AMainGameState::AddScore(int32 Amount)
{
	Score += Amount;
}

void AMainGameState::ResetScore()
{
	Score = 0;
}