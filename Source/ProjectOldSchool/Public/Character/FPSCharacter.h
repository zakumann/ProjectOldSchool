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
struct FInputActionValue;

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
    TObjectPtr<UInputAction> Slot1Action;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> Slot2Action;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> Slot3Action;

    // --- 무기 시스템 ---
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapons")
    TArray<TObjectPtr<UWeaponDataAsset>> DefaultWeapons;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapons")
    TArray<TObjectPtr<AWeaponBase>> SpawnedWeapons;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapons")
    TObjectPtr<AWeaponBase> CurrentWeapon;

    // --- 입력 콜백 함수 ---
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void FireWeapon();

    void EquipSlot1();
    void EquipSlot2();
    void EquipSlot3();
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

    void EquipWeapon(int32 SlotIndex);
    USkeletalMeshComponent* GetFirstPersonArm() const { return FirstPersonArm; }

};
