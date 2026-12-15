#include "Gameplay/EnemySpawner.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "Character/FPSCharacter.h"
#include "Character/EnemyBase.h"
#include "TimerManager.h"

AEnemySpawner::AEnemySpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->InitBoxExtent(FVector(250.f, 250.f, 150.f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = TriggerBox;
}

void AEnemySpawner::BeginPlay()
{
	Super::BeginPlay();

	// 1. 구역 진입 트리거 활성화 여부 설정
	if (TriggerMode == EEnemySpawnTriggerMode::OnAreaEnter || TriggerMode == EEnemySpawnTriggerMode::Both)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AEnemySpawner::OnTriggerBoxOverlap);
	}
	else
	{
		// 아이템 습득 전용 모드일 때는 불필요한 오버랩 연산 차단
		TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// 2. 지정된 아이템(열쇠, 무기, 탄약 등)의 습득(Destroy) 감지 바인딩
	if (TriggerMode == EEnemySpawnTriggerMode::OnPickupCollected || TriggerMode == EEnemySpawnTriggerMode::Both)
	{
		for (AActor* PickupActor : WatchedPickups)
		{
			if (IsValid(PickupActor))
			{
				PickupActor->OnDestroyed.AddDynamic(this, &AEnemySpawner::OnWatchedPickupDestroyed);
			}
		}
	}
}

void AEnemySpawner::OnTriggerBoxOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (bHasTriggered) return;

	if (Cast<AFPSCharacter>(OtherActor))
	{
		TriggerAmbush();
	}
}

void AEnemySpawner::OnWatchedPickupDestroyed(AActor* DestroyedActor)
{
	if (bHasTriggered) return;

	TriggerAmbush();
}

void AEnemySpawner::TriggerAmbush()
{
	if (bHasTriggered) return;
	bHasTriggered = true;

	// 중복 발동 방지를 위해 트리거 콜리전 비활성화
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	OnAmbushTriggered.Broadcast();

	SpawnTimerHandles.SetNum(SpawnList.Num());

	for (int32 i = 0; i < SpawnList.Num(); ++i)
	{
		const FEnemySpawnEntry& Entry = SpawnList[i];
		if (!Entry.EnemyClass || !Entry.SpawnPoint) continue;

		if (Entry.SpawnDelay > 0.f)
		{
			FTimerDelegate TimerDel;
			TimerDel.BindUObject(this, &AEnemySpawner::SpawnEnemyAtEntry, i);

			GetWorldTimerManager().SetTimer(
				SpawnTimerHandles[i],
				TimerDel,
				Entry.SpawnDelay,
				false
			);
		}
		else
		{
			SpawnEnemyAtEntry(i);
		}
	}
}

void AEnemySpawner::SpawnEnemyAtEntry(int32 EntryIndex)
{
	if (!SpawnList.IsValidIndex(EntryIndex)) return;

	const FEnemySpawnEntry& Entry = SpawnList[EntryIndex];
	if (!Entry.EnemyClass || !Entry.SpawnPoint) return;

	const FVector SpawnLoc = Entry.SpawnPoint->GetActorLocation();
	FRotator SpawnRot = Entry.SpawnPoint->GetActorRotation();

	// 플레이어가 월드에 있다면 스폰 시 플레이어 방향을 바라보도록 Yaw 회전 정렬
	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
	{
		FRotator LookAtRot = UKismetMathLibrary::FindLookAtRotation(SpawnLoc, PlayerPawn->GetActorLocation());
		SpawnRot.Yaw = LookAtRot.Yaw;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AEnemyBase* SpawnedEnemy = GetWorld()->SpawnActor<AEnemyBase>(
		Entry.EnemyClass,
		SpawnLoc,
		SpawnRot,
		SpawnParams
	);

	if (SpawnedEnemy)
	{
		// 퀘이크 1 특유의 텔레포트 섬광/번개 파티클 및 텔레포트 사운드 재생
		if (TeleportSpawnVFX)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), TeleportSpawnVFX, SpawnLoc, SpawnRot);
		}

		if (TeleportSpawnSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, TeleportSpawnSound, SpawnLoc);
		}
	}
}
