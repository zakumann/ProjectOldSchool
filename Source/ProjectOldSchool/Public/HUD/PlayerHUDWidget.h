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

	// --- 기존 에디터 디자이너 바인딩 위젯들 (이름 및 동작 그대로 유지) ---
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ArmorText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> AmmoText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> CrosshairImage;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> HitmarkerImage;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> DamageIndicatorImage; // 화면 중앙을 기준으로 회전할 부채꼴/화살표 이미지

	// --- 신규 추가: 상호작용 프롬프트 (WBP_PlayerHUD에 추가 시 자동 연동) ---
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> InteractPromptContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> InteractPromptText;

	// --- 신규 추가: 보유 열쇠 아이콘 (WBP_PlayerHUD에 추가 시 자동 연동) ---
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> RedKeyIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> BlueKeyIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> YellowKeyIcon;

	// --- 기존 이벤트 콜백 함수 ---
	UFUNCTION()
	void HandleWeaponEquipped(AWeaponBase* NewWeapon);

	UFUNCTION()
	void HandleAmmoChanged(int32 CurrentMag, int32 Reserve, bool bUsesAmmo);

	UFUNCTION()
	void HandleHealthChanged(float CurrentHealth, float MaxHealth);

	UFUNCTION()
	void HandleArmorChanged(float CurrentArmor, float MaxArmor);

	UFUNCTION()
	void HandleEnemyHit();

	UFUNCTION()
	void HandleDamageDirection(float AngleDegrees);

	// --- 신규 이벤트 콜백 함수 ---
	UFUNCTION()
	void HandleInteractTargetChanged(bool bCanInteract, FText PromptText);
	// --- Key Inventory ---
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
