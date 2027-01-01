// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WeaponDataAsset.generated.h"

class USkeletalMesh;
class UAnimMontage;
class UAnimSequence;
class UNiagaraSystem;
class USoundBase;
class AProjectileBase;

UENUM(BlueprintType)
enum class EWeaponType : uint8
{
	Melee       UMETA(DisplayName = "주먹/근접"),
	Hitscan     UMETA(DisplayName = "히트스캔"),
    Projectile  UMETA(DisplayName = "투사체"),
    Beam        UMETA(DisplayName = "빔")
};

UENUM(BlueprintType)
enum class EAmmoType : uint8
{
    None        UMETA(DisplayName = "탄약 없음"),
    Pistol      UMETA(DisplayName = "권총탄"),
    Shell       UMETA(DisplayName = "산탄"),
    Rifle       UMETA(DisplayName = "소총탄"),
    Grenade     UMETA(DisplayName = "유탄"),
    Rocket      UMETA(DisplayName = "로켓"),
    Plasma      UMETA(DisplayName = "플라즈마 셀")
};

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

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Info")
    bool bUnlockedByDefault = false; // 주먹은 true, 습득해야 하는 총기는 false

    // --- 외형 및 소켓 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
    TObjectPtr<USkeletalMesh> WeaponMesh; // 주먹일 경우 nullptr로 비워둠

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visual")
    FName AttachSocketName = FName("WeaponSocket");

    // --- 공통 전투 스탯 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
    float Damage = 20.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
    float FireRate = 0.2f; // 연사 간격(초)

    // --- 전투 스탯 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
    float Range = 10000.f; // 주먹은 약 150~200.f 로 설정  

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
    int32 PelletCount = 1; // 권총/주먹은 1, 산탄총은 8~12

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
    float SpreadAngle = 0.f; // 탄퍼짐 각도 (산탄총용)

    // --- 투사체 전용 스탯 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Projectile", meta = (EditCondition = "WeaponType == EWeaponType::Projectile"))
    TSubclassOf<AProjectileBase> ProjectileClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Projectile", meta = (EditCondition = "WeaponType == EWeaponType::Projectile"))
    float ProjectileSpeed = 2000.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Projectile", meta = (EditCondition = "WeaponType == EWeaponType::Projectile"))
    float ExplosionRadius = 300.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Projectile", meta = (EditCondition = "WeaponType == EWeaponType::Projectile"))
    int32 MaxBounceCount = 3; // 유탄: 2~3회, 로켓/플라즈마: 0회(즉시 폭발)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Projectile", meta = (EditCondition = "WeaponType == EWeaponType::Projectile"))
    float FuseTime = 3.0f; // 튕김 횟수와 무관하게 일정 시간 후 폭발하는 안전장치

    // --- 탄약 및 재장전 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo")
    bool bUsesAmmo = true; // 주먹은 false, 권총/산탄총은 true

    // True면 탄창/재장전 없이 캐릭터의 예비 탄약 풀(AmmoPool)에서 직접 차감 (퀘이크 라이트닝건/하프라이프 글루온건 방식)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (EditCondition = "bUsesAmmo"))
    bool bConsumeDirectlyFromReserve = false;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (EditCondition = "bUsesAmmo"))
    EAmmoType AmmoType = EAmmoType::Pistol;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (EditCondition = "bUsesAmmo"))
    int32 MagazineCapacity = 12; // 한 탄창 장탄수 (권총 12, 산탄총 6 등)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (EditCondition = "bUsesAmmo"))
    int32 InitialBonusReserveAmmo = 24; // 무기 첫 해금 시 캐릭터 탄약 풀에 넣어줄 초기 예비 탄약

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (EditCondition = "bUsesAmmo"))
    float ReloadDuration = 1.5f; // 재장전 소요 시간(초)

    // --- 비주얼 이펙트 (Niagara VFX) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effects|VFX")
    FName MuzzleSocketName = FName("MuzzleSocket"); // 총기 메시의 총구 소켓 이름

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effects|VFX")
    TObjectPtr<UNiagaraSystem> MuzzleFlashVFX; // 총구 화염 (주먹은 None)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effects|VFX")
    TObjectPtr<UNiagaraSystem> DefaultImpactVFX; // 벽/바닥 피격 시 스파크 및 먼지

    // ---  한 발씩 장전 (샷건, 드럼형 유탄발사기 등) ---
    // True면 재장전 몽타주의 Start -> Loop(1발) -> End 순서로 재장전
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (EditCondition = "bUsesAmmo"))
    bool bReloadPerShell = false;

    // Loop 섹션의 어느 지점에서 탄이 들어가는지 (0 ~ 1)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (EditCondition = "bReloadPerShell", ClampMin = "0.1", ClampMax = "0.9"))
    float ShellInsertRatio = 0.6f;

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

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimMontage> ArmUnequipMontage; // 무기를 집어넣을 때 모션 (없으면 기본 딜레이만 적용)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
    float UnequipDuration = 0.25f; // 기존 무기를 집어넣는 데 걸리는 시간(초)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
    float EquipDuration = 0.35f; // 새 무기를 꺼내는 동안 사격/재장전을 막을 시간(초)

    // --- 사운드 (Audio) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effects|Audio")
    TObjectPtr<USoundBase> FireSound; // 격발음 (주먹은 휘두르는 바람 소리)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effects|Audio")
    TObjectPtr<USoundBase> EmptyDryFireSound; // 탄약이 0발일 때 찰칵거리는 소리

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effects|Audio")
    TObjectPtr<USoundBase> ReloadSound; // 재장전 효과음

    // --- Beam 무기 전용 설정 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Beam", meta = (EditCondition = "WeaponType == EWeaponType::Beam"))
    TObjectPtr<USoundBase> BeamLoopSound; // 누르고 있는 동안 반복 재생될 빔 사운드 (SoundWave/Cue에 Looping 체크 권장)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Beam", meta = (EditCondition = "WeaponType == EWeaponType::Beam"))
    TObjectPtr<USoundBase> BeamStopSound; // 빔이 끊길 때 재생할 잔향음 (선택 사항)

    // --- 빔(Beam) 무기 전용 설정 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Beam", meta = (EditCondition = "WeaponType == EWeaponType::Beam"))
    TObjectPtr<UNiagaraSystem> BeamVFX; // 빔 나이아가라 (User.BeamEnd 벡터 파라미터로 끝점 전달)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effects|VFX")
    TObjectPtr<UNiagaraSystem> FleshImpactVFX; // 적(EnemyBase) 피격 시 혈흔 이펙트

    // --- 무기별 기본 자세 (Idle / Walk) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Locomotion")
    TObjectPtr<UAnimSequence> ArmIdleAnim; // 무기를 들고 서 있을 때의 팔 자세

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Locomotion")
    TObjectPtr<UAnimSequence> ArmWalkAnim; // 무기를 들고 이동할 때의 팔 애니메이션 (없으면 Idle과 동일하게 설정 가능)
};
