#include "AI/EnemyAIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "GameFramework/Character.h"
#include "Character/EnemyBase.h"
#include "Character/FPSCharacter.h"

const FName AEnemyAIController::Key_TargetActor(TEXT("TargetActor"));
const FName AEnemyAIController::Key_CombatType(TEXT("CombatType"));
const FName AEnemyAIController::Key_CanMeleeAttack(TEXT("CanMeleeAttack"));
const FName AEnemyAIController::Key_CanRangedAttack(TEXT("CanRangedAttack"));
const FName AEnemyAIController::Key_IsAlerted(TEXT("IsAlerted"));

AEnemyAIController::AEnemyAIController()
{
	AIPerceptionComp = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerceptionComp"));
	SetPerceptionComponent(*AIPerceptionComp);

	// 1. 시각(Sight) 설정
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 2000.f;                  // 최대 시야 거리 (20m)
	SightConfig->LoseSightRadius = 2500.f;              // 시야 상실 거리
	SightConfig->PeripheralVisionAngleDegrees = 75.f;   // 좌우 75도(총 150도) 시야각
	SightConfig->SetMaxAge(5.0f);
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = false;

	// 2. 청각(Hearing) 설정 (총소리 감지용)
	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange = 2500.f;               // 총소리 감지 반경 (25m)
	HearingConfig->SetMaxAge(3.0f);
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = false;

	AIPerceptionComp->ConfigureSense(*SightConfig);
	AIPerceptionComp->ConfigureSense(*HearingConfig);
	AIPerceptionComp->SetDominantSense(SightConfig->GetSenseImplementation());
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	AIPerceptionComp->OnTargetPerceptionUpdated.AddDynamic(this, &AEnemyAIController::OnTargetPerceptionUpdated);

	AEnemyBase* Enemy = Cast<AEnemyBase>(InPawn);
	if (!Enemy || !Enemy->GetBehaviorTree()) return;

	UBlackboardComponent* BBComp = nullptr;
	if (UseBlackboard(Enemy->GetBehaviorTree()->BlackboardAsset, BBComp))
	{
		// 시작 시에는 비적대(대기) 상태로 초기화
		BBComp->SetValueAsBool(Key_IsAlerted, false);
		BBComp->SetValueAsObject(Key_TargetActor, nullptr);
		BBComp->SetValueAsEnum(Key_CombatType, static_cast<uint8>(Enemy->GetCombatType()));

		RunBehaviorTree(Enemy->GetBehaviorTree());
	}
}

void AEnemyAIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	// 플레이어 캐릭터인지 확인 (적 아군끼리 감지하는 것 방지)
	if (!Actor || !Actor->IsA(ACharacter::StaticClass()) || Actor->IsA(AEnemyBase::StaticClass()))
	{
		return;
	}

	// 시야에 들어왔거나 총소리를 들었을 때 즉시 적대 전환
	if (Stimulus.WasSuccessfullySensed())
	{
		SetAlertTarget(Actor);
	}
}

void AEnemyAIController::SetAlertTarget(AActor* NewTarget)
{
	if (!IsValidTarget(NewTarget)) return;

	UBlackboardComponent* BBComp = GetBlackboardComponent();
	AEnemyBase* Enemy = Cast<AEnemyBase>(GetPawn());
	if (!BBComp || !Enemy) return;

	// 이미 적대 상태라면 타겟만 갱신하고 중복 포효 방지
	if (!BBComp->GetValueAsBool(Key_IsAlerted))
	{
		BBComp->SetValueAsBool(Key_IsAlerted, true);
		Enemy->OnPlayerDetected(NewTarget);
	}

	BBComp->SetValueAsObject(Key_TargetActor, NewTarget);

	// 첫 발견 프레임에 MoveTo로 먼저 빠지지 않도록 공격 가능 상태를 즉시 갱신
	UpdateCombatFlags(NewTarget);
}

bool AEnemyAIController::IsValidTarget(const AActor* Target) const
{
	if (!IsValid(Target) || !Target->IsA<ACharacter>() || Target->IsA<AEnemyBase>()) return false;

	const AFPSCharacter* Player = Cast<AFPSCharacter>(Target);
	return !Player || !Player->IsDead();
}

void AEnemyAIController::UpdateCombatFlags(AActor* Target)
{
	UBlackboardComponent* BBComp = GetBlackboardComponent();
	AEnemyBase* Enemy = Cast<AEnemyBase>(GetPawn());
	if (!BBComp || !Enemy || !Target) return;

	const float Distance = FVector::Dist(Enemy->GetActorLocation(), Target->GetActorLocation());
	const bool bHasLineOfSight = LineOfSightTo(Target);
	const EEnemyCombatType Type = Enemy->GetCombatType();

	BBComp->SetValueAsBool(Key_CanMeleeAttack,
		Type != EEnemyCombatType::Ranged && Distance <= Enemy->GetMeleeRange() && bHasLineOfSight);
	BBComp->SetValueAsBool(Key_CanRangedAttack,
		Type != EEnemyCombatType::Melee && Distance <= Enemy->GetRangedRange() && bHasLineOfSight);
}

void AEnemyAIController::ClearTarget()
{
	if (UBlackboardComponent* BBComp = GetBlackboardComponent())
	{
		BBComp->SetValueAsBool(Key_CanMeleeAttack, false);
		BBComp->SetValueAsBool(Key_CanRangedAttack, false);
		BBComp->SetValueAsBool(Key_IsAlerted, false);
		BBComp->ClearValue(Key_TargetActor);
	}
}