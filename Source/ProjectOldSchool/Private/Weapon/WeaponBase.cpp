// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/WeaponBase.h"
#include "Weapon/WeaponDataAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "DrawDebugHelpers.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Character/EnemyBase.h"

// Sets default values
AWeaponBase::AWeaponBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	MeshComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MeshComp"));
	MeshComp->SetCastShadow(false); // 1인칭 그림자 제거
	RootComponent = MeshComp;
}

void AWeaponBase::InitializeWeapon(UWeaponDataAsset* InData, APawn* InOwnerPawn, USkeletalMeshComponent* InArmMesh)
{
    WeaponData = InData;
    OwnerPawn = InOwnerPawn;
    OwnerArmMesh = InArmMesh;

    if (WeaponData)
    {
        MeshComp->SetSkeletalMesh(WeaponData->WeaponMesh);
        bIsUnlocked = WeaponData->bUnlockedByDefault; // 데이터 에셋 설정에 따라 초기 해금 결정

        if (WeaponData->bUsesAmmo)
        {
            CurrentMagAmmo = WeaponData->MagazineCapacity;
            ReserveAmmo = WeaponData->MaxReserveAmmo / 2; // 시작 시 절반 지급 (원하는 대로 조정)
        }
    }
    else
    {
        MeshComp->SetSkeletalMesh(nullptr);
    }

    BroadcastAmmoUpdate();
}

void AWeaponBase::UnlockWeapon()
{
    bIsUnlocked = true;
}


void AWeaponBase::Fire()
{
    if (!WeaponData || !OwnerPawn || bIsReloading || bIsEquipping) return;

    // 연사 속도(FireRate) 체크
    const float CurrentTime = GetWorld()->GetTimeSeconds();
    if (CurrentTime - LastFireTime < WeaponData->FireRate) return;

    // 탄약 사용 무기일 경우 잔탄 체크
    if (WeaponData->bUsesAmmo)
    {
        if (CurrentMagAmmo <= 0)
        {
            // 빈 총 소리 재생 후 자동 재장전
            if (WeaponData->EmptyDryFireSound)
            {
                UGameplayStatics::PlaySoundAtLocation(this, WeaponData->EmptyDryFireSound, GetActorLocation());
            }
            StartReload();
            return;
        }

        CurrentMagAmmo--;
        BroadcastAmmoUpdate();
    }

    LastFireTime = CurrentTime;

    PlayFireAnimation();
    PlayFireEffects();
    PerformHitscan();
}



void AWeaponBase::StartReload()
{
    if (!WeaponData || !WeaponData->bUsesAmmo || bIsReloading || bIsEquipping) return;
    if (CurrentMagAmmo >= WeaponData->MagazineCapacity || ReserveAmmo <= 0) return;

    bIsReloading = true;
    PlayReloadAnimation();

    // 재장전 사운드 재생
    if (WeaponData->ReloadSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, WeaponData->ReloadSound, GetActorLocation());
    }

    GetWorldTimerManager().SetTimer(
        ReloadTimerHandle,
        this,
        &AWeaponBase::FinishReload,
        WeaponData->ReloadDuration,
        false
    );
}

void AWeaponBase::PlayFireEffects()
{
    if (!WeaponData) return;

    // 1. 격발음(또는 주먹 휘두르는 소리) 재생
    if (WeaponData->FireSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, WeaponData->FireSound, GetActorLocation());
    }

    // 2. 총구 화염(Muzzle Flash) 나이아가라 파티클 스폰
    if (WeaponData->MuzzleFlashVFX && MeshComp && MeshComp->GetSkeletalMeshAsset())
    {
        UNiagaraFunctionLibrary::SpawnSystemAttached(
            WeaponData->MuzzleFlashVFX,
            MeshComp,
            WeaponData->MuzzleSocketName,
            FVector::ZeroVector,
            FRotator::ZeroRotator,
            EAttachLocation::SnapToTarget,
            true // 파티클 재생 종료 시 자동 소멸
        );
    }
}

void AWeaponBase::SpawnImpactEffects(const FHitResult& HitResult)
{
    if (!WeaponData) return;

    // 맞은 대상이 적(AEnemyBase)인지 확인해 혈흔 vs 벽 스파크 분기
    const bool bHitEnemy = HitResult.GetActor() && HitResult.GetActor()->IsA(AEnemyBase::StaticClass());
    UNiagaraSystem* SelectedVFX = bHitEnemy ? WeaponData->FleshImpactVFX : WeaponData->DefaultImpactVFX;

    if (SelectedVFX)
    {
        // 피격 표면의 수직 방향(ImpactNormal)으로 파티클이 튀도록 회전값 계산
        const FRotator ImpactRotation = HitResult.ImpactNormal.Rotation();

        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(),
            SelectedVFX,
            HitResult.ImpactPoint,
            ImpactRotation
        );
    }
}

void AWeaponBase::CancelReload()
{
    if (bIsReloading)
    {
        GetWorldTimerManager().ClearTimer(ReloadTimerHandle);
        bIsReloading = false;
    }
}

void AWeaponBase::FinishReload()
{
    bIsReloading = false;
    if (!WeaponData) return;

    const int32 NeededAmmo = WeaponData->MagazineCapacity - CurrentMagAmmo;
    const int32 AmmoToReload = FMath::Min(NeededAmmo, ReserveAmmo);

    CurrentMagAmmo += AmmoToReload;
    ReserveAmmo -= AmmoToReload;

    BroadcastAmmoUpdate();
}
void AWeaponBase::AddReserveAmmo(int32 Amount)
{
    if (!WeaponData || !WeaponData->bUsesAmmo || Amount <= 0) return;

    ReserveAmmo = FMath::Clamp(ReserveAmmo + Amount, 0, WeaponData->MaxReserveAmmo);
    BroadcastAmmoUpdate();
}

