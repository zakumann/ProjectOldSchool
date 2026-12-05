// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/AmmoPickup.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Character/FPSCharacter.h"
#include "Weapon/WeaponBase.h"
#include "Weapon/WeaponDataAsset.h"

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
    if (!TargetWeaponData || AmmoAmount <= 0) return;

    // 닿은 액터가 플레이어 캐릭터인지 확인
    AFPSCharacter* Player = Cast<AFPSCharacter>(OtherActor);
    if (!Player) return;

    // 플레이어가 보유한 무기 목록에서 TargetWeaponData와 일치하는 무기 검색
    // (현재 손에 들고 있지 않더라도 인벤토리에 있으면 탄약 충전 가능)
    AWeaponBase* TargetWeapon = Player->FindWeaponByData(TargetWeaponData);
    if (!TargetWeapon) return;

    // 이미 예비 탄약이 최대치라면 아이템을 먹지 않고 통과 (자원 낭비 방지)
    if (TargetWeapon->GetReserveAmmo() >= TargetWeaponData->MaxReserveAmmo)
    {
        return;
    }

    // 탄약 추가 및 UI 자동 갱신 (AddReserveAmmo 내부에서 BroadcastAmmoUpdate 호출됨)
    TargetWeapon->AddReserveAmmo(AmmoAmount);

    // 획득 효과음 재생
    if (PickupSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
    }

    // 월드에서 아이템 제거
    Destroy();
}
