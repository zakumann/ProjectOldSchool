// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/WeaponBase.h"
#include "Weapon/WeaponDataAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Kismet/GameplayStatics.h"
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

    if (WeaponData && WeaponData->WeaponMesh)
    {
        MeshComp->SetSkeletalMesh(WeaponData->WeaponMesh);
    }
    else
    {
        // 주먹(맨손)인 경우 무기 메시 숨김
        MeshComp->SetSkeletalMesh(nullptr);
    }
}

void AWeaponBase::Fire()
{
    if (!WeaponData || !OwnerPawn) return;

    // 연사 속도(FireRate) 체크
    const float CurrentTime = GetWorld()->GetTimeSeconds();
    if (CurrentTime - LastFireTime < WeaponData->FireRate) return;
    LastFireTime = CurrentTime;

    PlayFireAnimation();
    PerformHitscan();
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

void AWeaponBase::PlayEquipAnimation()
{
    if (WeaponData && WeaponData->ArmEquipMontage && OwnerArmMesh)
    {
        if (UAnimInstance* ArmAnimInst = OwnerArmMesh->GetAnimInstance())
        {
            ArmAnimInst->Montage_Play(WeaponData->ArmEquipMontage);
        }
    }
}



// Called when the game starts or when spawned
void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();
	
}

