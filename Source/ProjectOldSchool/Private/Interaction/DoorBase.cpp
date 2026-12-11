// Fill out your copyright notice in the Description page of Project Settings.


#include "Interaction/DoorBase.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

// Sets default values
ADoorBase::ADoorBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootScene;

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(RootScene);
}

// Called when the game starts or when spawned
void ADoorBase::BeginPlay()
{
	Super::BeginPlay();
	
	ClosedLocation = DoorMesh->GetRelativeLocation();
	OpenLocation = ClosedLocation + SlideOffset;

	ClosedRotation = DoorMesh->GetRelativeRotation();
	OpenRotation = ClosedRotation + RotateOffset;

	if (bStartsOpen)
	{
		bIsOpen = true;
		if (MoveType == EDoorMoveType::Slide)
		{
			DoorMesh->SetRelativeLocation(OpenLocation);
		}
		else
		{
			DoorMesh->SetRelativeRotation(OpenRotation);
		}
	}
}

// Called every frame
void ADoorBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateDoorMovement(DeltaTime);
}

void ADoorBase::StartDoorMovement()
{
	SetActorTickEnabled(true);
}

void ADoorBase::UpdateDoorMovement(float DeltaTime)
{
	if (!DoorMesh)
	{
		SetActorTickEnabled(false);
		return;
	}

	if (MoveType == EDoorMoveType::Slide)
	{
		const FVector TargetLoc = bIsOpen ? OpenLocation : ClosedLocation;
		const FVector CurrentLoc = DoorMesh->GetRelativeLocation();

		if (CurrentLoc.Equals(TargetLoc, 0.5f))
		{
			DoorMesh->SetRelativeLocation(TargetLoc);
			SetActorTickEnabled(false);
			return;
		}

		DoorMesh->SetRelativeLocation(FMath::VInterpTo(CurrentLoc, TargetLoc, DeltaTime, MoveSpeed));
	}
	else
	{
		const FRotator TargetRot = bIsOpen ? OpenRotation : ClosedRotation;
		const FRotator CurrentRot = DoorMesh->GetRelativeRotation();

		if (CurrentRot.Equals(TargetRot, 0.5f))
		{
			DoorMesh->SetRelativeRotation(TargetRot);
			SetActorTickEnabled(false);
			return;
		}

		DoorMesh->SetRelativeRotation(FMath::RInterpTo(CurrentRot, TargetRot, DeltaTime, MoveSpeed));
	}
}

bool ADoorBase::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	return true;
}

FText ADoorBase::GetKeyDisplayName() const
{
	switch (RequiredKey)
	{
	case EKeyType::RedKey:    return FText::FromString(TEXT("빨간 열쇠"));
	case EKeyType::BlueKey:   return FText::FromString(TEXT("파란 열쇠"));
	case EKeyType::YellowKey: return FText::FromString(TEXT("노란 열쇠"));
	case EKeyType::MasterKey: return FText::FromString(TEXT("마스터 키"));
	default:                  return FText::FromString(TEXT("열쇠"));
	}
}

FText ADoorBase::GetInteractPrompt_Implementation() const
{
	if (bIsLocked)
	{
		return FText::Format(FText::FromString(TEXT("잠김 ({0} 필요)")), GetKeyDisplayName());
	}
	return bIsOpen ? FText::FromString(TEXT("문 닫기")) : FText::FromString(TEXT("문 열기"));
}

void ADoorBase::Interact_Implementation(APawn* InstigatorPawn)
{
	if (bIsLocked)
	{
		// 플레이어가 IKeyHolderInterface를 구현했고 필요한 열쇠를 가지고 있는지 확인
		if (InstigatorPawn && InstigatorPawn->GetClass()->ImplementsInterface(UKeyHolderInterface::StaticClass()))
		{
			// 해당 열쇠 또는 마스터 키가 있으면 해제
			if (IKeyHolderInterface::Execute_HasKey(InstigatorPawn, RequiredKey) ||
				IKeyHolderInterface::Execute_HasKey(InstigatorPawn, EKeyType::MasterKey))
			{
				if (bConsumeKeyOnUnlock)
				{
					IKeyHolderInterface::Execute_ConsumeKey(InstigatorPawn, RequiredKey);
				}

				UnlockDoor();

				if (UnlockSound)
				{
					UGameplayStatics::PlaySoundAtLocation(this, UnlockSound, GetActorLocation());
				}

				OpenDoor();
				return;
			}
		}

		// 열쇠가 없으면 잠긴 소리만 재생
		if (LockedSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, LockedSound, GetActorLocation());
		}
		return;
	}

	ToggleDoor();
}

void ADoorBase::OpenDoor()
{
	if (bIsOpen) return;

	bIsOpen = true;
	StartDoorMovement();
	if (OpenSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, OpenSound, GetActorLocation());
	}
}

void ADoorBase::CloseDoor()
{
	if (!bIsOpen) return;

	bIsOpen = false;
	StartDoorMovement();
	if (CloseSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, CloseSound, GetActorLocation());
	}
}

void ADoorBase::ToggleDoor()
{
	if (bIsOpen)
	{
		CloseDoor();
	}
	else
	{
		OpenDoor();
	}
}

void ADoorBase::UnlockDoor()
{
	bIsLocked = false;
}