// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/ProjectileBase.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "Character/EnemyBase.h"

// Sets default values
AProjectileBase::AProjectileBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComp"));
	CollisionComp->InitSphereRadius(12.f);
	CollisionComp->SetCollisionProfileName(TEXT("Projectile")); // BlockAllDynamic 기반 커스텀 권장

	// [추가] BSP(Box Brush) 및 모든 물리 오브젝트와의 Hit 이벤트 발생을 코드에서 강제 보장
	CollisionComp->SetNotifyRigidBodyCollision(true);

	RootComponent = CollisionComp;

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	MeshComp->SetupAttachment(CollisionComp);
	MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionComp;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = true; // 기본 바운스 허용 (로켓/플라즈마는 Initialize에서 false 전환)
	ProjectileMovement->Bounciness = 0.55f;
	ProjectileMovement->Friction = 0.2f;
	ProjectileMovement->BounceVelocityStopSimulatingThreshold = 50.f;
}

void AProjectileBase::InitializeProjectile(float InDamage, float InRadius, float InSpeed, int32 InMaxBounces, float InFuseTime, AController* InInstigatorController)
{
	Damage = InDamage;
	ExplosionRadius = InRadius;
	MaxBounceCount = InMaxBounces;
	InstigatorController = InInstigatorController;

	if (ProjectileMovement)
	{
		ProjectileMovement->InitialSpeed = InSpeed;
		ProjectileMovement->MaxSpeed = InSpeed;
		ProjectileMovement->Velocity = GetActorForwardVector() * InSpeed;

		// MaxBounceCount가 0이면(로켓, 플라즈마) 바운스 끄기
		ProjectileMovement->bShouldBounce = (MaxBounceCount > 0);
	}

	if (InFuseTime > 0.f)
	{
		GetWorldTimerManager().SetTimer(FuseTimerHandle, this, &AProjectileBase::Explode, InFuseTime, false);
	}

	// 퓨즈가 없거나 멈춰버린 투사체가 영구히 남지 않도록 안전장치
	SetLifeSpan(InFuseTime > 0.f ? InFuseTime + 1.f : 10.f);
}

// Called when the game starts or when spawned
void AProjectileBase::BeginPlay()
{
	Super::BeginPlay();
	
	if (GetInstigator())
	{
		CollisionComp->IgnoreActorWhenMoving(GetInstigator(), true);
	}

	CollisionComp->OnComponentHit.AddDynamic(this, &AProjectileBase::OnProjectileHit);
	ProjectileMovement->OnProjectileBounce.AddDynamic(this, &AProjectileBase::OnProjectileBounce);

	// [추가] bShouldBounce가 false일 때(로켓/플라즈마) 벽에 닿아 멈추는 즉시 폭발 처리
	ProjectileMovement->OnProjectileStop.AddDynamic(this, &AProjectileBase::OnProjectileStop);
}

void AProjectileBase::OnProjectileStop(const FHitResult& ImpactResult)
{
	if (!bHasExploded)
	{
		Explode();
	}
}

void AProjectileBase::OnProjectileHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bHasExploded || !OtherActor || OtherActor == GetInstigator()) return;

	// 1. 적(AEnemyBase)에게 직격했거나, 2. 바운스를 안 쓰는 무기(로켓/플라즈마)인 경우 즉시 폭발
	if (OtherActor->IsA(AEnemyBase::StaticClass()) || MaxBounceCount <= 0)
	{
		Explode();
	}
}

void AProjectileBase::OnProjectileBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity)
{
	if (bHasExploded) return;

	// 적과 부딪혀서 바운스 이벤트가 먼저 불린 경우 방어 코드
	if (ImpactResult.GetActor() && ImpactResult.GetActor()->IsA(AEnemyBase::StaticClass()))
	{
		Explode();
		return;
	}

	CurrentBounceCount++;

	if (BounceSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, BounceSound, GetActorLocation());
	}

	// 지정된 바운스 횟수(예: 2~3회) 도달 시 폭발
	if (CurrentBounceCount >= MaxBounceCount)
	{
		Explode();
	}
}

