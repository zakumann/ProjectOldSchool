// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProjectileBase.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class UNiagaraSystem;
class USoundBase;

UCLASS()
class PROJECTOLDSCHOOL_API AProjectileBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AProjectileBase();

	// 무기에서 스폰 직후 스탯 주입용
	void InitializeProjectile(float InDamage, float InRadius, float InSpeed, int32 InMaxBounces, float InFuseTime, AController* InInstigatorController);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollisionComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	// --- 블루프린트(BP_Grenade, BP_Rocket 등)에서 투사체별로 커스텀할 물리/이펙트 ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Physics")
	float ExplosionImpulse = 1200.f; // 폭발 시 캐릭터 및 물리 오브젝트를 밀어내는 힘

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Physics")
	float UpwardKnockbackBoost = 350.f; // 공중으로 살짝 띄워 부머 슈터 특유의 호쾌한 넉백 연출

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Damage")
	bool bDamageInstigator = true; // true면 근접 폭발 시 플레이어도 자폭 피해 입음

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Damage", meta = (EditCondition = "bDamageInstigator", ClampMin = "0.0", ClampMax = "1.0"))
	float SelfDamageMultiplier = 0.5f; // 자폭 피해 배율 (로켓/유탄 점프 밸런스용)

	// --- 폭발 이펙트 및 사운드 (블루프린트에서 각 투사체별로 지정) ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Effects")
	TObjectPtr<UNiagaraSystem> ExplosionVFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Effects")
	TObjectPtr<USoundBase> ExplosionSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Effects")
	TObjectPtr<USoundBase> BounceSound;

	// --- 런타임 상태 ---
	float Damage = 80.f;
	float ExplosionRadius = 300.f;
	int32 MaxBounceCount = 3;
	int32 CurrentBounceCount = 0;
	bool bHasExploded = false;

	UPROPERTY()
	TObjectPtr<AController> InstigatorController;

	FTimerHandle FuseTimerHandle;

	// 바운스(벽/바닥 튕김) 처리
	UFUNCTION()
	void OnProjectileBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity);

	// 적 직격 또는 바운스 비활성화 투사체 충돌 처리
	UFUNCTION()
	void OnProjectileHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	// 모든 벽에 닿는 즉시 폭발(유탄이 아닐경우)
	UFUNCTION()
	void OnProjectileStop(const FHitResult& ImpactResult);

	void Explode();
	void ApplyRadialKnockback();
};
