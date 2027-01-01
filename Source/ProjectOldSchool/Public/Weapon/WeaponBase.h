// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponBase.generated.h"

class USkeletalMeshComponent;
class UWeaponDataAsset;
class UNiagaraComponent;
class UAudioComponent;

// UI 갱신용 델리게이트 (현재 탄창 탄약, 예비 탄약, 탄약 사용 여부)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAmmoChangedSignature, int32, CurrentMagAmmo, int32, ReserveAmmo, bool, bUsesAmmo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemyHitSignature);

UCLASS()
class PROJECTOLDSCHOOL_API AWeaponBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWeaponBase();

	void InitializeWeapon(UWeaponDataAsset* InData, APawn* InOwnerPawn, USkeletalMeshComponent* InArmMesh);

	virtual void Fire();
	virtual void StopFire(); // 발사 버튼을 뗐을 때 호출
	virtual void StartReload();
	void CancelReload(); // 무기 교체 시 재장전 중단용
	void InterruptReloadByFire(); // 발사 버튼을 "새로 누른" 순간 호출
	void PlayEquipAnimation(); // 무기 교체 시 호출
	void PlayUnequipAnimation(); // 무기 집어넣을 때 호출
	void FinishEquip();          // 꺼내기 완료 처리
	void BroadcastAmmoUpdate();

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void UnlockWeapon();

	// UI 바인딩용 Getter 및 델리게이트
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnAmmoChangedSignature OnAmmoChanged;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnEnemyHitSignature OnEnemyHit;

	UFUNCTION(BlueprintPure, Category = "Ammo")
	int32 GetCurrentMagAmmo() const { return CurrentMagAmmo; }

	// 탄약 추가 (탄약 아이템 획득 시 사용)
	UFUNCTION(BlueprintPure, Category = "Ammo")
	int32 GetReserveAmmo() const;

	UFUNCTION(BlueprintPure, Category = "Ammo")
	bool IsReloading() const { return bIsReloading; }

	UFUNCTION(BlueprintPure, Category = "Weapons")
	bool IsUnlocked() const { return bIsUnlocked; }

	UFUNCTION(BlueprintPure, Category = "Weapons")
	bool IsEquipping() const { return bIsEquipping; }

	// 데이터 접근용 Getter
	UWeaponDataAsset* GetWeaponData() const { return WeaponData; }

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> MeshComp;

	UPROPERTY(BlueprintReadOnly, Category = "Data")
	TObjectPtr<UWeaponDataAsset> WeaponData;

	UPROPERTY()
	TObjectPtr<APawn> OwnerPawn;

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> OwnerArmMesh;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> ActiveBeamComp;

	UPROPERTY()
	TObjectPtr<UAudioComponent> ActiveBeamAudioComp;

	bool bIsFiringBeam = false;
	bool bPlayedEmptySoundThisPress = false; // 이번 클릭(홀드) 중 빈 총 사운드 재생 여부
	float LastBeamHitmarkerTime = -999.f; // 빔 히트마커가 너무 빠르게 겹쳐 울리는 것 방지

	void StartBeam();
	void StopBeam();
	void ProcessBeamTick(bool bConsumeAmmoAndDealDamage);

	// --- 탄약 상태 ---
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Ammo")
	int32 CurrentMagAmmo = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapons")
	bool bIsUnlocked = false;
	bool bIsEquipping = false;
	bool bIsReloading = false;

	float LastFireTime = -999.f;

	FTimerHandle ReloadTimerHandle;
	FTimerHandle EquipTimerHandle;
	//Effects and sounds
	void PlayFireEffects();
	void SpawnImpactEffects(const FHitResult& HitResult);

	void PerformHitscan();
	void FireProjectile();

	void PlayFireAnimation();
	void PlayReloadAnimation();
	void FinishReload();

	// --- 한 발씩 장전 (샷건) ---
	bool StartShellReload();
	void InsertShell();
	void FinishShellReload();
	void StopShellReload(); // 타이머와 재장전 몽타주 즉시 중단

	bool bIsShellReloading = false;
	bool bFireBuffered = false;     // 탄이 들어가면 바로 발사
	uint64 ReloadStartFrame = 0;
};
