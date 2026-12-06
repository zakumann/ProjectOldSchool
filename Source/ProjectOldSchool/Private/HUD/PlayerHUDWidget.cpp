// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/PlayerHUDWidget.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Character/FPSCharacter.h"
#include "Weapon/WeaponBase.h"
#include "Weapon/WeaponDataAsset.h" 
#include "TimerManager.h"

void UPlayerHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 시작 시 히트마커와 피격 방향 표시는 숨김
    if (HitmarkerImage) HitmarkerImage->SetVisibility(ESlateVisibility::Hidden);
    if (DamageIndicatorImage) DamageIndicatorImage->SetVisibility(ESlateVisibility::Hidden);

    if (AFPSCharacter* Player = Cast<AFPSCharacter>(GetOwningPlayerPawn()))
    {
        Player->OnHealthChanged.AddDynamic(this, &UPlayerHUDWidget::HandleHealthChanged);
        Player->OnWeaponEquipped.AddDynamic(this, &UPlayerHUDWidget::HandleWeaponEquipped);
        Player->OnDamageTakenDirection.AddDynamic(this, &UPlayerHUDWidget::HandleDamageDirection);

        // 초기 체력 및 무기 상태 즉시 반영
        HandleHealthChanged(Player->GetCurrentHealth(), Player->GetMaxHealth());
        if (Player->GetCurrentWeapon())
        {
            HandleWeaponEquipped(Player->GetCurrentWeapon());
        }
    }
}
void UPlayerHUDWidget::HandleWeaponEquipped(AWeaponBase* NewWeapon)
{
    if (BoundWeapon)
    {
        BoundWeapon->OnAmmoChanged.RemoveDynamic(this, &UPlayerHUDWidget::HandleAmmoChanged);
        BoundWeapon->OnEnemyHit.RemoveDynamic(this, &UPlayerHUDWidget::HandleEnemyHit);
    }

    BoundWeapon = NewWeapon;

    if (BoundWeapon)
    {
        BoundWeapon->OnAmmoChanged.AddDynamic(this, &UPlayerHUDWidget::HandleAmmoChanged);
        BoundWeapon->OnEnemyHit.AddDynamic(this, &UPlayerHUDWidget::HandleEnemyHit);

        // 장착 직후 탄약 표시 갱신
        const bool bUses = BoundWeapon->GetWeaponData() ? BoundWeapon->GetWeaponData()->bUsesAmmo : false;
        HandleAmmoChanged(BoundWeapon->GetCurrentMagAmmo(), BoundWeapon->GetReserveAmmo(), bUses);
    }
}

void UPlayerHUDWidget::HandleAmmoChanged(int32 CurrentMag, int32 Reserve, bool bUsesAmmo)
{
    if (!AmmoText) return;

    if (!bUsesAmmo)
    {
        AmmoText->SetVisibility(ESlateVisibility::Hidden);
    }
    else
    {
        AmmoText->SetVisibility(ESlateVisibility::Visible);
        AmmoText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), CurrentMag, Reserve)));
    }
}

void UPlayerHUDWidget::HandleHealthChanged(float CurrentHealth, float MaxHealth)
{
    if (!HealthText) return;
    HealthText->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::CeilToInt(CurrentHealth))));
}

void UPlayerHUDWidget::HandleEnemyHit()
{
    if (!HitmarkerImage) return;

    HitmarkerImage->SetVisibility(ESlateVisibility::Visible);

    // 0.15초 뒤에 히트마커 다시 숨김
    GetWorld()->GetTimerManager().ClearTimer(HitmarkerTimerHandle);
    GetWorld()->GetTimerManager().SetTimer(HitmarkerTimerHandle, this, &UPlayerHUDWidget::HideHitmarker, 0.15f, false);
}

void UPlayerHUDWidget::HideHitmarker()
{
	if (HitmarkerImage)
	{
		HitmarkerImage->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UPlayerHUDWidget::HandleDamageDirection(float AngleDegrees)
{
    if (!DamageIndicatorImage) return;

    DamageIndicatorImage->SetVisibility(ESlateVisibility::Visible);
    // 위쪽(12시 방향)을 가리키는 이미지를 기준으로 AngleDegrees만큼 회전시킴
    DamageIndicatorImage->SetRenderTransformAngle(AngleDegrees);

    // 0.8초 뒤에 피격 방향 표시 숨김
    GetWorld()->GetTimerManager().ClearTimer(DamageIndicatorTimerHandle);
    GetWorld()->GetTimerManager().SetTimer(DamageIndicatorTimerHandle, this, &UPlayerHUDWidget::HideDamageIndicator, 0.8f, false);
}

void UPlayerHUDWidget::HideDamageIndicator()
{
	if (DamageIndicatorImage)
	{
		DamageIndicatorImage->SetVisibility(ESlateVisibility::Hidden);
	}
}