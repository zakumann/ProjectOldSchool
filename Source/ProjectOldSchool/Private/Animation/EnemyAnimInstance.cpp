// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/EnemyAnimInstance.h"
#include "Character/EnemyBase.h"
#include "GameFramework/CharacterMovementComponent.h"

void UEnemyAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	EnemyCharacter = Cast<AEnemyBase>(TryGetPawnOwner());
}

void UEnemyAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!EnemyCharacter)
	{
		EnemyCharacter = Cast<AEnemyBase>(TryGetPawnOwner());
		if (!EnemyCharacter) return;
	}

	bIsDead = EnemyCharacter->IsDead();
	GroundSpeed = EnemyCharacter->GetVelocity().Size2D();

	const bool bIsFalling = EnemyCharacter->GetCharacterMovement() ? EnemyCharacter->GetCharacterMovement()->IsFalling() : false;
	bIsMoving = !bIsDead && GroundSpeed > 10.f && !bIsFalling;

	// AEnemyBase에 설정된 Idle / Move 애니메이션 가져오기 (Move가 없으면 Idle로 대체)
	CurrentIdleAnim = EnemyCharacter->GetIdleAnim();
	CurrentMoveAnim = EnemyCharacter->GetMoveAnim() ? EnemyCharacter->GetMoveAnim() : CurrentIdleAnim.Get();
}