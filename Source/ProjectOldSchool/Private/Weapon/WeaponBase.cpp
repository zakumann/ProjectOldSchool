// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/WeaponBase.h"
#include "Weapon/WeaponDataAsset.h"
#include "Weapon/ProjectileBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Perception/AISense_Hearing.h"
#include "Character/EnemyBase.h"
#include "Character/FPSCharacter.h"
#include "NiagaraComponent.h"
#include "Camera/CameraComponent.h"

#include "Components/AudioComponent.h"

namespace
{
    const FName ReloadStartSection(TEXT("Start"));
    const FName ReloadLoopSection(TEXT("Loop"));
    const FName ReloadEndSection(TEXT("End"));
}

// Sets default values
AWeaponBase::AWeaponBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
	MeshComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MeshComp"));
	MeshComp->SetCastShadow(false); // 1인칭 그림자 제거

    // [추가] 총기 메시에도 1인칭 렌더링 및 소유자 전용 가시성 적용
    MeshComp->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    MeshComp->bOnlyOwnerSee = true;
    MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MeshComp->bUseAttachParentBound = true;
    MeshComp->SetReceivesDecals(false);
    MeshComp->SetBoundsScale(10.0f);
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
        MeshComp->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
        bIsUnlocked = WeaponData->bUnlockedByDefault; // 데이터 에셋 설정에 따라 초기 해금 결정

        if (OwnerArmMesh && MeshComp)
        {
            // 팔 메쉬가 애니메이션과 본 트랜스폼을 먼저 갱신한 뒤 무기 메쉬가 갱신되도록 보장
            MeshComp->AddTickPrerequisiteComponent(OwnerArmMesh);
        }

        if (WeaponData->bUsesAmmo)
        {
            CurrentMagAmmo = WeaponData->bConsumeDirectlyFromReserve ? 0 : WeaponData->MagazineCapacity;

            // 기본 해금 무기라면 초기 보너스 탄약을 캐릭터 탄약 풀에 지급
            if (bIsUnlocked && WeaponData->InitialBonusReserveAmmo > 0)
            {
                if (AFPSCharacter* Charactger = Cast<AFPSCharacter>(OwnerPawn))
                {
                    Charactger->AddAmmo(WeaponData->AmmoType, WeaponData->InitialBonusReserveAmmo);
                }
            }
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

int32 AWeaponBase::GetReserveAmmo() const
{
    if (!WeaponData || !WeaponData->bUsesAmmo) return 0;

    if (const AFPSCharacter* Character = Cast<AFPSCharacter>(OwnerPawn))
    {
        return Character->GetReserveAmmo(WeaponData->AmmoType);
    }
    return 0;
}

void AWeaponBase::Fire()
{
    if (!WeaponData || !OwnerPawn || bIsReloading || bIsEquipping) return;

    // 빔(Beam) 무기 전용 분기
    if (WeaponData->WeaponType == EWeaponType::Beam)
    {
        if (!bIsFiringBeam)
        {
            StartBeam();
        }
        return;
    }

    // 연사 속도(FireRate) 체크
    const float CurrentTime = GetWorld()->GetTimeSeconds();
    if (CurrentTime - LastFireTime < WeaponData->FireRate) return;

    // 탄약 사용 무기일 경우 잔탄 체크 : 빔 무기 일시 바로 발사
    if (WeaponData->bUsesAmmo)
    {
        if (WeaponData->bConsumeDirectlyFromReserve)
        {
            AFPSCharacter* Character = Cast<AFPSCharacter>(OwnerPawn);
            if (!Character || Character->ConsumeAmmo(WeaponData->AmmoType, 1) <= 0)
            {
                LastFireTime = CurrentTime;
                if (WeaponData->EmptyDryFireSound)
                {
                    UGameplayStatics::PlaySoundAtLocation(this, WeaponData->EmptyDryFireSound, GetActorLocation());
                }
                return;
            }
            BroadcastAmmoUpdate();
        }
        else
        {
            if (CurrentMagAmmo <= 0)
            {
                // 누르고 있어도 FireRate 간격으로만 반응
                LastFireTime = CurrentTime;
                if (!bPlayedEmptySoundThisPress)
                {
                    bPlayedEmptySoundThisPress = true;
                    // 빈 총 소리 재생 후 자동 재장전
                    if (WeaponData->EmptyDryFireSound)
                    {
                        UGameplayStatics::PlaySoundAtLocation(this, WeaponData->EmptyDryFireSound, GetActorLocation());
                    }
                }
                StartReload();
                return;
            }

            CurrentMagAmmo--;
            BroadcastAmmoUpdate();
        }
    }

    LastFireTime = CurrentTime;

    PlayFireAnimation();
    PlayFireEffects();

    if (WeaponData->WeaponType == EWeaponType::Projectile)
    {
        FireProjectile();
    }
    else
    {
        PerformHitscan();
    }

    if(OwnerPawn)
    {
        // 1.0f = 기본 소음 크기, 2500.f = 최대 전달 거리
        UAISense_Hearing::ReportNoiseEvent(
            GetWorld(),
            OwnerPawn->GetActorLocation(),
            1.0f,
            OwnerPawn,
            2500.f
        );
    }
}

void AWeaponBase::StopFire()
{
    bPlayedEmptySoundThisPress = false; // [추가] 버튼을 떼면 잠금 해제

    if (bIsFiringBeam)
    {
        StopBeam();
    }
}




void AWeaponBase::StartReload()
{
    // [수정] Beam 계열이거나 예비 탄약 직접 소모 무기는 재장전 전면 비활성화
    if (!WeaponData || !WeaponData->bUsesAmmo || WeaponData->bConsumeDirectlyFromReserve || WeaponData->WeaponType == EWeaponType::Beam || bIsReloading || bIsEquipping)
    {
        return;
    }

    if (CurrentMagAmmo >= WeaponData->MagazineCapacity || GetReserveAmmo() <= 0) return;

    // 샷건: 한 발씩 장전
    if (WeaponData->bReloadPerShell && StartShellReload()) return;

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

void AWeaponBase::StartBeam()
{
    if (!WeaponData || !OwnerPawn) return;

    // 잔탄 확인
    if (WeaponData->bUsesAmmo)
    {
        const bool bHasAmmo = WeaponData->bConsumeDirectlyFromReserve ? (GetReserveAmmo() > 0) : (CurrentMagAmmo > 0);
        if (!bHasAmmo)
        {
            // 버튼을 누른 상태에서 아직 빈 총 소리를 내지 않았을 때만 1회 재생
            if (!bPlayedEmptySoundThisPress)
            {
                bPlayedEmptySoundThisPress = true;
                if (WeaponData->EmptyDryFireSound)
                {
                    UGameplayStatics::PlaySoundAtLocation(this, WeaponData->EmptyDryFireSound, GetActorLocation());
                }
            }
            return;
        }
    }

    bIsFiringBeam = true;
    SetActorTickEnabled(true);

    // 빔 나이아가라 스폰 및 총구 소켓 부착 (기존 이펙트가 있다면 정리)
    if (ActiveBeamComp)
    {
        ActiveBeamComp->Deactivate();
        ActiveBeamComp->DestroyComponent();
        ActiveBeamComp = nullptr;
    }

    // 빔 나이아가라 스폰 및 총구 소켓 부착
    if (WeaponData->BeamVFX && MeshComp && MeshComp->GetSkeletalMeshAsset())
    {
        ActiveBeamComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
            WeaponData->BeamVFX,
            MeshComp,
            WeaponData->MuzzleSocketName,
            FVector::ZeroVector,
            FRotator::ZeroRotator,
            EAttachLocation::SnapToTarget,
            false // 수동으로 끊을 때까지 유지
        );

        if (ActiveBeamComp)
        {
            ActiveBeamComp->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            ActiveBeamComp->SetOnlyOwnerSee(true);
        }
    }

    // 기존 루프 사운드가 살아있다면 먼저 강제 정지 (중복 재생 원천 차단)
    if (ActiveBeamAudioComp)
    {
        ActiveBeamAudioComp->Stop();
        ActiveBeamAudioComp->DestroyComponent();
        ActiveBeamAudioComp = nullptr;
    }

    // BeamLoopSound 우선 사용, 비어있으면 FireSound를 루프 사운드 컴포넌트로 부착 재생
    USoundBase* SoundToLoop = WeaponData->BeamLoopSound ? WeaponData->BeamLoopSound : WeaponData->FireSound;
    if (SoundToLoop)
    {
        USceneComponent* AttachTarget = (MeshComp && MeshComp->DoesSocketExist(WeaponData->MuzzleSocketName)) ? MeshComp.Get() : RootComponent.Get();
        const FName SocketToUse = (AttachTarget == MeshComp) ? WeaponData->MuzzleSocketName : NAME_None;

        ActiveBeamAudioComp = UGameplayStatics::SpawnSoundAttached(
            SoundToLoop,
            AttachTarget,
            SocketToUse,
            FVector::ZeroVector,
            EAttachLocation::KeepRelativeOffset,
            true // 부모 액터/컴포넌트 소멸 시 자동 정리
        );
    }

    // 누른 첫 프레임에 즉시 1틱 판정 및 탄약 소모 실행
    LastFireTime = GetWorld()->GetTimeSeconds();
    ProcessBeamTick(true);
}

void AWeaponBase::ProcessBeamTick(bool bConsumeAmmoAndDealDamage)
{
    AController* OwnerController = OwnerPawn ? OwnerPawn->GetController() : nullptr;
    if (!OwnerController)
    {
        StopBeam();
        return;
    }

    // 1. 데미지 주기(FireRate)가 돌아왔을 때 탄약 차감
    if (bConsumeAmmoAndDealDamage && WeaponData->bUsesAmmo)
    {
        if (WeaponData->bConsumeDirectlyFromReserve)
        {
            AFPSCharacter* Character = Cast<AFPSCharacter>(OwnerPawn);
            if (!Character || Character->ConsumeAmmo(WeaponData->AmmoType, 1) <= 0)
            {
                bPlayedEmptySoundThisPress = true;  // 홀드 중 연속 빈 총 소리 방지
                StopBeam();
                return;
            }
            BroadcastAmmoUpdate();
        }
        else
        {
            if (CurrentMagAmmo <= 0)
            {
                bPlayedEmptySoundThisPress = true;
                StopBeam();
                return;
            }
            CurrentMagAmmo--;
            BroadcastAmmoUpdate();
        }
    }

    // 2. 카메라 정중앙 기준 라인 트레이스
    FVector EyeLocation;
    FRotator EyeRotation;
    OwnerController->GetPlayerViewPoint(EyeLocation, EyeRotation);

    const FVector ShootDir = EyeRotation.Vector();
    const FVector TraceEnd = EyeLocation + (ShootDir * WeaponData->Range);

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);
    QueryParams.AddIgnoredActor(OwnerPawn);

    FHitResult HitResult;
    const bool bHit = GetWorld()->LineTraceSingleByChannel(
        HitResult,
        EyeLocation,
        TraceEnd,
        ECC_Visibility,
        QueryParams
    );

    const FVector BeamTargetPoint = (bHit && HitResult.bBlockingHit) ? HitResult.ImpactPoint : TraceEnd;

    // 3. 매 프레임 빔 나이아가라 끝점 갱신
    if (ActiveBeamComp)
    {
        ActiveBeamComp->SetVariableVec3(FName(TEXT("User.BeamEnd")), BeamTargetPoint);
    }

    // 4. 데미지 주기에만 판정, 반동 모션, 소음, 피격 이펙트 적용
    if (bConsumeAmmoAndDealDamage)
    {
        PlayFireAnimation();

        UAISense_Hearing::ReportNoiseEvent(GetWorld(), OwnerPawn->GetActorLocation(), 1.0f, OwnerPawn, 2500.f);

        if (bHit && HitResult.bBlockingHit)
        {
            SpawnImpactEffects(HitResult);

            if (AActor* HitActor = HitResult.GetActor())
            {
                if (HitActor->IsA(AEnemyBase::StaticClass()))
                {
                    const float Now = GetWorld()->GetTimeSeconds();
                    if (Now - LastBeamHitmarkerTime >= 0.1f)
                    {
                        LastBeamHitmarkerTime = Now;
                        OnEnemyHit.Broadcast();
                    }
                }

                UGameplayStatics::ApplyPointDamage(
                    HitActor,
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
}

void AWeaponBase::StopBeam()
{
    if (!bIsFiringBeam) return;

    bIsFiringBeam = false;
    SetActorTickEnabled(false);

    if (ActiveBeamComp)
    {
        ActiveBeamComp->Deactivate();
        ActiveBeamComp->DestroyComponent();
        ActiveBeamComp = nullptr;
    }

    // 발사 버튼을 떼는 즉시 루프 사운드 정지 및 제거
    if (ActiveBeamAudioComp)
    {
        ActiveBeamAudioComp->Stop();
        ActiveBeamAudioComp->DestroyComponent();
        ActiveBeamAudioComp = nullptr;
    }

    if (WeaponData && WeaponData->BeamStopSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, WeaponData->BeamStopSound, GetActorLocation());
    }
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
        UNiagaraComponent* MuzzleComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
            WeaponData->MuzzleFlashVFX,
            MeshComp,
            WeaponData->MuzzleSocketName,
            FVector::ZeroVector,
            FRotator::ZeroRotator,
            EAttachLocation::SnapToTarget,
            true // 파티클 재생 종료 시 자동 소멸
        );

        // [추가] 이펙트 역시 벽 뚫림(클리핑) 방지 적용
        if (MuzzleComp)
        {
            MuzzleComp->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            MuzzleComp->SetOnlyOwnerSee(true);
        }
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

        const FVector SpawnLocation = HitResult.ImpactPoint + (HitResult.ImpactNormal * 1.5f);

        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(),
            SelectedVFX,
            HitResult.ImpactPoint,
            ImpactRotation
        );
    }
}

