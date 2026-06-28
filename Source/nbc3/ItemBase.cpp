#include "ItemBase.h"
#include "MainGameMode.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "MainGameState.h"

AItemBase::AItemBase()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(
		TEXT("CollisionSphere")
	);
	SetRootComponent(CollisionSphere);

	CollisionSphere->InitSphereRadius(50.0f);
	CollisionSphere->SetCollisionEnabled(
		ECollisionEnabled::QueryOnly
	);
	CollisionSphere->SetCollisionResponseToAllChannels(
		ECR_Ignore
	);
	CollisionSphere->SetCollisionResponseToChannel(
		ECC_Pawn,
		ECR_Overlap
	);

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(
		TEXT("ItemMesh")
	);
	ItemMesh->SetupAttachment(CollisionSphere);

	ItemMesh->SetCollisionEnabled(
		ECollisionEnabled::NoCollision
	);

	ScoreValue = 10;
	bCollected = false;
}

void AItemBase::BeginPlay()
{
	Super::BeginPlay();

	CollisionSphere->OnComponentBeginOverlap.AddDynamic(
		this,
		&AItemBase::OnItemOverlap
	);
}

void AItemBase::OnItemOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	if (bCollected)
	{
		return;
	}

	if (!OtherActor || OtherActor == this)
	{
		return;
	}

	ACharacter* Character = Cast<ACharacter>(OtherActor);

	if (!Character)
	{
		return;
	}

	// [버그 수정] 첫 수집 순간에 바로 충돌을 꺼서 같은 코인의 중복 overlap을 막습니다.
	bCollected = true;
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetActorEnableCollision(false);

	AMainGameState* MainGameState =
		GetWorld()->GetGameState<AMainGameState>();

	if (MainGameState)
	{
		MainGameState->AddScore(ScoreValue);

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("아이템 획득! 점수: %d"),
			MainGameState->GetScore()
		);
	}
	AMainGameMode* MainGameMode =
		Cast<AMainGameMode>(GetWorld()->GetAuthGameMode());

	if (MainGameMode)
	{
		MainGameMode->NotifyItemCollected();
	}
	else
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MainGameMode를 찾지 못했습니다.")
		);
	}
	Destroy();
}
