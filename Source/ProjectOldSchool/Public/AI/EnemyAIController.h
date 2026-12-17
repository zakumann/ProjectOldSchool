#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "EnemyAIController.generated.h"

class UBlackboardComponent;
class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UAISenseConfig_Hearing;

UCLASS()
class PROJECTOLDSCHOOL_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIController();

	// Blackboard 키 이름 상수 (오타 방지)
	static const FName Key_TargetActor;
	static const FName Key_CombatType;
	static const FName Key_CanMeleeAttack;
	static const FName Key_CanRangedAttack;
	static const FName Key_IsAlerted;

	// 시야·청각 포착 또는 피격 시 적대 상태로 전환하는 함수
	UFUNCTION(BlueprintCallable, Category = "AI")
	void SetAlertTarget(AActor* NewTarget);

	bool IsValidTarget(const AActor* Target) const;
	void UpdateCombatFlags(AActor* Target); // 공격 가능 여부 판정 (단일 출처)
	void ClearTarget();
	
protected:
	virtual void OnPossess(APawn* InPawn) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI|Perception")
	TObjectPtr<UAIPerceptionComponent> AIPerceptionComp;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);
};