bool AWeaponBase::StartShellReload()
{
    UAnimMontage* Montage = WeaponData->ArmReloadMontage;
    const int32 LoopIndex = Montage ? Montage->GetSectionIndex(ReloadLoopSection) : INDEX_NONE;
    if (LoopIndex == INDEX_NONE)
    {
        UE_LOG(LogTemp, Warning, TEXT("%s: 재장전 몽타주에 Loop 섹션이 없어 일반 재장전을 사용합니다."), *GetName());
        return false;
    }

    bIsReloading = true;
    bIsShellReloading = true;
    bFireBuffered = false;
    ReloadStartFrame = GFrameCounter;

    PlayReloadAnimation();

    // Loop 섹션은 스스로 반복 (팔, 총기 둘 다)
    auto SetupLoop = [](USkeletalMeshComponent* Mesh, UAnimMontage* InMontage)
        {
            UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
            if (!Anim || !InMontage || InMontage->GetSectionIndex(ReloadLoopSection) == INDEX_NONE) return;

            if (InMontage->GetSectionIndex(ReloadStartSection) != INDEX_NONE)
            {
                Anim->Montage_SetNextSection(ReloadStartSection, ReloadLoopSection, InMontage);
            }
            Anim->Montage_SetNextSection(ReloadLoopSection, ReloadLoopSection, InMontage);
        };
    SetupLoop(OwnerArmMesh, WeaponData->ArmReloadMontage);
    SetupLoop(MeshComp, WeaponData->WeaponReloadMontage);

    // 타이머 간격은 몽타주 섹션 길이에서 계산
    const float RateScale = Montage->RateScale > 0.f ? Montage->RateScale : 1.f;
    const int32 StartIndex = Montage->GetSectionIndex(ReloadStartSection);
    const float StartTime = StartIndex != INDEX_NONE ? Montage->GetSectionLength(StartIndex) / RateScale : 0.f;
    const float LoopTime = Montage->GetSectionLength(LoopIndex) / RateScale;

    GetWorldTimerManager().SetTimer(
        ReloadTimerHandle,
        this,
        &AWeaponBase::InsertShell,
        LoopTime,
        true, // 반복
        StartTime + LoopTime * WeaponData->ShellInsertRatio
    );
    return true;
}

