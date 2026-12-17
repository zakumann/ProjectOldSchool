#include "AI/BTService_UpdateCombatState.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AI/EnemyAIController.h"
#include "Character/EnemyBase.h"

UBTService_UpdateCombatState::UBTService_UpdateCombatState()
{
	NodeName = TEXT("Update Combat State");
	Interval = 0.2f;
	RandomDeviation = 0.05f;
}

void UBTService_UpdateCombatState::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AEnemyAIController* AICon = Cast<AEnemyAIController>(OwnerComp.GetAIOwner());
	UBlackboardComponent* BBComp = OwnerComp.GetBlackboardComponent();
	if (!AICon || !BBComp) return;

	AActor* Target = Cast<AActor>(BBComp->GetValueAsObject(AEnemyAIController::Key_TargetActor));

	// 타겟이 사라졌거나 사망하면 적대 상태 해제
	if (!AICon->IsValidTarget(Target))
	{
		AICon->ClearTarget();
		return;
	}

	AICon->UpdateCombatFlags(Target);
}