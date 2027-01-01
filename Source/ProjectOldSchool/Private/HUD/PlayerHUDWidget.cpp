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

	// 시작 시 상호작용 프롬프트 및 열쇠 아이콘 숨김
	if (InteractPromptContainer)
	{
		InteractPromptContainer->SetVisibility(ESlateVisibility::Collapsed);
	}
	else if (InteractPromptText)
	{
		InteractPromptText->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (RedKeyIcon)    RedKeyIcon->SetVisibility(ESlateVisibility::Collapsed);
	if (BlueKeyIcon)   BlueKeyIcon->SetVisibility(ESlateVisibility::Collapsed);
	if (YellowKeyIcon) YellowKeyIcon->SetVisibility(ESlateVisibility::Collapsed);

	if (AFPSCharacter* Player = Cast<AFPSCharacter>(GetOwningPlayerPawn()))
	{
		Player->OnHealthChanged.AddDynamic(this, &UPlayerHUDWidget::HandleHealthChanged);
		Player->OnWeaponEquipped.AddDynamic(this, &UPlayerHUDWidget::HandleWeaponEquipped);
		Player->OnDamageTakenDirection.AddDynamic(this, &UPlayerHUDWidget::HandleDamageDirection);
		Player->OnInteractTargetChanged.AddDynamic(this, &UPlayerHUDWidget::HandleInteractTargetChanged);
		Player->OnKeyInventoryChanged.AddDynamic(this, &UPlayerHUDWidget::HandleKeyInventoryChanged);
		Player->OnArmorChanged.AddDynamic(this, &UPlayerHUDWidget::HandleArmorChanged);
		HandleArmorChanged(Player->GetCurrentArmor(), Player->GetMaxArmor());

		// 초기 체력 및 무기 상태 즉시 반영
		HandleHealthChanged(Player->GetCurrentHealth(), Player->GetMaxHealth());
		if (Player->GetCurrentWeapon())
		{
			HandleWeaponEquipped(Player->GetCurrentWeapon());
		}

		// 이미 보유 중인 열쇠가 있다면 초기 아이콘 동기화
		if (IKeyHolderInterface::Execute_HasKey(Player, EKeyType::RedKey))    HandleKeyInventoryChanged(EKeyType::RedKey, true);
		if (IKeyHolderInterface::Execute_HasKey(Player, EKeyType::BlueKey))   HandleKeyInventoryChanged(EKeyType::BlueKey, true);
		if (IKeyHolderInterface::Execute_HasKey(Player, EKeyType::YellowKey)) HandleKeyInventoryChanged(EKeyType::YellowKey, true);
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

        // 새 무기의 현재 탄약 상태를 즉시 UI에 반영
		BoundWeapon->BroadcastAmmoUpdate();
    }
}

void UPlayerHUDWidget::HandleAmmoChanged(int32 CurrentMagAmmo, int32 ReserveAmmo, bool bUsesAmmo)
{
    if (!AmmoText) return;

	if (!bUsesAmmo)
	{
		AmmoText->SetText(FText::FromString(TEXT("∞")));
		return;
	}

	// bConsumeDirectlyFromReserve 무기 장착 시 총 보유 탄약(예: 150)만 출력
	if (BoundWeapon && BoundWeapon->GetWeaponData() && BoundWeapon->GetWeaponData()->bConsumeDirectlyFromReserve)
	{
		AmmoText->SetText(FText::AsNumber(ReserveAmmo));
		return;
	}

	// 일반 탄창형 무기 출력 (예: 30 / 120)
	const FString AmmoString = FString::Printf(TEXT("%d / %d"), CurrentMagAmmo, ReserveAmmo);
	AmmoText->SetText(FText::FromString(AmmoString));
}


void UPlayerHUDWidget::HandleHealthChanged(float CurrentHealth, float MaxHealth)
{
    if (!HealthText) return;
	HealthText->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::CeilToInt(CurrentHealth))));
}

void UPlayerHUDWidget::HandleArmorChanged(float CurrentArmor, float MaxArmor)
{
	if (!ArmorText) return;
	ArmorText->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::CeilToInt(CurrentArmor))));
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

void UPlayerHUDWidget::HandleInteractTargetChanged(bool bCanInteract, FText PromptText)
{
    const ESlateVisibility NewVis = bCanInteract ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;

	if (InteractPromptContainer)
	{
		InteractPromptContainer->SetVisibility(NewVis);
	}

	if (InteractPromptText)
	{
		if (bCanInteract)
		{
			const FText FormattedPrompt = FText::Format(FText::FromString(TEXT("[E] {0}")), PromptText);
			InteractPromptText->SetText(FormattedPrompt);
		}

		if (!InteractPromptContainer)
		{
			InteractPromptText->SetVisibility(NewVis);
		}
	}
}

void UPlayerHUDWidget::HandleKeyInventoryChanged(EKeyType KeyType, bool bHasKey)
{
    const ESlateVisibility NewVis = bHasKey ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;

	switch (KeyType)
	{
	case EKeyType::RedKey:
		if (RedKeyIcon) RedKeyIcon->SetVisibility(NewVis);
		break;

	case EKeyType::BlueKey:
		if (BlueKeyIcon) BlueKeyIcon->SetVisibility(NewVis);
		break;

	case EKeyType::YellowKey:
		if (YellowKeyIcon) YellowKeyIcon->SetVisibility(NewVis);
		break;

	case EKeyType::MasterKey:
		if (RedKeyIcon)    RedKeyIcon->SetVisibility(NewVis);
		if (BlueKeyIcon)   BlueKeyIcon->SetVisibility(NewVis);
		if (YellowKeyIcon) YellowKeyIcon->SetVisibility(NewVis);
		break;

	default:
		break;
	}
}