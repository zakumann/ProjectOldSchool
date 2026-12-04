// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponBase.generated.h"

class USkeletalMeshComponent;
class UWeaponDataAsset;

UCLASS()
class PROJECTOLDSCHOOL_API AWeaponBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWeaponBase();

	void InitializeWeapon(UWeaponDataAsset* InData, APawn* InOwnerPawn, USkeletalMeshComponent* InArmMesh);
	virtual void Fire();
	void PlayEquipAnimation(); // 무기 교체 시 호출

	// 데이터 접근용 Getter
	UWeaponDataAsset* GetWeaponData() const { return WeaponData; }

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> MeshComp;

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	TObjectPtr<UWeaponDataAsset> WeaponData;

	UPROPERTY()
	TObjectPtr<APawn> OwnerPawn;

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> OwnerArmMesh;


	UPROPERTY()
	float LastFireTime = -999.f;

	void PerformHitscan();
	void PlayFireAnimation();
};
