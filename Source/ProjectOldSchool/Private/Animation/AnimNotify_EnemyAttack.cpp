#include "Animation/AnimNotify_EnemyAttack.h"
#include "Components/SkeletalMeshComponent.h"
#include "Character/EnemyBase.h"

void UAnimNotify_EnemyAttack::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (AEnemyBase* Enemy = MeshComp ? Cast<AEnemyBase>(MeshComp->GetOwner()) : nullptr)
	{
		Enemy->ExecuteAttackHit();
	}
}