void AWeaponBase::InsertShell()
{
    if (!WeaponData) return;

    AFPSCharacter* Character = Cast<AFPSCharacter>(OwnerPawn);
    if (!Character) return;

    if (CurrentMagAmmo < WeaponData->MagazineCapacity && Character->ConsumeAmmo(WeaponData->AmmoType, 1) > 0)
    {
        CurrentMagAmmo++;
        BroadcastAmmoUpdate();

        if (WeaponData->ReloadSound)
        {
            UGameplayStatics::PlaySoundAtLocation(this, WeaponData->ReloadSound, GetActorLocation());
        }
    }

    // 장전 중에 발사 입력이 예약되어 있으면 방금 넣은 탄을 바로 발사
    if (bFireBuffered && GetWorld()->GetTimeSeconds() - LastFireTime >= WeaponData->FireRate)
    {
        StopShellReload();
        Fire();
        return;
    }

    // 가득 찼거나 예비탄 소진 -> 남은 Loop 동작을 마친 뒤 End로
    if (Character->GetReserveAmmo(WeaponData->AmmoType) <= 0 || CurrentMagAmmo >= WeaponData->MagazineCapacity)
    {
        const float LoopTime = GetWorldTimerManager().GetTimerRate(ReloadTimerHandle);
        GetWorldTimerManager().SetTimer(
            ReloadTimerHandle,
            this,
            &AWeaponBase::FinishShellReload,
            LoopTime * (1.f - WeaponData->ShellInsertRatio),
            false
        );
    }
}

