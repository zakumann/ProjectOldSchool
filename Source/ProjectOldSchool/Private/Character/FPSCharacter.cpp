// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/FPSCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Weapon/WeaponDataAsset.h"
#include "Weapon/WeaponBase.h"
#include "HUD/PlayerHUDWidget.h"

// Sets default values
AFPSCharacter::AFPSCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

    // 1. 1인칭 카메라 생성 및 캡슐에 부착
    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
    FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f)); // 눈높이 설정
    FirstPersonCamera->bUsePawnControlRotation = true; // 마우스 상하 회전에 따라 카메라 회전

    // 2. 1인칭 팔 메시 생성 및 카메라에 부착
    FirstPersonArm = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FirstPersonArm"));
    FirstPersonArm->SetupAttachment(FirstPersonCamera);
    FirstPersonArm->SetCastShadow(false); // 1인칭 팔 그림자 비활성화
    FirstPersonArm->bOnlyOwnerSee = true; // 멀티플레이 확장 시 본인에게만 보이도록 설정
    FirstPersonArm->SetRelativeLocation(FVector(0.f, 0.f, -150.f)); // 에디터 뷰포트에서 세부 위치 조정

    // 기본 3인칭 Mesh는 1인칭 시야 방해 방지를 위해 숨김 처리
    GetMesh()->SetOwnerNoSee(true);
}

// Called when the game starts or when spawned
void AFPSCharacter::BeginPlay()
{
	Super::BeginPlay();
    CurrentHealth = MaxHealth;

    // Enhanced Input Mapping Context 등록
    if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
        {
            if (DefaultMappingContext)
            {
                Subsystem->AddMappingContext(DefaultMappingContext, 0);
            }
        }
    }

    // DefaultWeapons 배열에 등록된 무기들을 미리 스폰해 소켓에 부착
    for (UWeaponDataAsset* WeaponData : DefaultWeapons)
    {
        if (!WeaponData) continue;

        FActorSpawnParameters SpawnParams;
        SpawnParams.Owner = this;
        SpawnParams.Instigator = this;

        AWeaponBase* NewWeapon = GetWorld()->SpawnActor<AWeaponBase>(AWeaponBase::StaticClass(), SpawnParams);
        if (NewWeapon)
        {
            NewWeapon->InitializeWeapon(WeaponData, this, FirstPersonArm);
            NewWeapon->AttachToComponent(
                FirstPersonArm,
                FAttachmentTransformRules::SnapToTargetNotIncludingScale,
                WeaponData->AttachSocketName
            );
            NewWeapon->SetActorHiddenInGame(true);

            SpawnedWeapons.Add(NewWeapon);
        }
    }

    // 시작 시 1번 슬롯(인덱스 0: 주먹) 기본 장착
    if (SpawnedWeapons.Num() > 0)
    {
        EquipWeapon(0);
    }

    // --- PlayerHUDWidget 생성 및 뷰포트 추가 ---
    if (PlayerHUDWidgetClass)
    {
        if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
        {
            // 로컬 플레이어 화면에만 UI 생성
            if (PlayerController->IsLocalController())
            {
                PlayerHUDWidget = CreateWidget<UPlayerHUDWidget>(PlayerController, PlayerHUDWidgetClass);
                if (PlayerHUDWidget)
                {
                    PlayerHUDWidget->AddToViewport();
                }
            }
        }
    }
}

