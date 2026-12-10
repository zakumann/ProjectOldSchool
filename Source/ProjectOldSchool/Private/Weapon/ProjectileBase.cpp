// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/ProjectileBase.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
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
	// 로켓 점프나 자폭 대미지를 허용하려면 GetInstigator()를 IgnoredActors에서 빼면 됩니다.

	UGameplayStatics::ApplyRadialDamage(
		GetWorld(),
		Damage,
		GetActorLocation(),
		ExplosionRadius,
		UDamageType::StaticClass(),
		IgnoredActors,
		this,
		InstigatorController,
		true // bDoFullDamage: 중심에서 멀어져도 동일 대미지를 줄지(true), 감쇠할지(false)
	);

	Destroy();
}