// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/EnemyBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Combat/EnemyProjectile.h"
#include "AI/EnemyAIController.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNotify_EnemyAttack.h"
#include "Perception/AISense_Hearing.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

// Sets default values
AEnemyBase::AEnemyBase()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	// 스폰(AEnemySpawner)되자마자 AIController가 즉시 빙의하도록 설정 (매우 중요!)
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// 이동 방향으로 부드럽게 회전
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);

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

void AEnemyBase::OnPlayerDetected(AActor* DetectedActor)
{
	if (bIsDead || bHasAlerted || !DetectedActor) return;

	bHasAlerted = true;

	if (AlertSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, AlertSound, GetActorLocation());
	}
}

float AEnemyBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	// 1. 체력 차감
	CurrentHealth = FMath::Clamp(CurrentHealth - ActualDamage, 0.f, MaxHealth);

	// 2. 사망 및 피격 분기
	if (CurrentHealth <= 0.f)
	{
		Die();
	}
	else
	{
		HandleHitReact();

		// 3. 살아남았다면 공격자를 즉시 타겟으로 지정해 적대 전환
		AActor* Attacker = EventInstigator ? EventInstigator->GetPawn() : DamageCauser;
		if (Attacker)
		{
			if (AEnemyAIController* AICon = Cast<AEnemyAIController>(GetController()))
			{
				AICon->SetAlertTarget(Attacker);
			}
		}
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

			// 몽타주가 끝나도 다시 일어서지 않도록 마지막 포즈 유지
			if (FAnimMontageInstance* Instance = AnimInst->GetActiveInstanceForMontage(DeathMontage))
			{
				Instance->bEnableAutoBlendOut = false;
			}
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

void AEnemyBase::DealMeleeDamage()
{
	if (bIsDead) return;


	// 전방 근접 구체 판정 (Sweep)
	const FVector Start = GetActorLocation();
	const FVector End = Start + (GetActorForwardVector() * MeleeAttackRange);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	FHitResult HitResult;
	const bool bHit = GetWorld()->SweepSingleByChannel(
		HitResult,
		Start,
		End,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(50.f),
		Params
	);

	if (bHit && HitResult.GetActor() == UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
	{
		UGameplayStatics::ApplyDamage(
			HitResult.GetActor(),
			MeleeDamage,
			GetController(),
			this,
			UDamageType::StaticClass()
		);
	}
}

void AEnemyBase::SpawnRangedProjectile()
{
	if (bIsDead || !ProjectileClass) return;

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (!PlayerPawn) return;

	// 소켓이 있으면 소켓 위치에서, 없으면 가슴 높이 전방에서 발사
	FVector SpawnLoc = GetActorLocation() + (GetActorForwardVector() * 60.f) + FVector(0.f, 0.f, 40.f);
	if (GetMesh() && GetMesh()->DoesSocketExist(MuzzleSocketName))
	{
		SpawnLoc = GetMesh()->GetSocketLocation(MuzzleSocketName);
	}

	// 플레이어 중심부를 향해 투사체 조준
	const FVector TargetLoc = PlayerPawn->GetActorLocation() + FVector(0.f, 0.f, 40.f);
	const FRotator AimRot = UKismetMathLibrary::FindLookAtRotation(SpawnLoc, TargetLoc);

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (AEnemyProjectile* Proj = GetWorld()->SpawnActor<AEnemyProjectile>(ProjectileClass, SpawnLoc, AimRot, SpawnParams))
	{
		Proj->InitProjectile(RangedDamage, ProjectileSpeed);
	}
}

void AEnemyBase::FireRaycastAttack()
{
	if (bIsDead) return;

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (!PlayerPawn) return;

	// 1. 발사 원점 (MuzzleSocket 우선, 없으면 가슴 높이 전방)
	FVector StartLoc = GetActorLocation() + (GetActorForwardVector() * 60.f) + FVector(0.f, 0.f, 40.f);
	if (GetMesh() && GetMesh()->DoesSocketExist(MuzzleSocketName))
	{
		StartLoc = GetMesh()->GetSocketLocation(MuzzleSocketName);
	}

	const FVector TargetLoc = PlayerPawn->GetActorLocation();
	const FVector BaseDir = (TargetLoc - StartLoc).GetSafeNormal();

	// 2. 플레이어가 몸 뒤쪽에 있으면 발사하지 않음 (자기 몸을 관통해 쏘는 것 방지)
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(RaycastMaxFireAngle));
	if (FVector::DotProduct(GetActorForwardVector(), BaseDir.GetSafeNormal2D()) < MinDot) return;

	// 3. 탄퍼짐(반각) 적용. 목표까지 닿도록 트레이스 거리를 보장
	const FVector ShootDir = FMath::VRandCone(BaseDir, FMath::DegreesToRadians(RaycastSpreadAngle));
	const float TraceDistance = FMath::Max(RaycastTraceDistance, FVector::Dist(StartLoc, TargetLoc) * 1.2f);
	const FVector EndLoc = StartLoc + (ShootDir * TraceDistance);

	// 4. 라인트레이스: 자신과 다른 적(시체 포함)은 무시하고, 벽/엄폐물만 차폐로 판정
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	for (TActorIterator<AEnemyBase> It(GetWorld()); It; ++It)
	{
		Params.AddIgnoredActor(*It);
	}

	FHitResult HitResult;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, StartLoc, EndLoc, ECC_Visibility, Params);
	const FVector BeamEnd = bHit ? HitResult.ImpactPoint : EndLoc;

	// 5. 발사 피드백 (총구 화염, 궤적, 소리)
	if (RaycastMuzzleVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), RaycastMuzzleVFX, StartLoc, ShootDir.Rotation());
	}
	if (RaycastTracerVFX)
	{
		if (UNiagaraComponent* Tracer = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), RaycastTracerVFX, StartLoc, ShootDir.Rotation()))
		{
			Tracer->SetVariableVec3(FName(TEXT("User.BeamEnd")), BeamEnd);
		}
	}
	if (RaycastFireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, RaycastFireSound, StartLoc);
	}