void AProjectileBase::Explode()
{
	if (bHasExploded) return;
	bHasExploded = true;

	GetWorldTimerManager().ClearTimer(FuseTimerHandle);

	const FVector ExplosionLocation = GetActorLocation();

	if (ExplosionVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), ExplosionVFX, GetActorLocation());
	}

	if (ExplosionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplosionSound, GetActorLocation());
	}

	// 범위 폭발 피해 (자신과 발사자 제외 여부는 기획에 맞게 조정 가능)
	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(this);
	if (GetInstigator())
	{
		// 자폭 대미지는 아래에서 별도 배율(SelfDamageMultiplier)로 적용하기 위해 기본 광역 피해에서는 제외
		IgnoredActors.Add(GetInstigator());
	}
	if (ExplosionRadius > 0.f)
	{
		UGameplayStatics::ApplyRadialDamageWithFalloff(
			GetWorld(),
			Damage,                // 중심부 최대 대미지
			Damage * 0.25f,        // 외곽 최소 대미지
			ExplosionLocation,
			ExplosionRadius * 0.3f,// 최대 대미지가 들어가는 내부 반경
			ExplosionRadius,       // 전체 폭발 반경
			1.0f,                  // 감쇠 지수 (선형 감소)
			UDamageType::StaticClass(),
			IgnoredActors,
			this,
			InstigatorController
		);

		// 플레이어 자폭 피해 처리 (반경 내에 있을 경우)
		if (bDamageInstigator && GetInstigator() && SelfDamageMultiplier > 0.f)
		{
			const float DistToSelf = FVector::Dist(ExplosionLocation, GetInstigator()->GetActorLocation());
			// 벽 너머에서는 자폭 피해를 받지 않도록 가림 판정
			FHitResult OcclusionHit;
			FCollisionQueryParams OcclusionParams;
			OcclusionParams.AddIgnoredActor(this);
			OcclusionParams.AddIgnoredActor(GetInstigator());
			const bool bOccluded = GetWorld()->LineTraceSingleByChannel(
				OcclusionHit, ExplosionLocation, GetInstigator()->GetActorLocation(), ECC_Visibility, OcclusionParams);

			if (DistToSelf <= ExplosionRadius && !bOccluded)
			{
				// 일반 광역 피해와 같은 감쇠 곡선 (내부 30% 풀, 외곽 25%)
				const float InnerRadius = ExplosionRadius * 0.3f;
				const float Alpha = FMath::Clamp((DistToSelf - InnerRadius) / FMath::Max(ExplosionRadius - InnerRadius, 1.f), 0.f, 1.f);
				const float SelfDamage = Damage * SelfDamageMultiplier * FMath::Lerp(1.f, 0.25f, Alpha);

				UGameplayStatics::ApplyDamage(
					GetInstigator(),
					SelfDamage,
					InstigatorController,
					this,
					UDamageType::StaticClass()
				);
			}
		}

		// 2. 범위 내 캐릭터 및 물리 오브젝트 넉백 적용
		ApplyRadialKnockback();
	}

	Destroy();
}

void AProjectileBase::ApplyRadialKnockback()
{
	const FVector ExplosionLocation = GetActorLocation();

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_PhysicsBody));

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);

	TArray<AActor*> OverlappedActors;
	UKismetSystemLibrary::SphereOverlapActors(
		GetWorld(),
		ExplosionLocation,
		ExplosionRadius,
		ObjectTypes,
		nullptr,
		ActorsToIgnore,
		OverlappedActors
	);

	for (AActor* TargetActor : OverlappedActors)
	{
		if (!TargetActor) continue;

		FVector Direction = TargetActor->GetActorLocation() - ExplosionLocation;
		const float Distance = Direction.Size();
		if (Distance > ExplosionRadius) continue;

		// 폭발 중심에 가까울수록 강한 힘(1.0 -> 0.2) 전달
		const float StrengthRatio = FMath::Clamp(1.f - (Distance / ExplosionRadius), 0.2f, 1.0f);
		Direction.Normalize();

		// 1) 적(AEnemyBase) 및 플레이어(AFPSCharacter) 넉백 처리
		if (ACharacter* HitCharacter = Cast<ACharacter>(TargetActor))
		{
			// 벽 너머 캐릭터는 넉백하지 않음
			FHitResult BlockHit;
			FCollisionQueryParams BlockParams;
			BlockParams.AddIgnoredActor(this);
			BlockParams.AddIgnoredActor(TargetActor);
			if (GetWorld()->LineTraceSingleByChannel(BlockHit, ExplosionLocation, TargetActor->GetActorLocation(), ECC_Visibility, BlockParams))
			{
				continue;
			}

			FVector LaunchVelocity = (Direction * ExplosionImpulse * StrengthRatio) + FVector(0.f, 0.f, UpwardKnockbackBoost * StrengthRatio);
			HitCharacter->LaunchCharacter(LaunchVelocity, true, true);
		}
		// 2) 물리 시뮬레이션 중인 드럼통, 상자 등 프롭 날리기
		else if (UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(TargetActor->GetRootComponent()))
		{
			if (RootPrim->IsSimulatingPhysics())
			{
				RootPrim->AddRadialImpulse(
					ExplosionLocation,
					ExplosionRadius,
					ExplosionImpulse * 1.5f,
					ERadialImpulseFalloff::RIF_Linear,
					true
				);
			}
		}
	}
}