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

	AEnemyBase* Enemy = Cast<AEnemyBase>(AICon->GetPawn());
	AActor* Target = Cast<AActor>(BBComp->GetValueAsObject(AEnemyAIController::Key_TargetActor));
	if (!Enemy || !Target) return;

	const float Distance = FVector::Dist(Enemy->GetActorLocation(), Target->GetActorLocation());
	const bool bHasLineOfSight = AICon->LineOfSightTo(Target);

	const EEnemyCombatType Type = Enemy->GetCombatType();

	// 1. 근거리 공격 가능 여부 (Melee 또는 Hybrid 타입이고 사거리 이내일 때)
	const bool bCanMelee = (Type != EEnemyCombatType::Ranged) && (Distance <= Enemy->GetMeleeRange());

	// 2. 원거리 공격 가능 여부 (Ranged 또는 Hybrid 타입이고, 사거리 이내이며, 벽에 가려지지 않았을 때)
	const bool bCanRanged = (Type != EEnemyCombatType::Melee) && (Distance <= Enemy->GetRangedRange()) && bHasLineOfSight;

	BBComp->SetValueAsBool(AEnemyAIController::Key_CanMeleeAttack, bCanMelee);
	BBComp->SetValueAsBool(AEnemyAIController::Key_CanRangedAttack, bCanRanged);
}