void AWeaponBase::PlayEquipAnimation()
{
    bIsEquipping = true;

    if (WeaponData && WeaponData->ArmEquipMontage && OwnerArmMesh)
    {
        if (UAnimInstance* ArmAnimInst = OwnerArmMesh->GetAnimInstance())
        {
            ArmAnimInst->Montage_Play(WeaponData->ArmEquipMontage);
            OwnerArmMesh->TickAnimation(0.f, false);
            OwnerArmMesh->RefreshBoneTransforms();
        }
    }

    const float Duration = WeaponData ? WeaponData->EquipDuration : 0.3f;
    GetWorldTimerManager().ClearTimer(EquipTimerHandle);
    GetWorldTimerManager().SetTimer(EquipTimerHandle, this, &AWeaponBase::FinishEquip, Duration, false);

    BroadcastAmmoUpdate();
}

void AWeaponBase::FinishEquip()
{
    bIsEquipping = false;
}

void AWeaponBase::PlayUnequipAnimation()
{
    CancelReload();
    GetWorldTimerManager().ClearTimer(EquipTimerHandle);
    bIsEquipping = true; // 집어넣는 동안 사격 차단

    if (WeaponData && WeaponData->ArmUnequipMontage && OwnerArmMesh)
    {
        if (UAnimInstance* ArmAnimInst = OwnerArmMesh->GetAnimInstance())
        {
            ArmAnimInst->Montage_Play(WeaponData->ArmUnequipMontage);
        }
    }
}


void AWeaponBase::PlayReloadAnimation()
{
    if (!WeaponData) return;

    if (WeaponData->ArmReloadMontage && OwnerArmMesh)
    {
        if (UAnimInstance* ArmAnimInst = OwnerArmMesh->GetAnimInstance())
        {
            ArmAnimInst->Montage_Play(WeaponData->ArmReloadMontage);
        }
    }

    if (WeaponData->WeaponReloadMontage && MeshComp && MeshComp->GetSkeletalMeshAsset())
    {
        if (UAnimInstance* WeaponAnimInst = MeshComp->GetAnimInstance())
        {
            WeaponAnimInst->Montage_Play(WeaponData->WeaponReloadMontage);
        }
    }
}

void AWeaponBase::BroadcastAmmoUpdate()
{
    const bool bUses = WeaponData ? WeaponData->bUsesAmmo : false;
    OnAmmoChanged.Broadcast(CurrentMagAmmo, ReserveAmmo, bUses);
}

void AWeaponBase::PerformHitscan()
{
    AController* OwnerController = OwnerPawn->GetController();
    if (!OwnerController) return;

    FVector EyeLocation;
    FRotator EyeRotation;
    OwnerController->GetPlayerViewPoint(EyeLocation, EyeRotation);

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);
    QueryParams.AddIgnoredActor(OwnerPawn);

    bool bHitAnyEnemy = false; // 산탄총 중복 호출 방지 플래그

    // 펠릿 수만큼 반복 (주먹/권총 1회, 산탄총 N회)
    for (int32 i = 0; i < WeaponData->PelletCount; ++i)
    {
        FVector ShootDir = EyeRotation.Vector();

        // 탄퍼짐 적용 (산탄총)
        if (WeaponData->SpreadAngle > 0.f)
        {
            const float HalfAngleRad = FMath::DegreesToRadians(WeaponData->SpreadAngle * 0.5f);
            ShootDir = FMath::VRandCone(ShootDir, HalfAngleRad);
        }

        const FVector TraceEnd = EyeLocation + (ShootDir * WeaponData->Range);

        FHitResult HitResult;
        bool bHit = GetWorld()->LineTraceSingleByChannel(
            HitResult,
            EyeLocation,
            TraceEnd,
            ECC_Visibility,
            QueryParams
        );

        // 디버그 라인 (테스트 후 제거)
        DrawDebugLine(GetWorld(), EyeLocation, bHit ? HitResult.ImpactPoint : TraceEnd, FColor::Red, false, 1.0f);

        if (bHit && HitResult.GetActor())
        {
            SpawnImpactEffects(HitResult);

            if (HitResult.GetActor()->IsA(AEnemyBase::StaticClass()))
            {
                bHitAnyEnemy = true;
            }

            UGameplayStatics::ApplyPointDamage(
                HitResult.GetActor(),
                WeaponData->Damage,
                ShootDir,
                HitResult,
                OwnerController,
                this,
                UDamageType::StaticClass()
            );
        }
    }

    // 한 번의 사격에서 적을 한 명이라도 맞췄다면 히트마커 이벤트 발송
    if (bHitAnyEnemy)
    {
        OnEnemyHit.Broadcast();
    }
}


void AWeaponBase::PlayFireAnimation()
{
    if (!WeaponData) return;

    // 1. 1인칭 팔(FirstPersonArm) 몽타주 재생 (펀치 또는 총기 반동)
    if (WeaponData->ArmFireMontage && OwnerArmMesh)
    {
        if (UAnimInstance* ArmAnimInst = OwnerArmMesh->GetAnimInstance())
        {
            ArmAnimInst->Montage_Play(WeaponData->ArmFireMontage);
        }
    }

    // 2. 무기 자체 스켈레탈 메시 몽타주 재생 (권총 슬라이드, 샷건 펌프 등)
    if (WeaponData->WeaponFireMontage && MeshComp && MeshComp->GetSkeletalMeshAsset())
    {
        if (UAnimInstance* WeaponAnimInst = MeshComp->GetAnimInstance())
        {
            WeaponAnimInst->Montage_Play(WeaponData->WeaponFireMontage);
        }
    }
}


// Called when the game starts or when spawned
void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();
	
}

