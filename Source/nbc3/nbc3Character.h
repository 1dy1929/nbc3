// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "nbc3Character.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS(config = Game)
class NBC3_API Anbc3Character : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(
		VisibleAnywhere,
		BlueprintReadOnly,
		Category = Camera,
		meta = (AllowPrivateAccess = "true")
	)
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(
		VisibleAnywhere,
		BlueprintReadOnly,
		Category = Camera,
		meta = (AllowPrivateAccess = "true")
	)
	UCameraComponent* FollowCamera;

	/** Mapping Context */
	UPROPERTY(
		EditAnywhere,
		BlueprintReadOnly,
		Category = Input,
		meta = (AllowPrivateAccess = "true")
	)
	UInputMappingContext* DefaultMappingContext;

	/** Jump Input Action */
	UPROPERTY(
		EditAnywhere,
		BlueprintReadOnly,
		Category = Input,
		meta = (AllowPrivateAccess = "true")
	)
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(
		EditAnywhere,
		BlueprintReadOnly,
		Category = Input,
		meta = (AllowPrivateAccess = "true")
	)
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(
		EditAnywhere,
		BlueprintReadOnly,
		Category = Input,
		meta = (AllowPrivateAccess = "true")
	)
	UInputAction* LookAction;

protected:
	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	// [추가] 최대 체력
	UPROPERTY(
		EditAnywhere,
		BlueprintReadOnly,
		Category = "Health"
	)
	float MaxHealth;

	// [추가] 현재 체력
	UPROPERTY(
		VisibleAnywhere,
		BlueprintReadOnly,
		Category = "Health"
	)
	float CurrentHealth;

	// [추가] 사망 여부
	UPROPERTY(
		VisibleAnywhere,
		BlueprintReadOnly,
		Category = "Health"
	)
	bool bIsDead;

	virtual void NotifyControllerChanged() override;

	virtual void SetupPlayerInputComponent(
		class UInputComponent* PlayerInputComponent
	) override;

public:
	Anbc3Character();

	// [추가] 현재 체력 반환
	UFUNCTION(BlueprintPure, Category = "Health")
	float GetCurrentHealth() const;

	// [추가] 최대 체력 반환
	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxHealth() const;

	// [추가] 체력 비율 반환, ProgressBar에서 사용
	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const;

	// [추가] 데미지 적용
	UFUNCTION(BlueprintCallable, Category = "Health")
	void ApplyDamageAmount(float DamageAmount);

	// [추가] 체력 회복
	UFUNCTION(BlueprintCallable, Category = "Health")
	void Heal(float HealAmount);

	// [추가] 사망 여부 반환
	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsDead() const;

	/** Returns CameraBoom subobject **/
	FORCEINLINE USpringArmComponent* GetCameraBoom() const
	{
		return CameraBoom;
	}

	/** Returns FollowCamera subobject **/
	FORCEINLINE UCameraComponent* GetFollowCamera() const
	{
		return FollowCamera;
	}
};