#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemySpawner.generated.h"

class UBoxComponent;
class AEnemyBase;
class UNiagaraSystem;
class USoundBase;

UENUM(BlueprintType)
enum class EEnemySpawnTriggerMode : uint8
{
	OnAreaEnter         UMETA(DisplayName = "특정 구역 진입 시 (TriggerBox)"),
	OnPickupCollected   UMETA(DisplayName = "지정 아이템 습득 시 (Quake 스타일)"),
	Both                UMETA(DisplayName = "구역 진입 또는 아이템 습득 중 먼저 발생 시")
};

USTRUCT(BlueprintType)
struct FEnemySpawnEntry
{
	GENERATED_BODY()

	// 소환할 적 블루프린트 클래스
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<AEnemyBase> EnemyClass;

	// 소환될 위치 (레벨에 배치한 TargetPoint 등)
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<AActor> SpawnPoint;

	// 트리거 발동 후 이 적이 소환될 때까지의 지연 시간(초) - 0이면 즉시 소환
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "0.0"))
	float SpawnDelay = 0.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemyAmbushTriggeredSignature);

UCLASS()
class PROJECTOLDSCHOOL_API AEnemySpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	AEnemySpawner();

	// 외부(스위치, 문 등)에서 수동으로 함정을 발동시키고 싶을 때도 호출 가능
	UFUNCTION(BlueprintCallable, Category = "Spawner")
	void TriggerAmbush();

	UPROPERTY(BlueprintAssignable, Category = "Spawner|Events")
	FOnEnemyAmbushTriggeredSignature OnAmbushTriggered;

protected:
	virtual void BeginPlay() override;

	// 구역 진입 감지용 콜리전 박스
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> TriggerBox;

	// 발동 방식 선택
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner|Trigger")
	EEnemySpawnTriggerMode TriggerMode = EEnemySpawnTriggerMode::OnPickupCollected;

	// 감시할 아이템 목록 (AKeyPickup, AWeaponPickup, AAmmoPickup 등 레벨에 배치된 액터 지정)
	// 플레이어가 이 아이템들 중 하나라도 습득(Destroy)하면 즉시 함정 발동
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawner|Trigger", meta = (EditCondition = "TriggerMode != EEnemySpawnTriggerMode::OnAreaEnter"))
	TArray<TObjectPtr<AActor>> WatchedPickups;

	// 소환할 적과 위치 목록
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawner|Enemies")
	TArray<FEnemySpawnEntry> SpawnList;

	// --- 퀘이크 스타일 텔레포트 스폰 연출 ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner|Effects")
	TObjectPtr<UNiagaraSystem> TeleportSpawnVFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawner|Effects")
	TObjectPtr<USoundBase> TeleportSpawnSound;

	UFUNCTION()
	void OnTriggerBoxOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION()
	void OnWatchedPickupDestroyed(AActor* DestroyedActor);

private:
	void SpawnEnemyAtEntry(int32 EntryIndex);

	bool bHasTriggered = false;
	TArray<FTimerHandle> SpawnTimerHandles;
};