#if ENABLE_DRAW_DEBUG
	DrawDebugLine(GetWorld(), StartLoc, BeamEnd, bHit ? FColor::Red : FColor::Yellow, false, 1.5f, 0, 1.5f);
#endif

	// 6. 플레이어에게 명중했을 때만 피해 (다른 물체에 먼저 맞으면 차폐됨)
	if (bHit && HitResult.GetActor() == PlayerPawn)
	{
		UGameplayStatics::ApplyPointDamage(
			PlayerPawn,
			RangedDamage * RaycastDamageMultiplier,
			ShootDir,
			HitResult,
			GetController(),
			this,
			UDamageType::StaticClass()
		);
	}
}



UAnimSequence* AEnemyBase::GetIdleAnim() const
{
	return IdleAnim;
}

UAnimSequence* AEnemyBase::GetMoveAnim() const
{
	return MoveAnim;
}

float AEnemyBase::PerformMeleeAttack()
{
	return BeginAttack(MeleeAttackMontage, false);
}

float AEnemyBase::PerformRangedAttack()
{
	return BeginAttack(RangedAttackMontage, true);
}

float AEnemyBase::BeginAttack(UAnimMontage* Montage, bool bRanged)
{
	if (bIsDead) return 0.f;

	bAttackPending = true;
	bPendingRanged = bRanged;

	float Duration = DefaultAttackDuration;
	bool bHasNotify = false;

	UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (AnimInst && Montage)
	{
		const float Length = AnimInst->Montage_Play(Montage);
		if (Length > 0.f)
		{
			Duration = Length / FMath::Max(Montage->RateScale, KINDA_SMALL_NUMBER);
			bHasNotify = Montage->Notifies.ContainsByPredicate([](const FAnimNotifyEvent& Event)
				{
					return Event.Notify && Event.Notify->IsA<UAnimNotify_EnemyAttack>();
				});
		}
	}

	// 몽타주 트랙에 Notify가 없으면 기존처럼 즉시 판정
	if (!bHasNotify)
	{
		ExecuteAttackHit();
	}
	return Duration;
}

void AEnemyBase::ExecuteAttackHit()
{
	if (bIsDead || !bAttackPending) return;
	bAttackPending = false; // 공격 1회당 판정 1회

	if (bPendingRanged)
	{
		if (RangedAttackMode == EEnemyRangedAttackMode::Raycast)
		{
			FireRaycastAttack();
		}
		else
		{
			SpawnRangedProjectile();
		}
	}
	else
	{
		DealMeleeDamage();
	}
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