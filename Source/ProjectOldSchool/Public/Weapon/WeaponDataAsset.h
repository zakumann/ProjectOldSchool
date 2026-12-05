// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WeaponDataAsset.generated.h"

class USkeletalMesh;
class UAnimMontage;
class UAnimSequence;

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

    // --- 탄약 및 재장전 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo")
    bool bUsesAmmo = true; // 주먹은 false, 권총/산탄총은 true

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (EditCondition = "bUsesAmmo"))
    int32 MagazineCapacity = 12; // 한 탄창 장탄수 (권총 12, 산탄총 6 등)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (EditCondition = "bUsesAmmo"))
    int32 MaxReserveAmmo = 60; // 최대 보유 가능 예비 탄약

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (EditCondition = "bUsesAmmo"))
    float ReloadDuration = 1.5f; // 재장전 소요 시간(초)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Info")
    bool bUnlockedByDefault = false; // 주먹은 true, 습득해야 하는 총기는 false

    // --- 애니메이션 몽타주 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimMontage> ArmFireMontage;    // 1인칭 팔(FirstPersonArm) 공격/반동 모션

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimMontage> WeaponFireMontage; // 총기 자체(슬라이드 후퇴, 펌프 액션 등) 모션

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimMontage> ArmEquipMontage;   // 무기 꺼낼 때(1~3번 교체 시) 모션

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (EditCondition = "bUsesAmmo"))
    TObjectPtr<UAnimMontage> ArmReloadMontage; // 1인칭 팔 재장전 몽타주

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation", meta = (EditCondition = "bUsesAmmo"))
    TObjectPtr<UAnimMontage> WeaponReloadMontage; // 총기 자체 재장전 몽타주

    // --- 무기별 기본 자세 (Idle / Walk) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Locomotion")
    TObjectPtr<UAnimSequence> ArmIdleAnim; // 무기를 들고 서 있을 때의 팔 자세

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Locomotion")
    TObjectPtr<UAnimSequence> ArmWalkAnim; // 무기를 들고 이동할 때의 팔 애니메이션 (없으면 Idle과 동일하게 설정 가능)
};