void AWeaponBase::FinishShellReload()
{
    const bool bShouldFire = bFireBuffered;

    GetWorldTimerManager().ClearTimer(ReloadTimerHandle);
    bIsReloading = false;
    bIsShellReloading = false;
    bFireBuffered = false;

    auto PlayEnd = [](USkeletalMeshComponent* Mesh, UAnimMontage* InMontage)
        {
            UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
            if (!Anim || !InMontage || !Anim->Montage_IsPlaying(InMontage)) return;

            if (InMontage->GetSectionIndex(ReloadEndSection) != INDEX_NONE)
            {
                Anim->Montage_JumpToSection(ReloadEndSection, InMontage);
            }
            else
            {
                Anim->Montage_Stop(0.2f, InMontage);
            }
        };

    if (WeaponData)
    {
        PlayEnd(OwnerArmMesh, WeaponData->ArmReloadMontage);
        PlayEnd(MeshComp, WeaponData->WeaponReloadMontage);
    }

    if (bShouldFire)
    {
        Fire();
    }
}

void AWeaponBase::StopShellReload()
{
    GetWorldTimerManager().ClearTimer(ReloadTimerHandle);
    bIsReloading = false;
    bIsShellReloading = false;
    bFireBuffered = false;

    auto Stop = [](USkeletalMeshComponent* Mesh, UAnimMontage* InMontage)
        {
            UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
            if (Anim && InMontage)
            {
                Anim->Montage_Stop(0.05f, InMontage);
            }
        };

    if (WeaponData)
    {
        Stop(OwnerArmMesh, WeaponData->ArmReloadMontage);
        Stop(MeshComp, WeaponData->WeaponReloadMontage);
    }
}

