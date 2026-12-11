// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Interaction/KeyHolderInterface.h"
#include "PlayerHUDWidget.generated.h"

class UTextBlock;
class UImage;
class UWidget;
class AWeaponBase;

/**
 * 
 */
UCLASS()
class PROJECTOLDSCHOOL_API UPlayerHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;

    // --- 에디터 디자이너와 자동 바인딩될 위젯들 (이름을 정확히 일치시켜야 함) ---
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> HealthText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> AmmoText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> CrosshairImage;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> HitmarkerImage;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> DamageIndicatorImage; // 화면 중앙을 기준으로 회전할 부채꼴/화살표 이미지

    // --- 상호작용 프롬프트 (WBP_PlayerHUD에 추가 시 자동 연동) ---
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UWidget> InteractPromptContainer;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> InteractPromptText;

    // --- 보유 열쇠 아이콘 (WBP_PlayerHUD에 추가 시 자동 연동) ---
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UImage> RedKeyIcon;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UImage> BlueKeyIcon;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UImage> YellowKeyIcon;

    // --- 이벤트 콜백 함수 ---
    UFUNCTION()
    void HandleWeaponEquipped(AWeaponBase* NewWeapon);

    UFUNCTION()
    void HandleAmmoChanged(int32 CurrentMag, int32 Reserve, bool bUsesAmmo);

    UFUNCTION()
    void HandleHealthChanged(float CurrentHealth, float MaxHealth);

    UFUNCTION()
    void HandleEnemyHit();

    UFUNCTION()
    void HandleDamageDirection(float AngleDegrees);

    UFUNCTION()
    void HandleInteractTargetChanged(bool bCanInteract, FText PromptText);

    UFUNCTION()
    void HandleKeyInventoryChanged(EKeyType KeyType, bool bHasKey);

private:
    UPROPERTY()
    TObjectPtr<AWeaponBase> BoundWeapon;

    FTimerHandle HitmarkerTimerHandle;
    FTimerHandle DamageIndicatorTimerHandle;

    void HideHitmarker();
    void HideDamageIndicator();
};
