#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpawnVolume.generated.h"

class UBoxComponent;

UCLASS()
class NBC3_API ASpawnVolume : public AActor
{
	GENERATED_BODY()

public:
	ASpawnVolume();

	// 실제 생성에 성공한 아이템 개수를 반환
	UFUNCTION(BlueprintCallable, Category = "Spawn")
	int32 SpawnItems(int32 SpawnCount);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	void ClearSpawnedItems();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spawn")
	TObjectPtr<UBoxComponent> SpawnArea;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TSubclassOf<AActor> ItemClass;

	// [추가] 플레이어와 너무 가까운 위치에는 코인을 만들지 않습니다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	float MinSpawnDistanceFromPlayer;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> SpawnedItems;

	FVector GetRandomPointInVolume() const;
};
