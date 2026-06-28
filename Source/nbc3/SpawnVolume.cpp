#include "SpawnVolume.h"

#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

ASpawnVolume::ASpawnVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	SpawnArea = CreateDefaultSubobject<UBoxComponent>(
		TEXT("SpawnArea")
	);

	SetRootComponent(SpawnArea);

	SpawnArea->SetCollisionEnabled(
		ECollisionEnabled::NoCollision
	);

	SpawnArea->SetBoxExtent(
		FVector(500.0f, 500.0f, 100.0f)
	);

	MinSpawnDistanceFromPlayer = 200.0f;
}

FVector ASpawnVolume::GetRandomPointInVolume() const
{
	const FVector Origin = SpawnArea->Bounds.Origin;
	const FVector Extent = SpawnArea->Bounds.BoxExtent;

	const AActor* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector PlayerLocation = PlayerPawn
		? PlayerPawn->GetActorLocation()
		: FVector::ZeroVector;

	// [추가] 몇 번 재시도해서 플레이어와 가까운 즉시 overlap 스폰을 피합니다.
	for (int32 Attempt = 0; Attempt < 20; Attempt++)
	{
		const FVector CandidateLocation =
			UKismetMathLibrary::RandomPointInBoundingBox(Origin, Extent);

		if (!PlayerPawn ||
			FVector::DistSquared(CandidateLocation, PlayerLocation) >=
			FMath::Square(MinSpawnDistanceFromPlayer))
		{
			return CandidateLocation;
		}
	}

	return UKismetMathLibrary::RandomPointInBoundingBox(Origin, Extent);
}

int32 ASpawnVolume::SpawnItems(int32 SpawnCount)
{
	if (!ItemClass)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("SpawnVolume의 ItemClass가 설정되지 않았습니다.")
		);

		return 0;
	}

	UWorld* World = GetWorld();

	if (!World)
	{
		return 0;
	}

	ClearSpawnedItems();

	int32 SuccessfullySpawnedCount = 0;

	for (int32 Index = 0; Index < SpawnCount; Index++)
	{
		const FVector SpawnLocation = GetRandomPointInVolume();

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		AActor* SpawnedActor = World->SpawnActor<AActor>(
			ItemClass,
			SpawnLocation,
			FRotator::ZeroRotator,
			SpawnParameters
		);

		if (IsValid(SpawnedActor))
		{
			SpawnedItems.Add(SpawnedActor);
			SuccessfullySpawnedCount++;
		}
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("아이템 %d개 생성"),
		SuccessfullySpawnedCount
	);

	return SuccessfullySpawnedCount;
}

void ASpawnVolume::ClearSpawnedItems()
{
	for (AActor* SpawnedItem : SpawnedItems)
	{
		if (IsValid(SpawnedItem))
		{
			SpawnedItem->Destroy();
		}
	}

	SpawnedItems.Empty();
}