// Called every frame
void AFPSCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AFPSCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        // 이동 및 시점
        if (MoveAction)
            EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AFPSCharacter::Move);

        if (LookAction)
            EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AFPSCharacter::Look);

        // 점프
        if (JumpAction)
        {
            EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
            EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
        }

        // 공격 (연사 무기를 위해 Triggered 사용, WeaponBase 내부에서 FireRate로 제어)
        if (FireAction)
            // Started: 새로 누른 순간에만 샷건 재장전을 끊고 발사
            EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AFPSCharacter::FireWeaponPressed);
            EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Triggered, this, &AFPSCharacter::FireWeapon);

        if (ReloadAction)
            EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &AFPSCharacter::ReloadWeapon);

        // 1~3번 무기 교체
        if (Slot1Action)
            EnhancedInputComponent->BindAction(Slot1Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot1);

        if (Slot2Action)
            EnhancedInputComponent->BindAction(Slot2Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot2);

        if (Slot3Action)
            EnhancedInputComponent->BindAction(Slot3Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot3);

        if (Slot4Action)
            EnhancedInputComponent->BindAction(Slot4Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot4);
    }
}

void AFPSCharacter::Move(const FInputActionValue& Value)
{
    const FVector2D MovementVector = Value.Get<FVector2D>();

    if (Controller != nullptr)
    {
        AddMovementInput(GetActorForwardVector(), MovementVector.Y);
        AddMovementInput(GetActorRightVector(), MovementVector.X);
    }
}

void AFPSCharacter::Look(const FInputActionValue& Value)
{
    const FVector2D LookAxisVector = Value.Get<FVector2D>();

    if (Controller != nullptr)
    {
        AddControllerYawInput(LookAxisVector.X);
        AddControllerPitchInput(LookAxisVector.Y);
    }
}

void AFPSCharacter::FireWeapon()
{
    if (CurrentWeapon)
    {
        CurrentWeapon->Fire();
    }
}

void AFPSCharacter::FireWeaponPressed()
{
    if (CurrentWeapon)
    {
        CurrentWeapon->InterruptReloadByFire();
    }
}

void AFPSCharacter::ReloadWeapon()
{
    if (CurrentWeapon)
    {
        CurrentWeapon->StartReload();
    }
}

void AFPSCharacter::EquipSlot1() { EquipWeapon(0); }
void AFPSCharacter::EquipSlot2() { EquipWeapon(1); }
void AFPSCharacter::EquipSlot3() { EquipWeapon(2); }
void AFPSCharacter::EquipSlot4() { EquipWeapon(3); }

void AFPSCharacter::EquipWeapon(int32 SlotIndex)
{
    if (!SpawnedWeapons.IsValidIndex(SlotIndex)) return;

    AWeaponBase* TargetWeapon = SpawnedWeapons[SlotIndex];
    if (!TargetWeapon || !TargetWeapon->IsUnlocked()) return;

    // 이미 장착 중인 무기거나, 방금 그 무기로 교체 중이면 무시
    if (CurrentWeapon == TargetWeapon && !bIsSwappingWeapon) return;
    if (bIsSwappingWeapon && PendingWeaponSlotIndex == SlotIndex) return;

    PendingWeaponSlotIndex = SlotIndex;

    // 1. 현재 들고 있는 무기가 있다면 즉시 바꾸지 않고 집어넣는 과정 먼저 실행
    if (CurrentWeapon)
    {
        bIsSwappingWeapon = true;
        CurrentWeapon->PlayUnequipAnimation();

        const float UnequipTime = CurrentWeapon->GetWeaponData() ? CurrentWeapon->GetWeaponData()->UnequipDuration : 0.25f;
		GetWorldTimerManager().ClearTimer(WeaponSwapTimerHandle);
        GetWorldTimerManager().SetTimer(WeaponSwapTimerHandle, this, &AFPSCharacter::FinishWeaponSwap, UnequipTime, false);
    }
    else
    {
		// 2. 현재 무기가 없으면 바로 장착
		FinishWeaponSwap();
    }
}

