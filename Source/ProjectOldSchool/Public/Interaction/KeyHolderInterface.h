// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "KeyHolderInterface.generated.h"

UENUM(BlueprintType)
enum class EKeyType : uint8
{
	None        UMETA(DisplayName = "열쇠 불필요"),
	RedKey      UMETA(DisplayName = "빨간 열쇠"),
	BlueKey     UMETA(DisplayName = "파란 열쇠"),
	YellowKey   UMETA(DisplayName = "노란 열쇠"),
	MasterKey   UMETA(DisplayName = "마스터 키")
};

// This class does not need to be modified.
UINTERFACE(MinimalAPI, Blueprintable)
class UKeyHolderInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class PROJECTOLDSCHOOL_API IKeyHolderInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	// 특정 열쇠를 보유하고 있는지 확인
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Keys")
	bool HasKey(EKeyType RequiredKey) const;

	// 열쇠 획득 시 인벤토리에 추가
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Keys")
	void AddKey(EKeyType KeyToAdd);

	// 일회용 열쇠일 경우 소모 처리 (선택 사항)
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Keys")
	void ConsumeKey(EKeyType KeyToConsume);
};
