// Fill out your copyright notice in the Description page of Project Settings.


#include "Interaction/KeyPickup.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AKeyPickup::AKeyPickup()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(60.f);
	CollisionSphere->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = CollisionSphere;

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	MeshComp->SetupAttachment(CollisionSphere);
	MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

// Called when the game starts or when spawned
void AKeyPickup::BeginPlay()
{
	Super::BeginPlay();
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AKeyPickup::OnSphereOverlap);
}

void AKeyPickup::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (KeyType == EKeyType::None || !OtherActor) return;

	// 닿은 액터가 IKeyHolderInterface를 구현했는지 확인
	if (OtherActor->GetClass()->ImplementsInterface(UKeyHolderInterface::StaticClass()))
	{
		// 이미 같은 열쇠를 가지고 있다면 중복 습득 방지
		if (!IKeyHolderInterface::Execute_HasKey(OtherActor, KeyType))
		{
			IKeyHolderInterface::Execute_AddKey(OtherActor, KeyType);

			if (PickupSound)
			{
				UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
			}

			Destroy();
		}
	}
}
