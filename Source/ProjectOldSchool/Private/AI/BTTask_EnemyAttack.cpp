#include "AI/BTTask_EnemyAttack.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "AI/EnemyAIController.h"
#include "Character/EnemyBase.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	struct FEnemyAttackMemory
	{
		float Remaining;
	};
}

UBTTask_EnemyAttack::UBTTask_EnemyAttack()
{
	NodeName = TEXT("Enemy Attack");
	bNotifyTick = true;
}

EBTNodeResult::Type UBTTask_EnemyAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	UBlackboardComponent* BBComp = OwnerComp.GetBlackboardComponent();
	if (!AICon || !BBComp) return EBTNodeResult::Failed;

	AEnemyBase* Enemy = Cast<AEnemyBase>(AICon->GetPawn());
	if (!Enemy || Enemy->IsDead()) return EBTNodeResult::Failed;

	// 공격 직전 플레이어 방향으로 몸 회전 정렬
	if (AActor* Target = Cast<AActor>(BBComp->GetValueAsObject(AEnemyAIController::Key_TargetActor)))
	{
		FRotator LookRot = UKismetMathLibrary::FindLookAtRotation(Enemy->GetActorLocation(), Target->GetActorLocation());
		Enemy->SetActorRotation(FRotator(0.f, LookRot.Yaw, 0.f));
	}

	if (bIsRangedAttack)
	{
		Enemy->PerformRangedAttack();
	}
	else
	{
		Enemy->PerformMeleeAttack();
	}

	return EBTNodeResult::Succeeded;
}

void UBTTask_EnemyAttack::TickTask(UBehaviorTreeComponent &OwnerComp, uint8 *NodeMemory, float DeltaSeconds)
{
	FEnemyAttackMemory* Memory = reinterpret_cast<FEnemyAttackMemory*>(NodeMemory);
	Memory->Remaining -= DeltaSeconds;
	if (Memory->Remaining <= 0.f)
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
	}
}

uint16 UBTTask_EnemyAttack::GetInstanceMemorySize() const
{
    return sizeof(FEnemyAttackMemory);
}