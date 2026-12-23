// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyBase.generated.h"

class UAnimMontage;
class UBehaviorTree;
class AEnemyProjectile;
class USoundBase;
class UAnimSequence;
class UNiagaraSystem;


UENUM(BlueprintType)
enum class EEnemyCombatType : uint8
{
	Melee       UMETA(DisplayName = "근거리 전용"),
	Ranged      UMETA(DisplayName = "원거리 전용"),
	Hybrid      UMETA(DisplayName = "근거리 + 원거리 복합")
};

// 원거리 공격 투사 방식 열거형
UENUM(BlueprintType)
enum class EEnemyRangedAttackMode : uint8
{
	Projectile  UMETA(DisplayName = "투사체 발사 (Projectile)"),
	Raycast     UMETA(DisplayName = "히트스캔 사격 (Raycast)")
};

UCLASS()
class PROJECTOLDSCHOOL_API AEnemyBase : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AEnemyBase();

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	// --- AI & 전투 인터페이스 ---
	UBehaviorTree* GetBehaviorTree() const { return BehaviorTreeAsset; }
	EEnemyCombatType GetCombatType() const { return CombatType; }
	float GetMeleeRange() const { return MeleeAttackRange; }
	float GetRangedRange() const { return RangedAttackRange; }
	bool IsDead() const { return bIsDead; }

	//UEnemyAnimInstance에서 접근용
	UAnimSequence* GetIdleAnim() const;
	UAnimSequence* GetMoveAnim() const;

	// Behavior Tree Task에서 호출할 공격 함수
	UFUNCTION(BlueprintCallable, Category = "AI|Combat")
	float PerformMeleeAttack(); // 반환값: 공격 지속 시간(초)

	UFUNCTION(BlueprintCallable, Category = "AI|Combat")
	float PerformRangedAttack();

	// 몽타주의 AnimNotify_EnemyAttack 시점에 호출
	void ExecuteAttackHit();

	UFUNCTION(BlueprintCallable, Category = "AI")
	void OnPlayerDetected(AActor* DetectedActor);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	// --- AI 설정 ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat")
	EEnemyCombatType CombatType = EEnemyCombatType::Melee;

	// --- 근거리 스탯 ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Melee", meta = (EditCondition = "CombatType != EEnemyCombatType::Ranged"))
	float MeleeAttackRange = 180.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Melee", meta = (EditCondition = "CombatType != EEnemyCombatType::Ranged"))
	float MeleeDamage = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Melee", meta = (EditCondition = "CombatType != EEnemyCombatType::Ranged"))
	TObjectPtr<UAnimMontage> MeleeAttackMontage;

	// --- 원거리 스탯 ---
	// [추가] 투사체 vs 레이캐스트 선택
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged", meta = (EditCondition = "CombatType != EEnemyCombatType::Melee"))
	EEnemyRangedAttackMode RangedAttackMode = EEnemyRangedAttackMode::Projectile;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged", meta = (EditCondition = "CombatType != EEnemyCombatType::Melee"))
	float RangedAttackRange = 1500.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged", meta = (EditCondition = "CombatType != EEnemyCombatType::Melee"))
	float RangedDamage = 15.f;

	// 투사체 모드일 때만 에디터에서 활성화
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged", meta = (EditCondition = "CombatType != EEnemyCombatType::Melee && RangedAttackMode == EEnemyRangedAttackMode::Projectile"))
	float ProjectileSpeed = 1200.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged", meta = (EditCondition = "CombatType != EEnemyCombatType::Melee && RangedAttackMode == EEnemyRangedAttackMode::Projectile"))
	TSubclassOf<AEnemyProjectile> ProjectileClass;

	// 레이캐스트 모드 전용 설정
	// 탄퍼짐은 반각(도)이다. 3.5이면 전체 7도 원뿔 안에서 무작위로 발사한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged", meta = (EditCondition = "CombatType != EEnemyCombatType::Melee && RangedAttackMode == EEnemyRangedAttackMode::Raycast", ClampMin = "0.0", ClampMax = "45.0"))
	float RaycastSpreadAngle = 3.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged", meta = (EditCondition = "CombatType != EEnemyCombatType::Melee && RangedAttackMode == EEnemyRangedAttackMode::Raycast"))
	float RaycastTraceDistance = 3000.f; // 최소 보장 거리. 실제 거리는 max(이 값, 목표까지 거리 x 1.2)

	// 히트스캔 피해 배율 (즉발이므로 투사체보다 낮게 잡는 것을 권장)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged", meta = (EditCondition = "CombatType != EEnemyCombatType::Melee && RangedAttackMode == EEnemyRangedAttackMode::Raycast", ClampMin = "0.0"))
	float RaycastDamageMultiplier = 1.f;

	// 몸 정면 기준 이 각도(도)를 넘어 플레이어가 뒤쪽에 있으면 발사하지 않는다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged", meta = (EditCondition = "CombatType != EEnemyCombatType::Melee && RangedAttackMode == EEnemyRangedAttackMode::Raycast", ClampMin = "0.0", ClampMax = "180.0"))
	float RaycastMaxFireAngle = 90.f;

	// 발사 피드백 (비워두면 생략)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged|FX")
	TObjectPtr<UNiagaraSystem> RaycastMuzzleVFX;

	// 궤적용 Niagara. 사용자 파라미터 Vector "BeamEnd"에 착탄 지점을 전달한다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged|FX")
	TObjectPtr<UNiagaraSystem> RaycastTracerVFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged|FX")
	TObjectPtr<USoundBase> RaycastFireSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged", meta = (EditCondition = "CombatType != EEnemyCombatType::Melee"))
	FName MuzzleSocketName = FName("MuzzleSocket");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat|Ranged", meta = (EditCondition = "CombatType != EEnemyCombatType::Melee"))
	TObjectPtr<UAnimMontage> RangedAttackMontage;

	// 적대 전환(플레이어 발견) 시 재생할 포효/경고음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Audio")
	TObjectPtr<USoundBase> AlertSound;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI")
	bool bHasAlerted = false;

	// --- 체력 스탯 ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
	float MaxHealth = 100.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stats")
	float CurrentHealth;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stats")
	bool bIsDead = false;

	// --- 피격 및 사망 연출 ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> HitReactMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> DeathMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Locomotion")
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation|Locomotion")
	TObjectPtr<UAnimSequence> MoveAnim;

	// 사망 후 시체가 월드에 남아있는 시간(초)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats")
	float DestroyDelay = 3.0f;

	// 몽타주가 없을 때의 공격 지속 시간(초)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Combat")
	float DefaultAttackDuration = 0.8f;

	float BeginAttack(UAnimMontage* Montage, bool bRanged);
	void DealMeleeDamage();
	void SpawnRangedProjectile(); // Projectile Attack
	void FireRaycastAttack(); // Raycast Attack

	bool bAttackPending = false;
	bool bPendingRanged = false;

	virtual void HandleHitReact();
	virtual void Die();

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};