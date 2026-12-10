// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/AmmoPickup.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Character/FPSCharacter.h"

// Sets default values
AAmmoPickup::AAmmoPickup()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

    // 1. 오버랩 감지용 구체 콜리전
    CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
    CollisionSphere->InitSphereRadius(60.f);
    CollisionSphere->SetCollisionProfileName(TEXT("Trigger")); // 폰(Pawn)과 Overlap만 발생
    RootComponent = CollisionSphere;

    // 2. 탄약 상자 메시 (충돌 없음)
    MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
    MeshComp->SetupAttachment(CollisionSphere);
    MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

// Called when the game starts or when spawned
void AAmmoPickup::BeginPlay()
{
	Super::BeginPlay();
    CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AAmmoPickup::OnSphereOverlap);
}

void AAmmoPickup::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (AmmoType == EAmmoType::None || AmmoAmount <= 0) return;

    // 닿은 액터가 플레이어 캐릭터인지 확인
    AFPSCharacter* Player = Cast<AFPSCharacter>(OtherActor);
    if (!Player) return;

    if (Player->AddAmmo(AmmoType, AmmoAmount))
    {
        // 획득 효과음 재생
        if (PickupSound)
        {
            UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
        }
        // 월드에서 아이템 제거
        Destroy();
    }
}
