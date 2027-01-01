// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/FPSCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/DataTable.h"
#include "Weapon/WeaponBase.h"
#include "Weapon/AmmoDataTable.h"
#include "Interaction/InteractableInterface.h"
#include "HUD/PlayerHUDWidget.h"
#include "TimerManager.h"

// Sets default values
AFPSCharacter::AFPSCharacter()
{
    // Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false; // 앉기 카메라 보간 중에만 Tick

    // 1. 1인칭 카메라 생성 및 캡슐에 부착
    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
    FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f)); // 눈높이 설정
    FirstPersonCamera->bUsePawnControlRotation = true; // 마우스 상하 회전에 따라 카메라 회전

    // FirstPerson Rendering(FP FOV/Scale)은 사용하지 않음.
    // 클리핑은 팔 메시 스케일 축소(FirstPersonArmScale)로 완화한다.
    FirstPersonCamera->bEnableFirstPersonFieldOfView = false;
    FirstPersonCamera->bEnableFirstPersonScale = false;

    // 2. 1인칭 팔 메시 생성 및 카메라에 부착
    FirstPersonArm = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FirstPersonArm"));
    FirstPersonArm->SetupAttachment(FirstPersonCamera);
    FirstPersonArm->SetCastShadow(false); // 1인칭 팔 그림자 비활성화
    FirstPersonArm->bOnlyOwnerSee = true; // 멀티플레이 확장 시 본인에게만 보이도록 설정
    FirstPersonArm->SetRelativeLocation(FVector::ZeroVector);// 에디터 뷰포트에서 세부 위치 조정

    FirstPersonArm->SetRelativeScale3D(FVector(FirstPersonArmScale));
    FirstPersonArm->SetBoundsScale(FirstPersonArmBoundsScale);
    FirstPersonArm->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::None);
    FirstPersonArm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FirstPersonArm->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
    FirstPersonArm->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

    // 기본 3인칭 Mesh는 1인칭 시야 방해 방지를 위해 숨김 처리
    GetMesh()->SetOwnerNoSee(true);

    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
    GetCharacterMovement()->SetCrouchedHalfHeight(40.0f);
    CrouchedEyeHeight = 24.0f;

    // 기본 이동 속도 및 앉았을 때의 이동 속도 초기화
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
    GetCharacterMovement()->AirControl = 0.8f; // 부머 슈터 스타일 공중 제어력

    // 적의 Raycast(ECC_Visibility) 사격 판정을 받을 수 있도록 캡슐 응답 활성화
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

// Called when the game starts or when spawned
void AFPSCharacter::BeginPlay()
{
    Super::BeginPlay();
    CurrentHealth = MaxHealth;
    CurrentArmor = 0.f; // 시작 시 아머 0 (필요 시 조정)

    // 블루프린트에서 바꾼 속도 값을 반영
    if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
    {
        MoveComp->MaxWalkSpeed = WalkSpeed;
        MoveComp->MaxWalkSpeedCrouched = CrouchSpeed;
    }

    // 1. 데이터 테이블에서 탄종별 최대 한도 및 초기 탄약 로드
    InitializeAmmoFromDataTable();

    // 2. Enhanced Input 등록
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

    if (FirstPersonCamera)
    {
        DefaultCameraZ = FirstPersonCamera->GetRelativeLocation().Z;
        TargetCameraZ = DefaultCameraZ;
    }

    // 3. HUD를 먼저 생성해야 초기 무기 장착 이벤트(OnWeaponEquipped)를 놓치지 않음
    if (PlayerHUDWidgetClass)
    {
        if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
        {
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

    // 4. 무기 액터 미리 스폰 및 소켓 부착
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
                FAttachmentTransformRules::SnapToTargetIncludingScale,
                WeaponData->AttachSocketName
            );
            NewWeapon->SetActorHiddenInGame(true);

            SpawnedWeapons.Add(NewWeapon);
        }
    }

    // 5. 시작 시 1번 슬롯(인덱스 0) 기본 장착
    if (SpawnedWeapons.Num() > 0)
    {
        EquipWeapon(0);
    }

    // 6. 상호작용 대상 감지 타이머 시작 (Tick 대신 0.1초 주기 타이머로 성능 최적화)
    GetWorldTimerManager().SetTimer(
        InteractFocusTimerHandle,
        this,
        &AFPSCharacter::CheckInteractableFocus,
        InteractCheckInterval,
        true
    );
}

