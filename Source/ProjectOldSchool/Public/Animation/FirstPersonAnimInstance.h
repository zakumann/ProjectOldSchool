// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "FirstPersonAnimInstance.generated.h"

class AFPSCharacter;
class UAnimSequence;

/**
 * 
 */
UCLASS()
class PROJECTOLDSCHOOL_API UFirstPersonAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
	
public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
    UPROPERTY(BlueprintReadOnly, Category = "References")
    TObjectPtr<AFPSCharacter> PlayerCharacter;

    // AnimGraph의 Sequence Player 노드에 직접 연결할 변수들
    UPROPERTY(BlueprintReadOnly, Category = "Weapon Animations")
    TObjectPtr<UAnimSequence> CurrentIdleAnim;

    UPROPERTY(BlueprintReadOnly, Category = "Weapon Animations")
    TObjectPtr<UAnimSequence> CurrentWalkAnim;

    UPROPERTY(BlueprintReadOnly, Category = "Movement")
    float GroundSpeed = 0.f;

    UPROPERTY(BlueprintReadOnly, Category = "Movement")
    bool bIsMoving = false;
};
