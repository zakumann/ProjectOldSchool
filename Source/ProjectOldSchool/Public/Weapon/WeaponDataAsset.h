// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WeaponDataAsset.generated.h"

class USkeletalMesh;
class UAnimMontage;

UENUM(BlueprintType)
enum class EWeaponType : uint8
{
	Melee       UMETA(DisplayName = "주먹/근접"),
	Hitscan     UMETA(DisplayName = "히트스캔")
};

/**
 * 
 */
UCLASS(BlueprintType)
class PROJECTOLDSCHOOL_API UWeaponDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
    // --- 기본 정보 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Info")
    FName WeaponName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Info")
    EWeaponType WeaponType = EWeaponType::Hitscan;

    // --- 외형 및 소켓 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
    TObjectPtr<USkeletalMesh> WeaponMesh; // 주먹일 경우 nullptr로 비워둠

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
    FName AttachSocketName = FName("WeaponSocket");

    // --- 전투 스탯 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
    float Damage = 20.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
    float Range = 10000.f; // 주먹은 약 150~200.f 로 설정

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
    float FireRate = 0.2f; // 연사 간격(초)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
    int32 PelletCount = 1; // 권총/주먹은 1, 산탄총은 8~12

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
    float SpreadAngle = 0.f; // 탄퍼짐 각도 (산탄총용)

    // --- 애니메이션 몽타주 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimMontage> ArmFireMontage;    // 1인칭 팔(FirstPersonArm) 공격/반동 모션

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimMontage> WeaponFireMontage; // 총기 자체(슬라이드 후퇴, 펌프 액션 등) 모션

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimMontage> ArmEquipMontage;   // 무기 꺼낼 때(1~3번 교체 시) 모션
};
