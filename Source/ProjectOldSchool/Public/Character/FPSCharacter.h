// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Weapon/WeaponDataAsset.h"
#include "Interaction/KeyHolderInterface.h"
#include "FPSCharacter.generated.h"

class UCameraComponent;
class USkeletalMeshComponent;
class UInputMappingContext;
class UInputAction;
class UDataTable;
class AWeaponBase;
class UPlayerHUDWidget;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChangedSignature, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnArmorChangedSignature, float, CurrentArmor, float, MaxArmor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDamageTakenDirectionSignature, float, DamageAngleDegrees);
// 무기 교체 시 UI가 새 무기의 델리게이트를 구독하도록 알리는 이벤트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeaponEquippedSignature, AWeaponBase*, NewWeapon);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInteractTargetChangedSignature, bool, bCanInteract, FText, PromptText);
// UI에 보유 열쇠 목록 갱신을 알리는 이벤트 (열쇠 아이콘 표시용)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKeyInventoryChangedSignature, EKeyType, KeyType, bool, bHasKey);

UCLASS()
class PROJECTOLDSCHOOL_API AFPSCharacter : public ACharacter, public IKeyHolderInterface
{
    GENERATED_BODY()

public:
    // Sets default values for this character's properties
    AFPSCharacter();

protected:
    // Called when the game starts or when spawned
    virtual void BeginPlay() override;

    // Called to bind functionality to input
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

    virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
    virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

    // ACharacter의 기본 점프 함수 오버라이드
    virtual void Jump() override;
    virtual void StopJumping() override;

    // --- 컴포넌트 ---
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<UCameraComponent> FirstPersonCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
    TObjectPtr<USkeletalMeshComponent> FirstPersonArm;

    // --- Enhanced Input 에셋 (에디터에서 할당) ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> DefaultMappingContext;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> LookAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> JumpAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> CrouchAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> SprintAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> FireAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> InteractAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> ReloadAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> Slot1Action;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> Slot2Action;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> Slot3Action;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> Slot4Action;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> Slot5Action;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> Slot6Action;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> Slot7Action;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> NextWeaponAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> PrevWeaponAction;


    // --- 이동 속도---
    // 이동 속도 설정값
    // CameraInterpolationSpeed
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Crouch")
    float CrouchInterpSpeed = 12.0f;

    // 1인칭 팔 축소 비율 (FirstPerson Rendering 대신 사용하는 클리핑 완화책)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|FirstPerson", meta = (ClampMin = "0.1", ClampMax = "1.0"))
    float FirstPersonArmScale = 0.35f;

    // 팔 메시 바운드 확장 (컬링 방지). 필요한 최소값으로 유지
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|FirstPerson", meta = (ClampMin = "1.0"))
    float FirstPersonArmBoundsScale = 3.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Speed")
    float WalkSpeed = 600.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Speed")
    float SprintSpeed = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Speed")
    float CrouchSpeed = 400.0f;

    // --- 상호작용(Interaction) 설정 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction")
    float InteractDistance = 250.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction")
    float InteractCheckInterval = 0.1f;

    // --- 무기 시스템 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapons")
    TArray<TObjectPtr<UWeaponDataAsset>> DefaultWeapons;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapons")
    TArray<TObjectPtr<AWeaponBase>> SpawnedWeapons;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapons")
    TObjectPtr<AWeaponBase> CurrentWeapon;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo")
    TObjectPtr<UDataTable> AmmoConfigDataTable;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Ammo")
    TMap<EAmmoType, int32> AmmoPool;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Ammo")
    TMap<EAmmoType, int32> CachedMaxAmmoLimits;

    // --- Stats ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
    float MaxHealth = 100.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
    float OverhealMaxHealth = 200.f; // 메가헬스 등 초과 회복 상한선

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stats")
    float CurrentHealth;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
    float MaxArmor = 100.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
    float OverchargeMaxArmor = 200.f; // 메가아머 등 초과 충전 상한선

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stats")
    float CurrentArmor = 0.f;

    // 아머가 흡수할 데미지 비율 (0.5 = 50%는 아머가 흡수, 50%는 체력 차감)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float ArmorAbsorptionRatio = 0.5f;

    FTimerHandle WeaponSwapTimerHandle;
    int32 PendingWeaponSlotIndex = INDEX_NONE;
    bool bIsSwappingWeapon = false;

    // --- 열쇠 저장용 ---
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Keys")
    TSet<EKeyType> OwnedKeys;

