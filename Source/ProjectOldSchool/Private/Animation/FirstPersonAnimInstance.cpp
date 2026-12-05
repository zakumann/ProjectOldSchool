// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/FirstPersonAnimInstance.h"
#include "Character/FPSCharacter.h"
#include "Weapon/WeaponBase.h"
#include "Weapon/WeaponDataAsset.h"
#include "GameFramework/CharacterMovementComponent.h"

void UFirstPersonAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	
	PlayerCharacter = Cast<AFPSCharacter>(TryGetPawnOwner());
}

void UFirstPersonAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);

    if (!PlayerCharacter)
    {
        PlayerCharacter = Cast<AFPSCharacter>(TryGetPawnOwner());
        if (!PlayerCharacter) return;
    }

    // 1. 이동 속도 계산 (Idle <-> Walk 전환용)
    GroundSpeed = PlayerCharacter->GetVelocity().Size2D();
    bIsMoving = GroundSpeed > 10.f && !PlayerCharacter->GetCharacterMovement()->IsFalling();

    // 2. 현재 장착 중인 무기의 DataAsset에서 Idle / Walk 애니메이션 가져오기
    if (AWeaponBase* CurrentWeapon = PlayerCharacter->GetCurrentWeapon())
    {
        if (UWeaponDataAsset* WeaponData = CurrentWeapon->GetWeaponData())
        {
            CurrentIdleAnim = WeaponData->ArmIdleAnim;
            // Walk 애니메이션이 비어있다면 Idle 애니메이션으로 대체
            CurrentWalkAnim = WeaponData->ArmWalkAnim ? WeaponData->ArmWalkAnim : WeaponData->ArmIdleAnim;
        }
    }
}