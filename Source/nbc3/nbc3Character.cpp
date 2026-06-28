// Copyright Epic Games, Inc. All Rights Reserved.

#include "nbc3Character.h"

#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

//////////////////////////////////////////////////////////////////////////
// Anbc3Character

Anbc3Character::Anbc3Character()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// Don't rotate when the controller rotates.
	// Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate =
		FRotator(0.0f, 500.0f, 0.0f);

	GetCharacterMovement()->JumpZVelocity = 700.0f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.0f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.0f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(
		TEXT("CameraBoom")
	);

	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(
		TEXT("FollowCamera")
	);

	FollowCamera->SetupAttachment(
		CameraBoom,
		USpringArmComponent::SocketName
	);

	FollowCamera->bUsePawnControlRotation = false;

	// [추가] 체력 초기화
	// [수정] 체력을 코인 개수 기준으로 보기 쉽게 5칸으로 사용합니다.
	MaxHealth = 5.0f;
	CurrentHealth = MaxHealth;

	// [추가] 게임 시작 시 살아 있는 상태
	bIsDead = false;
}

//////////////////////////////////////////////////////////////////////////
// Input

void Anbc3Character::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// Add Input Mapping Context
	if (APlayerController* PlayerController =
		Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<
				UEnhancedInputLocalPlayerSubsystem
			>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(
				DefaultMappingContext,
				0
			);
		}
	}
}

void Anbc3Character::SetupPlayerInputComponent(
	UInputComponent* PlayerInputComponent
)
{
	if (UEnhancedInputComponent* EnhancedInputComponent =
		Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(
			JumpAction,
			ETriggerEvent::Started,
			this,
			&ACharacter::Jump
		);

		EnhancedInputComponent->BindAction(
			JumpAction,
			ETriggerEvent::Completed,
			this,
			&ACharacter::StopJumping
		);

		// Moving
		EnhancedInputComponent->BindAction(
			MoveAction,
			ETriggerEvent::Triggered,
			this,
			&Anbc3Character::Move
		);

		// Looking
		EnhancedInputComponent->BindAction(
			LookAction,
			ETriggerEvent::Triggered,
			this,
			&Anbc3Character::Look
		);
	}
	else
	{
		UE_LOG(
			LogTemplateCharacter,
			Error,
			TEXT(
				"'%s' Failed to find an Enhanced Input component!"
			),
			*GetNameSafe(this)
		);
	}
}

void Anbc3Character::Move(const FInputActionValue& Value)
{
	// [추가] 사망한 상태에서는 이동하지 않음
	if (bIsDead)
	{
		return;
	}

	const FVector2D MovementVector =
		Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		const FRotator Rotation =
			Controller->GetControlRotation();

		const FRotator YawRotation(
			0.0f,
			Rotation.Yaw,
			0.0f
		);

		const FVector ForwardDirection =
			FRotationMatrix(YawRotation)
			.GetUnitAxis(EAxis::X);

		const FVector RightDirection =
			FRotationMatrix(YawRotation)
			.GetUnitAxis(EAxis::Y);

		AddMovementInput(
			ForwardDirection,
			MovementVector.Y
		);

		AddMovementInput(
			RightDirection,
			MovementVector.X
		);
	}
}

void Anbc3Character::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector =
		Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

//////////////////////////////////////////////////////////////////////////
// Health

// [추가] 현재 체력 반환
float Anbc3Character::GetCurrentHealth() const
{
	return CurrentHealth;
}

// [추가] 최대 체력 반환
float Anbc3Character::GetMaxHealth() const
{
	return MaxHealth;
}

// [추가] 체력 비율 반환
float Anbc3Character::GetHealthPercent() const
{
	if (MaxHealth <= 0.0f)
	{
		return 0.0f;
	}

	return CurrentHealth / MaxHealth;
}

// [추가] 데미지 처리
void Anbc3Character::ApplyDamageAmount(
	float DamageAmount
)
{
	// [추가] 이미 사망했거나 잘못된 데미지면 무시
	if (bIsDead || DamageAmount <= 0.0f)
	{
		return;
	}

	CurrentHealth = FMath::Clamp(
		CurrentHealth - DamageAmount,
		0.0f,
		MaxHealth
	);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("현재 체력: %.0f / %.0f"),
		CurrentHealth,
		MaxHealth
	);

	if (CurrentHealth <= 0.0f)
	{
		// [추가] 사망 상태로 변경하여 중복 사망 방지
		bIsDead = true;

		// [추가] 사망 시 점프 중지
		StopJumping();

		// [추가] 사망 시 이동 즉시 정지
		GetCharacterMovement()->StopMovementImmediately();

		// [추가] 사망 시 이동 컴포넌트 비활성화
		GetCharacterMovement()->DisableMovement();

		UE_LOG(
			LogTemp,
			Error,
			TEXT("플레이어 사망")
		);
	}
}

// [추가] 체력 회복
void Anbc3Character::Heal(float HealAmount)
{
	// [추가] 사망 상태에서는 회복하지 않음
	if (bIsDead || HealAmount <= 0.0f)
	{
		return;
	}

	CurrentHealth = FMath::Clamp(
		CurrentHealth + HealAmount,
		0.0f,
		MaxHealth
	);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("체력 회복: %.0f / %.0f"),
		CurrentHealth,
		MaxHealth
	);
}

// [추가] 사망 여부 반환
bool Anbc3Character::IsDead() const
{
	return bIsDead;
}