    // --- UI ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
    TSubclassOf<UPlayerHUDWidget> PlayerHUDWidgetClass;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "UI")
    TObjectPtr<UPlayerHUDWidget> PlayerHUDWidget;


    // --- 입력 콜백 함수 ---
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void ToggleCrouch();
    void StartSprint();
    void StopSprint();
    void FireWeapon();
    void FireWeaponPressed();
    void FireWeaponReleased();
    void ReloadWeapon();
    void TryInteract();

    void EquipSlot1();
    void EquipSlot2();
    void EquipSlot3();
    void EquipSlot4();
    void EquipSlot5();
    void EquipSlot6();
    void EquipSlot7();
    void EquipNextWeapon();
    void EquipPrevWeapon();

    void FinishWeaponSwap();
    void Die();

    bool bIsDead = false;
public:
    // Called every frame
    virtual void Tick(float DeltaTime) override;

    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

    void EquipWeapon(int32 SlotIndex);
    USkeletalMeshComponent* GetFirstPersonArm() const { return FirstPersonArm; }
    UCameraComponent* GetFirstPersonCamera() const { return FirstPersonCamera; }
    bool IsDead() const { return bIsDead; }

    // UI에서 현재 장착된 무기를 참조할 수 있도록 Getter 추가
    UFUNCTION(BlueprintPure, Category = "Weapons")
    AWeaponBase* GetCurrentWeapon() const { return CurrentWeapon; }

    UFUNCTION(BlueprintPure, Category = "Weapons")
    AWeaponBase* FindWeaponByData(UWeaponDataAsset* TargetData) const;

    // --- 공용 탄약 풀 관리 ---
    UFUNCTION(BlueprintPure, Category = "Ammo")
    int32 GetReserveAmmo(EAmmoType AmmoType) const;

    UFUNCTION(BlueprintPure, Category = "Ammo")
    int32 GetMaxAmmo(EAmmoType AmmoType) const;

    UFUNCTION(BlueprintCallable, Category = "Ammo")
    bool AddAmmo(EAmmoType AmmoType, int32 Amount);

    int32 ConsumeAmmo(EAmmoType AmmoType, int32 RequestedAmount);

    // --- IKeyHolderInterface 구현 ---
    virtual bool HasKey_Implementation(EKeyType RequiredKey) const override;
    virtual void AddKey_Implementation(EKeyType KeyToAdd) override;
    virtual void ConsumeKey_Implementation(EKeyType KeyToConsume) override;

    // ---- 델리게이트 ---

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnWeaponEquippedSignature OnWeaponEquipped;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnHealthChangedSignature OnHealthChanged;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnArmorChangedSignature OnArmorChanged;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnDamageTakenDirectionSignature OnDamageTakenDirection;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnInteractTargetChangedSignature OnInteractTargetChanged;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnKeyInventoryChangedSignature OnKeyInventoryChanged;

    UFUNCTION(BlueprintPure, Category = "Stats")
    float GetCurrentHealth() const { return CurrentHealth; }

    UFUNCTION(BlueprintPure, Category = "Stats")
    float GetMaxHealth() const { return MaxHealth; }

    UFUNCTION(BlueprintCallable, Category = "Stats")
    bool Heal(float Amount, bool bCanOverheal = false);

    UFUNCTION(BlueprintCallable, Category = "Stats")
    bool AddArmor(float Amount, bool bCanOvercharge = false);

    UFUNCTION(BlueprintPure, Category = "Stats")
    float GetCurrentArmor() const { return CurrentArmor; }

    UFUNCTION(BlueprintPure, Category = "Stats")
    float GetMaxArmor() const { return MaxArmor; }

    // 필드에서 무기를 습득했을 때 호출 (이미 보유 중이면 탄약만 추가)
    UFUNCTION(BlueprintCallable, Category = "Weapons")
    bool PickupWeapon(UWeaponDataAsset* WeaponToUnlock, int32 BonusAmmo = 0);

private:
    void InitializeAmmoFromDataTable();
    void UpdateCrouchCamera(float DeltaTime);
    void CycleWeapon(int32 Direction);
    void CheckInteractableFocus();
    AActor* TraceInteractableActor(FHitResult& OutHit) const;

    // CameraInterpolocationSpeed

    FTimerHandle InteractFocusTimerHandle;
    TWeakObjectPtr<AActor> FocusedInteractActor;
    FText LastPromptText;
    bool bLastCanInteract = false;

    float DefaultCameraZ = 0.0f;
    float TargetCameraZ = 0.0f;



    // Is Sprinting
    bool bIsSprinting = false;
};