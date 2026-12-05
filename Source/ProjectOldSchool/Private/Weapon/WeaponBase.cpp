// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/WeaponBase.h"
#include "Weapon/WeaponDataAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "DrawDebugHelpers.h"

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
    if (!WeaponData || !OwnerPawn || bIsReloading) return;

    // 연사 속도(FireRate) 체크
    const float CurrentTime = GetWorld()->GetTimeSeconds();
    if (CurrentTime - LastFireTime < WeaponData->FireRate) return;

    // 탄약 사용 무기일 경우 잔탄 체크
    if (WeaponData->bUsesAmmo)
    {
        if (CurrentMagAmmo <= 0)
        {
            // 탄창이 비었으면 자동 재장전 시도 (또는 빈 총 소리 재생)
            StartReload();
            return;
        }

        CurrentMagAmmo--;
        BroadcastAmmoUpdate();
    }

    LastFireTime = CurrentTime;

    PlayFireAnimation();
    PerformHitscan();
}

void AWeaponBase::StartReload()
{
    if (!WeaponData || !WeaponData->bUsesAmmo || bIsReloading) return;
    if (CurrentMagAmmo >= WeaponData->MagazineCapacity || ReserveAmmo <= 0) return;

    bIsReloading = true;
    PlayReloadAnimation();

    GetWorldTimerManager().SetTimer(
        ReloadTimerHandle,
        this,
        &AWeaponBase::FinishReload,
        WeaponData->ReloadDuration,
        false
    );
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
    if (WeaponData && WeaponData->ArmEquipMontage && OwnerArmMesh)
    {
        if (UAnimInstance* ArmAnimInst = OwnerArmMesh->GetAnimInstance())
        {
            ArmAnimInst->Montage_Play(WeaponData->ArmEquipMontage);
        }
    }
    BroadcastAmmoUpdate();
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