void AFPSCharacter::FinishWeaponSwap()
{
    bIsSwappingWeapon = false;

    if (!SpawnedWeapons.IsValidIndex(PendingWeaponSlotIndex)) return;
    AWeaponBase* TargetWeapon = SpawnedWeapons[PendingWeaponSlotIndex];
    if (!TargetWeapon) return;

    if (CurrentWeapon)
    {
        CurrentWeapon->SetActorHiddenInGame(true);
    }

    // 1) CurrentWeapon을 먼저 바꾼 뒤 몽타주를 재생하고
    CurrentWeapon = TargetWeapon;
    CurrentWeapon->PlayEquipAnimation();

    // 2) 애니메이션 포즈가 적용된 상태에서 메시를 화면에 표시 (Idle 깜빡임 방지)
    CurrentWeapon->SetActorHiddenInGame(false);

    // UI에 무기가 바뀌었음을 알림
    OnWeaponEquipped.Broadcast(CurrentWeapon);
}

bool AFPSCharacter::PickupWeapon(UWeaponDataAsset* WeaponToUnlock, int32 BonusAmmo)
{
    if (!WeaponToUnlock) return false;

    for (int32 i = 0; i < SpawnedWeapons.Num(); ++i)
    {
        AWeaponBase* Weapon = SpawnedWeapons[i];
        if (Weapon && Weapon->GetWeaponData() == WeaponToUnlock)
        {
            // 1. 아직 없는 무기라면 -> 해금 후 즉시 장착!
            if (!Weapon->IsUnlocked())
            {
                Weapon->UnlockWeapon();
                if (BonusAmmo > 0)
                {
                    Weapon->AddReserveAmmo(BonusAmmo);
                }
                EquipWeapon(i);
                return true;
            }

            // 2. 이미 보유한 무기라면 -> 탄약 픽업처럼 예비 탄약만 보충
            if (WeaponToUnlock->bUsesAmmo && Weapon->GetReserveAmmo() < WeaponToUnlock->MaxReserveAmmo)
            {
                Weapon->AddReserveAmmo(BonusAmmo > 0 ? BonusAmmo : WeaponToUnlock->MagazineCapacity);
                return true;
            }

            return false; // 이미 무기도 있고 탄약도 가득 찬 상태
        }
    }
    return false;
}


AWeaponBase* AFPSCharacter::FindWeaponByData(UWeaponDataAsset* TargetData) const
{
    if (!TargetData) return nullptr;

    for (AWeaponBase* Weapon : SpawnedWeapons)
    {
        if (Weapon && Weapon->GetWeaponData() == TargetData)
        {
            return Weapon;
        }
    }
    return nullptr;
}

float AFPSCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    if (CurrentHealth <= 0.f || DamageAmount <= 0.f) return 0.f;

    const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
    CurrentHealth = FMath::Clamp(CurrentHealth - ActualDamage, 0.f, MaxHealth);

    // 1. 체력 UI 갱신 알림
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

    // 2. 피격 방향 각도 계산 (공격자 액터가 있을 경우)
    AActor* Attacker = EventInstigator ? EventInstigator->GetPawn() : DamageCauser;
    if (Attacker)
    {
        FVector ToAttacker = (Attacker->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
        FVector Forward = GetActorForwardVector().GetSafeNormal2D();
        FVector Right = GetActorRightVector().GetSafeNormal2D();

        // 내적(앞/뒤)과 외적 부호(좌/우)를 이용해 -180 ~ +180도 각도 산출
        // 0도 = 정면, +90도 = 우측, -90도 = 좌측, ±180도 = 후면
        const float ForwardDot = FVector::DotProduct(Forward, ToAttacker);
        const float RightDot = FVector::DotProduct(Right, ToAttacker);
        const float AngleRad = FMath::Atan2(RightDot, ForwardDot);
        const float AngleDeg = FMath::RadiansToDegrees(AngleRad);

        OnDamageTakenDirection.Broadcast(AngleDeg);
    }

    if (CurrentHealth <= 0.f)
    {
        // 플레이어 사망 처리 (입력 비활성화 등)
        if (APlayerController* PC = Cast<APlayerController>(Controller))
        {
            DisableInput(PC);
        }
    }

    return ActualDamage;
}