void AFPSCharacter::InitializeAmmoFromDataTable()
{
    CachedMaxAmmoLimits.Empty();

    if (!AmmoConfigDataTable)
    {
        UE_LOG(LogTemp, Warning, TEXT("AFPSCharacter: AmmoConfigDataTable이 할당되지 않았습니다."));
        return;
    }

    TArray<FAmmoConfigRow*> AllRows;
    AmmoConfigDataTable->GetAllRows<FAmmoConfigRow>(TEXT("InitializeAmmoFromDataTable"), AllRows);

    for (const FAmmoConfigRow* Row : AllRows)
    {
        if (!Row || Row->AmmoType == EAmmoType::None) continue;

        CachedMaxAmmoLimits.Add(Row->AmmoType, Row->MaxAmmoLimit);

        if (Row->StartingAmmo > 0)
        {
            const int32 ClampedStart = FMath::Clamp(Row->StartingAmmo, 0, Row->MaxAmmoLimit);
            AmmoPool.Add(Row->AmmoType, ClampedStart);
        }
    }
}

// Called every frame
void AFPSCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UpdateCrouchCamera(DeltaTime);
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
            EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AFPSCharacter::Jump);
            EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AFPSCharacter::StopJumping);
        }
        // 앉기
        if (CrouchAction)
            EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &AFPSCharacter::ToggleCrouch);

        // 달리기
        if (SprintAction)
        {
            EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &AFPSCharacter::StartSprint);
            EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &AFPSCharacter::StopSprint);
        }

        // 공격 (연사 무기를 위해 Triggered 사용, WeaponBase 내부에서 FireRate로 제어)
        if (FireAction)
        {
            // Started: 새로 누른 순간에만 샷건 재장전을 끊고 발사
            EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AFPSCharacter::FireWeaponPressed);
            EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Triggered, this, &AFPSCharacter::FireWeapon);
            EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &AFPSCharacter::FireWeaponReleased);
            EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Canceled, this, &AFPSCharacter::FireWeaponReleased);
        }

        if (ReloadAction)
            EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &AFPSCharacter::ReloadWeapon);

        if (InteractAction)
        {
            EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &AFPSCharacter::TryInteract);
        }

        // 1~7번 무기 교체
        if (Slot1Action)
            EnhancedInputComponent->BindAction(Slot1Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot1);

        if (Slot2Action)
            EnhancedInputComponent->BindAction(Slot2Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot2);

        if (Slot3Action)
            EnhancedInputComponent->BindAction(Slot3Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot3);

        if (Slot4Action)
            EnhancedInputComponent->BindAction(Slot4Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot4);
        if (Slot5Action)
            EnhancedInputComponent->BindAction(Slot5Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot5);
        if (Slot6Action)
            EnhancedInputComponent->BindAction(Slot6Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot6);
        if (Slot7Action)
            EnhancedInputComponent->BindAction(Slot7Action, ETriggerEvent::Started, this, &AFPSCharacter::EquipSlot7);

        if (NextWeaponAction)
            EnhancedInputComponent->BindAction(NextWeaponAction, ETriggerEvent::Started, this, &AFPSCharacter::EquipNextWeapon);

        if (PrevWeaponAction)
            EnhancedInputComponent->BindAction(PrevWeaponAction, ETriggerEvent::Started, this, &AFPSCharacter::EquipPrevWeapon);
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

void AFPSCharacter::Jump()
{
    if (bIsCrouched)
    {
        UnCrouch();
        return;
    }

    Super::Jump();
}

void AFPSCharacter::StopJumping()
{
    Super::StopJumping();
}

void AFPSCharacter::StartSprint()
{
    // 앉아있는 상태일시 달리기 불가
    if (bIsCrouched) return;

    if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
    {
        bIsSprinting = true;
        MoveComp->MaxWalkSpeed = SprintSpeed;
    }
}

void AFPSCharacter::StopSprint()
{
    if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
    {
        bIsSprinting = false;
        MoveComp->MaxWalkSpeed = WalkSpeed;
    }
}

void AFPSCharacter::ToggleCrouch()
{
    if (bIsCrouched)
    {
        UnCrouch();
    }
    else
    {
        if (GetCharacterMovement() && !GetCharacterMovement()->IsFalling())
        {
            // 달리는 도중에 앉기를 누르면 달리기 상태를 먼저 해제
            if (bIsSprinting)
            {
                StopSprint();
            }
            Crouch();
        }
    }
}

void AFPSCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
    Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

    if (FirstPersonCamera)
    {
        FVector CurrentLocation = FirstPersonCamera->GetRelativeLocation();
        CurrentLocation.Z += ScaledHalfHeightAdjust;
        FirstPersonCamera->SetRelativeLocation(CurrentLocation);

        TargetCameraZ = CrouchedEyeHeight;

        SetActorTickEnabled(true); // 프레임마다 부드럽게 보간
    }
}
void AFPSCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
    Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

    if (FirstPersonCamera)
    {
        FVector CurrentLocation = FirstPersonCamera->GetRelativeLocation();
        CurrentLocation.Z -= ScaledHalfHeightAdjust;
        FirstPersonCamera->SetRelativeLocation(CurrentLocation);

        TargetCameraZ = DefaultCameraZ;

        SetActorTickEnabled(true); // 프레임마다 부드럽게 보간
    }
}

void AFPSCharacter::UpdateCrouchCamera(float DeltaTime)
{
    if (!FirstPersonCamera)
    {
        SetActorTickEnabled(false);
        return;
    }

    FVector CurrentLocation = FirstPersonCamera->GetRelativeLocation();
    CurrentLocation.Z = FMath::FInterpTo(CurrentLocation.Z, TargetCameraZ, DeltaTime, CrouchInterpSpeed);

    // 목표 높이에 거의 도달했는지 확인
    if (FMath::IsNearlyEqual(CurrentLocation.Z, TargetCameraZ, 0.1f))
    {
        CurrentLocation.Z = TargetCameraZ;
        SetActorTickEnabled(false);
    }
    FirstPersonCamera->SetRelativeLocation(CurrentLocation);
}

// --- 상호작용(Interact) 구현 ---
AActor* AFPSCharacter::TraceInteractableActor(FHitResult& OutHit) const
{
    if (!Controller) return nullptr;

    FVector EyeLocation;
    FRotator EyeRotation;
    Controller->GetPlayerViewPoint(EyeLocation, EyeRotation);

    const FVector TraceEnd = EyeLocation + (EyeRotation.Vector() * InteractDistance);

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);
    if (CurrentWeapon)
    {
        QueryParams.AddIgnoredActor(CurrentWeapon);
    }

    if (GetWorld()->LineTraceSingleByChannel(OutHit, EyeLocation, TraceEnd, ECC_Visibility, QueryParams))
    {
        AActor* HitActor = OutHit.GetActor();
        if (HitActor && HitActor->GetClass()->ImplementsInterface(UInteractableInterface::StaticClass()))
        {
            return HitActor;
        }
    }
    return nullptr;
}

void AFPSCharacter::CheckInteractableFocus()
{
    FHitResult HitResult;
    AActor* HitInteractable = TraceInteractableActor(HitResult);

    bool bCanInteractNow = false;
    FText PromptText = FText::GetEmpty();

    if (HitInteractable && IInteractableInterface::Execute_CanInteract(HitInteractable, this))
    {
        bCanInteractNow = true;
        PromptText = IInteractableInterface::Execute_GetInteractPrompt(HitInteractable);
    }

    // 대상, 상호작용 가능 여부, 안내 문구 중 하나라도 바뀌었을 때만 UI 이벤트 발송
    AActor* NewFocus = bCanInteractNow ? HitInteractable : nullptr;
    const bool bChanged = FocusedInteractActor.Get() != NewFocus
        || bLastCanInteract != bCanInteractNow
        || !LastPromptText.EqualTo(PromptText);

    if (bChanged)
    {
        FocusedInteractActor = NewFocus;
        bLastCanInteract = bCanInteractNow;
        LastPromptText = PromptText;
        OnInteractTargetChanged.Broadcast(bCanInteractNow, PromptText);
    }
}

void AFPSCharacter::TryInteract()
{
    FHitResult HitResult;
    AActor* TargetActor = TraceInteractableActor(HitResult);

    if (TargetActor && IInteractableInterface::Execute_CanInteract(TargetActor, this))
    {
        IInteractableInterface::Execute_Interact(TargetActor, this);
        CheckInteractableFocus(); // 상호작용 직후 문/스위치 상태 변화 즉시 UI 반영
    }
}

bool AFPSCharacter::HasKey_Implementation(EKeyType RequiredKey) const
{
    if (RequiredKey == EKeyType::None) return true;
    // 정확히 해당 열쇠만 확인 (마스터 키로 문 여는 판정은 DoorBase에서 처리)
    return OwnedKeys.Contains(RequiredKey);
}

