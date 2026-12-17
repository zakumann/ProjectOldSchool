// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "EnemyAnimInstance.generated.h"

class AEnemyBase;
class UAnimSequence;
/**
 * 
 */
UCLASS()
class PROJECTOLDSCHOOL_API UEnemyAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	UPROPERTY(BlueprintReadOnly, Category = "References")
	TObjectPtr<AEnemyBase> EnemyCharacter;

	// AnimGraph의 Sequence Player에 연결할 변수
	UPROPERTY(BlueprintReadOnly, Category = "Enemy Animations")
	TObjectPtr<UAnimSequence> CurrentIdleAnim;

	UPROPERTY(BlueprintReadOnly, Category = "Enemy Animations")
	TObjectPtr<UAnimSequence> CurrentMoveAnim;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float GroundSpeed = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bIsMoving = false;

	UPROPERTY(BlueprintReadOnly, Category = "State")
	bool bIsDead = false;
};
