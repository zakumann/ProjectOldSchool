// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FPSCharacter.generated.h"

class UCameraComponent;
class USkeletalMeshComponent;
class UInputMappingContext;
class UInputAction;
class UWeaponDataAsset;
class AWeaponBase;
class UPlayerHUDWidget;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChangedSignature, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDamageTakenDirectionSignature, float, DamageAngleDegrees);


UCLASS()
class PROJECTOLDSCHOOL_API AFPSCharacter : public ACharacter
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
    TObjectPtr<UInputAction> FireAction;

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

    // --- 무기 시스템 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapons")
    TArray<TObjectPtr<UWeaponDataAsset>> DefaultWeapons;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapons")
    TArray<TObjectPtr<AWeaponBase>> SpawnedWeapons;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapons")
    TObjectPtr<AWeaponBase> CurrentWeapon;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
    float MaxHealth = 100.f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stats")
    float CurrentHealth;

    FTimerHandle WeaponSwapTimerHandle;
    int32 PendingWeaponSlotIndex = INDEX_NONE;
    bool bIsSwappingWeapon = false;

    // --- UI ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
    TSubclassOf<UPlayerHUDWidget> PlayerHUDWidgetClass;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "UI")
    TObjectPtr<UPlayerHUDWidget> PlayerHUDWidget;

    // --- 입력 콜백 함수 ---
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void FireWeapon();
    void FireWeaponPressed();
    void ReloadWeapon();

    void EquipSlot1();
    void EquipSlot2();
    void EquipSlot3();
    void EquipSlot4();

    void FinishWeaponSwap();
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

    void EquipWeapon(int32 SlotIndex);
    USkeletalMeshComponent* GetFirstPersonArm() const { return FirstPersonArm; }

    // UI에서 현재 장착된 무기를 참조할 수 있도록 Getter 추가
    UFUNCTION(BlueprintPure, Category = "Weapons")
    AWeaponBase* GetCurrentWeapon() const { return CurrentWeapon; }

    UFUNCTION(BlueprintPure, Category = "Weapons")
    AWeaponBase* FindWeaponByData(UWeaponDataAsset* TargetData) const;

    // 무기 교체 시 UI가 새 무기의 델리게이트를 구독하도록 알리는 이벤트
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeaponEquippedSignature, AWeaponBase*, NewWeapon);

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnWeaponEquippedSignature OnWeaponEquipped;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnHealthChangedSignature OnHealthChanged;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnDamageTakenDirectionSignature OnDamageTakenDirection;

    UFUNCTION(BlueprintPure, Category = "Stats")
    float GetCurrentHealth() const { return CurrentHealth; }

    UFUNCTION(BlueprintPure, Category = "Stats")
    float GetMaxHealth() const { return MaxHealth; }

    // 필드에서 무기를 습득했을 때 호출 (이미 보유 중이면 탄약만 추가)
    UFUNCTION(BlueprintCallable, Category = "Weapons")
    bool PickupWeapon(UWeaponDataAsset* WeaponToUnlock, int32 BonusAmmo = 0);
};