void AWeaponBase::InterruptReloadByFire()
{
    // 일반 재장전(권총)은 끊지 않음
    if (!bIsShellReloading || !WeaponData) return;

    // 빈 총 클릭으로 방금(같은 프레임) 시작된 재장전은 그 클릭으로 끊지 않음
    if (ReloadStartFrame == GFrameCounter) return;

    const bool bCooldownReady = GetWorld()->GetTimeSeconds() - LastFireTime >= WeaponData->FireRate;
    if (CurrentMagAmmo > 0 && bCooldownReady)
    {
        StopShellReload();
        Fire();
    }
    else
    {
        bFireBuffered = true; // 아직 쏠 수 없으면 다음 탄 장전 직후 발사
    }
}

void AWeaponBase::CancelReload()
{
    if (bIsShellReloading)
    {
        StopShellReload(); // 이미 넣은 탄은 유지
        return;
    }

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

    if (AFPSCharacter* Character = Cast<AFPSCharacter>(OwnerPawn))
    {
        const int32 NeededAmmo = WeaponData->MagazineCapacity - CurrentMagAmmo;
        const int32 AmmoToReload = Character->ConsumeAmmo(WeaponData->AmmoType, NeededAmmo);
        CurrentMagAmmo += AmmoToReload;
        BroadcastAmmoUpdate();
    }
}