void AFPSCharacter::AddKey_Implementation(EKeyType KeyToAdd)
{
    if (KeyToAdd == EKeyType::None) return;

    OwnedKeys.Add(KeyToAdd);
    OnKeyInventoryChanged.Broadcast(KeyToAdd, true);
}

void AFPSCharacter::ConsumeKey_Implementation(EKeyType KeyToConsume)
{
    if (OwnedKeys.Remove(KeyToConsume) > 0)
    {
        OnKeyInventoryChanged.Broadcast(KeyToConsume, false);
    }
}

// --- 무기 조작 및 교체 ---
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

void AFPSCharacter::FireWeaponReleased()
{
    if (CurrentWeapon)
    {
        CurrentWeapon->StopFire();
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
void AFPSCharacter::EquipSlot5() { EquipWeapon(4); }
void AFPSCharacter::EquipSlot6() { EquipWeapon(5); }
void AFPSCharacter::EquipSlot7() { EquipWeapon(6); }

void AFPSCharacter::EquipNextWeapon() { CycleWeapon(1); }
void AFPSCharacter::EquipPrevWeapon() { CycleWeapon(-1); }

void AFPSCharacter::CycleWeapon(int32 Direction)
{
    const int32 NumWeapons = SpawnedWeapons.Num();
    if (NumWeapons <= 1) return;

    int32 StartIndex = 0;
    if (bIsSwappingWeapon && SpawnedWeapons.IsValidIndex(PendingWeaponSlotIndex))
    {
        StartIndex = PendingWeaponSlotIndex;
    }
    else if (CurrentWeapon)
    {
        StartIndex = SpawnedWeapons.Find(CurrentWeapon);
        if (StartIndex == INDEX_NONE) StartIndex = 0;
    }
    for (int32 Step = 1; Step < NumWeapons; ++Step)
    {
        const int32 CandidateIndex = (StartIndex + (Direction * Step) + NumWeapons) % NumWeapons;
        if (SpawnedWeapons[CandidateIndex] && SpawnedWeapons[CandidateIndex]->IsUnlocked())
        {
            EquipWeapon(CandidateIndex);
            return;
        }
    }
}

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
        // 이미 무기를 집어넣는 중이라면 목적지 슬롯만 바꾸고 타이머/애니메이션은 유지
        if (!bIsSwappingWeapon)
        {
            bIsSwappingWeapon = true;
            CurrentWeapon->PlayUnequipAnimation();
            const float UnequipTime = CurrentWeapon->GetWeaponData() ? CurrentWeapon->GetWeaponData()->UnequipDuration : 0.25f;
            GetWorldTimerManager().ClearTimer(WeaponSwapTimerHandle);
            GetWorldTimerManager().SetTimer(WeaponSwapTimerHandle, this, &AFPSCharacter::FinishWeaponSwap, UnequipTime, false);
        }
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

// --- 공용 탄약 풀 관리 ---
int32 AFPSCharacter::GetReserveAmmo(EAmmoType AmmoType) const
{
    if (const int32* Found = AmmoPool.Find(AmmoType))
    {
        return *Found;
    }
    return 0;
}

int32 AFPSCharacter::GetMaxAmmo(EAmmoType AmmoType) const
{
    if (const int32* Found = CachedMaxAmmoLimits.Find(AmmoType))
    {
        return *Found;
    }
    return 100;
}

bool AFPSCharacter::AddAmmo(EAmmoType AmmoType, int32 Amount)
{
    if (AmmoType == EAmmoType::None || Amount <= 0) return false;

    const int32 Current = GetReserveAmmo(AmmoType);
    const int32 Max = GetMaxAmmo(AmmoType);

    if (Current >= Max) return false;

    const int32 NewAmount = FMath::Clamp(Current + Amount, 0, Max);
    AmmoPool.Add(AmmoType, NewAmount);

    if (CurrentWeapon && CurrentWeapon->GetWeaponData() && CurrentWeapon->GetWeaponData()->AmmoType == AmmoType)
    {
        CurrentWeapon->BroadcastAmmoUpdate();
    }
    return true;
}

int32 AFPSCharacter::ConsumeAmmo(EAmmoType AmmoType, int32 RequestedAmount)
{
    if (AmmoType == EAmmoType::None || RequestedAmount <= 0) return 0;

    const int32 Current = GetReserveAmmo(AmmoType);
    const int32 ActualConsumed = FMath::Min(Current, RequestedAmount);

    if (ActualConsumed > 0)
    {
        AmmoPool.Add(AmmoType, Current - ActualConsumed);
    }

    return ActualConsumed;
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
                if (WeaponToUnlock->bUsesAmmo)
                {
                    const int32 InitialAmmo = BonusAmmo > 0 ? BonusAmmo : WeaponToUnlock->InitialBonusReserveAmmo;
                    AddAmmo(WeaponToUnlock->AmmoType, InitialAmmo);
                }
                EquipWeapon(i);
                return true;
            }

            // 2. 이미 보유한 무기라면 -> 탄약 픽업처럼 예비 탄약만 보충
            if (WeaponToUnlock->bUsesAmmo)
            {
                const int32 AmountToAdd = BonusAmmo > 0 ? BonusAmmo : WeaponToUnlock->MagazineCapacity;
                return AddAmmo(WeaponToUnlock->AmmoType, AmountToAdd);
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

    // 1. 아머 피해 분산 계산
    float HealthDamage = ActualDamage;
    if (CurrentArmor > 0.f && ArmorAbsorptionRatio > 0.f)
    {
        const float DesiredAbsorb = ActualDamage * ArmorAbsorptionRatio;
        const float ActualAbsorb = FMath::Min(CurrentArmor, DesiredAbsorb);

        CurrentArmor = FMath::Clamp(CurrentArmor - ActualAbsorb, 0.f, OverchargeMaxArmor);
        HealthDamage = ActualDamage - ActualAbsorb;

        OnArmorChanged.Broadcast(CurrentArmor, MaxArmor);
    }

    // 아머 흡수분을 뺀 피해를 적용하고, 오버힐 상태는 유지
    CurrentHealth = FMath::Clamp(CurrentHealth - HealthDamage, 0.f, OverhealMaxHealth);

    // 2. 체력 UI 갱신 알림
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

    // 3. 자폭(Attacker == this)을 제외한 외부 공격일 때만 피격 방향 각도 계산
    AActor* Attacker = EventInstigator ? EventInstigator->GetPawn() : DamageCauser;
    if (Attacker && Attacker != this)
    {
        FVector ToAttacker = (Attacker->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
        FVector Forward = GetActorForwardVector().GetSafeNormal2D();
        FVector Right = GetActorRightVector().GetSafeNormal2D();

        const float AngleRad = FMath::Atan2(FVector::DotProduct(Right, ToAttacker), FVector::DotProduct(Forward, ToAttacker));
        OnDamageTakenDirection.Broadcast(FMath::RadiansToDegrees(AngleRad));
    }

    if (CurrentHealth <= 0.f)
    {
        Die();
    }
    return ActualDamage;
}


void AFPSCharacter::Die()
{
    if (bIsDead) return;
    bIsDead = true;

    if (APlayerController* PC = Cast<APlayerController>(Controller))
    {
        DisableInput(PC);
    }

    // 사망 후에도 돌아가던 타이머 정리
    GetWorldTimerManager().ClearTimer(InteractFocusTimerHandle);
    GetWorldTimerManager().ClearTimer(WeaponSwapTimerHandle);
    bIsSwappingWeapon = false;
    if (CurrentWeapon)
    {
        CurrentWeapon->StopFire();
        CurrentWeapon->CancelReload();
    }
    OnInteractTargetChanged.Broadcast(false, FText::GetEmpty());
}

bool AFPSCharacter::Heal(float Amount, bool bCanOverheal)
{
    if (CurrentHealth <= 0.f || Amount <= 0.f) return false;

    const float Limit = bCanOverheal ? OverhealMaxHealth : MaxHealth;
    if (CurrentHealth >= Limit) return false; // 이미 상한선 이상이면 먹지 않음

    CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.f, Limit);
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
    return true;
}

bool AFPSCharacter::AddArmor(float Amount, bool bCanOvercharge)
{
    if (CurrentHealth <= 0.f || Amount <= 0.f) return false;

    const float Limit = bCanOvercharge ? OverchargeMaxArmor : MaxArmor;
    if (CurrentArmor >= Limit) return false; // 이미 상한선 이상이면 먹지 않음

    CurrentArmor = FMath::Clamp(CurrentArmor + Amount, 0.f, Limit);
    OnArmorChanged.Broadcast(CurrentArmor, MaxArmor);
    return true;
}