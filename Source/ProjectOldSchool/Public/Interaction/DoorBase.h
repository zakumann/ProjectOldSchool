// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractableInterface.h"
#include "Interaction/KeyHolderInterface.h"
#include "GameFramework/Actor.h"
#include "DoorBase.generated.h"

class UStaticMeshComponent;
class USoundBase;

UENUM(BlueprintType)
enum class EDoorMoveType : uint8
{
	Slide   UMETA(DisplayName = "슬라이딩 (미닫이/상승 격벽)"),
	Rotate  UMETA(DisplayName = "회전 (여닫이)")
};

UCLASS()
class PROJECTOLDSCHOOL_API ADoorBase : public AActor, public IInteractableInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ADoorBase();

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// --- IInteractableInterface 구현 ---
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt_Implementation() const override;
	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;

	UFUNCTION(BlueprintCallable, Category = "Door")
	void OpenDoor();

	UFUNCTION(BlueprintCallable, Category = "Door")
	void CloseDoor();

	UFUNCTION(BlueprintCallable, Category = "Door")
	void ToggleDoor();

	UFUNCTION(BlueprintCallable, Category = "Door")
	void UnlockDoor();

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsOpen() const { return bIsOpen; }

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsLocked() const { return bIsLocked; }

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	// --- 문 동작 설정 ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Movement")
	EDoorMoveType MoveType = EDoorMoveType::Slide;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Movement", meta = (EditCondition = "MoveType == EDoorMoveType::Slide"))
	FVector SlideOffset = FVector(0.f, 0.f, 250.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Movement", meta = (EditCondition = "MoveType == EDoorMoveType::Rotate"))
	FRotator RotateOffset = FRotator(0.f, 90.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Movement")
	float MoveSpeed = 5.0f;

	// --- 잠금 및 열쇠 설정 ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock")
	bool bIsLocked = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock", meta = (EditCondition = "bIsLocked"))
	EKeyType RequiredKey = EKeyType::RedKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock", meta = (EditCondition = "bIsLocked"))
	bool bConsumeKeyOnUnlock = false; // false면 키카드처럼 재사용 가능, true면 1회용 열쇠

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|State")
	bool bStartsOpen = false;

	// --- 사운드 ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Door|Audio")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Door|Audio")
	TObjectPtr<USoundBase> CloseSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Door|Audio")
	TObjectPtr<USoundBase> UnlockSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Door|Audio")
	TObjectPtr<USoundBase> LockedSound;

private:
	void StartDoorMovement();
	void UpdateDoorMovement(float DeltaTime);
	FText GetKeyDisplayName() const;

	bool bIsOpen = false;
	FVector ClosedLocation;
	FVector OpenLocation;
	FRotator ClosedRotation;
	FRotator OpenRotation;
};
