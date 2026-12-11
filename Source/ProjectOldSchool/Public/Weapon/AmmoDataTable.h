// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Weapon/WeaponDataAsset.h"
#include "AmmoDataTable.generated.h"

USTRUCT(BlueprintType)
struct FAmmoConfigRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo")
	EAmmoType AmmoType = EAmmoType::Pistol;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo", meta = (ClampMin = "0"))
	int32 MaxAmmoLimit = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo", meta = (ClampMin = "0"))
	int32 StartingAmmo = 0; // 게임 시작 시 기본 지급할 예비 탄약 (선택 사항)
};