void AWeaponBase::PlayEquipAnimation()
{
    bIsEquipping = true;
    if (WeaponData && WeaponData->ArmEquipMontage && OwnerArmMesh)
    {
        if (UAnimInstance* ArmAnimInst = OwnerArmMesh->GetAnimInstance())
        {
            // Blend In 0: 첫 프레임부터 꺼내기 포즈 적용
            ArmAnimInst->Montage_PlayWithBlendIn(WeaponData->ArmEquipMontage, FAlphaBlendArgs(0.f));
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
    bPlayedEmptySoundThisPress = false;
    StopBeam(); // 무기 교체 시 빔 즉시 차단
    CancelReload();
    GetWorldTimerManager().ClearTimer(EquipTimerHandle);
    bIsEquipping = true;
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
    OnAmmoChanged.Broadcast(CurrentMagAmmo, GetReserveAmmo(), bUses);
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

        if (bHit && HitResult.bBlockingHit)
        {
            SpawnImpactEffects(HitResult);

            if (AActor* HitActor = HitResult.GetActor())
            {
                if (HitActor->IsA(AEnemyBase::StaticClass()))
                {
                    bHitAnyEnemy = true;
                }

                UGameplayStatics::ApplyPointDamage(
                    HitActor,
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

    // 한 번의 사격에서 적을 한 명이라도 맞췄다면 히트마커 이벤트 발송
    if (bHitAnyEnemy)
    {
        OnEnemyHit.Broadcast();
    }
}
// Projectile 발사 처리
void AWeaponBase::FireProjectile()
{
    if (!WeaponData || !WeaponData->ProjectileClass || !OwnerPawn) return;

    AController* OwnerController = OwnerPawn->GetController();
    if (!OwnerController) return;

    FVector EyeLocation;
    FRotator EyeRotation;
    OwnerController->GetPlayerViewPoint(EyeLocation, EyeRotation);

    const FVector TraceEnd = EyeLocation + (EyeRotation.Vector() * 10000.f);
    FHitResult HitResult;
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);
    QueryParams.AddIgnoredActor(OwnerPawn);
    
    const bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, EyeLocation, TraceEnd, ECC_Visibility, QueryParams);
    const FVector TargetPoint = bHit ? HitResult.ImpactPoint : TraceEnd;
     
    FVector MuzzleLocation = EyeLocation + (EyeRotation.Vector() * 50.f);
    if (MeshComp && MeshComp->DoesSocketExist(WeaponData->MuzzleSocketName))
    {
        MuzzleLocation = MeshComp->GetSocketLocation(WeaponData->MuzzleSocketName);
    }

    const FVector ForwardOffset = EyeRotation.Vector() * 40.f;
    const FVector RightOffset = FRotationMatrix(EyeRotation).GetUnitAxis(EAxis::Y) * 12.f; // 중앙 배치라면 0.f
    const FVector UpOffset = FRotationMatrix(EyeRotation).GetUnitAxis(EAxis::Z) * -10.f;

/*    FVector MuzzleLocation = EyeLocation + ForwardOffset + RightOffset + UpOffset;

    // 만약 벽이 바로 코앞(40cm 이내)에 있다면 카메라 눈위치 바로 앞에서 스폰되도록 클램핑
    if (bHit && HitResult.Distance < 40.f)
    {
        MuzzleLocation = EyeLocation + (EyeRotation.Vector() * (HitResult.Distance * 0.5f));
    }*/

    // 화면에 보이는 총구 위치로 보정 (1인칭 FOV 반영, Scale은 무시)
    if (const AFPSCharacter* Character = Cast<AFPSCharacter>(OwnerPawn))
    {
        if (UCameraComponent* Camera = Character->GetFirstPersonCamera())
        {
            FMinimalViewInfo View;
            Camera->GetCameraView(0.f, View);
            MuzzleLocation = View.TransformWorldToFirstPerson(MuzzleLocation, true);
        }
    }

    // 총구가 벽 너머이거나 목표보다 앞서면 눈 위치에서 발사
    FHitResult BlockHit;
    const bool bBlocked = GetWorld()->SweepSingleByChannel(BlockHit, EyeLocation, MuzzleLocation, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(12.f), QueryParams);
    if (bBlocked || FVector::DotProduct(TargetPoint - MuzzleLocation, EyeRotation.Vector()) <= 0.f)
    {
        MuzzleLocation = EyeLocation;
    }

    const FRotator SpawnRotation = (TargetPoint - MuzzleLocation).Rotation();

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.Instigator = OwnerPawn;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AProjectileBase* Projectile = GetWorld()->SpawnActor<AProjectileBase>(
        WeaponData->ProjectileClass,
        MuzzleLocation,
        SpawnRotation,
        SpawnParams
    );

    if(Projectile)
    {
        Projectile->InitializeProjectile(
            WeaponData->Damage,
            WeaponData->ExplosionRadius,
            WeaponData->ProjectileSpeed,
            WeaponData->MaxBounceCount,
            WeaponData->FuseTime,
            OwnerController
        );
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

void AWeaponBase::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bIsFiringBeam)
    {
        SetActorTickEnabled(false);
        return;
    }

    if (!WeaponData || !OwnerPawn || bIsEquipping || bIsReloading)
    {
        StopBeam();
        return;
    }

    const float CurrentTime = GetWorld()->GetTimeSeconds();
    const bool bShouldDealTickDamage = (CurrentTime - LastFireTime >= WeaponData->FireRate);
    if (bShouldDealTickDamage)
    {
        LastFireTime = CurrentTime;
    }

    ProcessBeamTick(bShouldDealTickDamage);
}

