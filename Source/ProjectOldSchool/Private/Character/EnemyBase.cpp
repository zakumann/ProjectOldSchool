// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/EnemyBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"

// Sets default values
AEnemyBase::AEnemyBase()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// 캡슐이 Visibility 트레이스(총알)를 막지 않고, 실제 스켈레탈 메시가 맞도록 콜리전 설정
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

// Called when the game starts or when spawned
void AEnemyBase::BeginPlay()
{
	Super::BeginPlay();
	CurrentHealth = MaxHealth;
}

float AEnemyBase::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser)
{
    if (bIsDead || DamageAmount <= 0.f) return 0.f;

    const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

    CurrentHealth = FMath::Clamp(CurrentHealth - ActualDamage, 0.f, MaxHealth);

    if (CurrentHealth <= 0.f)
    {
        Die();
    }
    else
    {
        HandleHitReact();
    }

    return ActualDamage;
}

void AEnemyBase::HandleHitReact()
{
    // 피격 애니메이션 재생 (산탄총처럼 여러 발이 동시에 맞을 때 경직이 겹치는 걸 방지하려면 조건 추가 가능)
    if (HitReactMontage && GetMesh())
    {
        if (UAnimInstance* AnimInst = GetMesh()->GetAnimInstance())
        {
            AnimInst->Montage_Play(HitReactMontage);
        }
    }
}
void AEnemyBase::Die()
{
    if (bIsDead) return;
    bIsDead = true;

    // 1. 이동 중지 및 AI 컨트롤러 분리
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    DetachFromControllerPendingDestroy();

    // 2. 사망 후 플레이어나 총알이 시체에 걸리지 않도록 충돌 비활성화
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // 3. 사망 애니메이션 재생 (없으면 래그돌 물리 전환)
    if (DeathMontage && GetMesh())
    {
        if (UAnimInstance* AnimInst = GetMesh()->GetAnimInstance())
        {
            AnimInst->Montage_Play(DeathMontage);
        }
    }
    else if (GetMesh())
    {
        // 사망 몽타주가 비어있다면 즉석에서 래그돌로 쓰러지게 처리 (올드스쿨/로우폴리곤에 유용)
        GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
        GetMesh()->SetSimulatePhysics(true);
    }

    // 4. 일정 시간 뒤 액터 제거
    SetLifeSpan(DestroyDelay);
}

// Called every frame
void AEnemyBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AEnemyBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

