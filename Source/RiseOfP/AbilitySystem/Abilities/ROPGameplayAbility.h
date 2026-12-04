// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include <Abilities/GameplayAbility.h>
#include <InputTriggers.h>
#include "ROPGameplayAbility.generated.h"

struct FInputActionValue;
struct FGameplayTag;

/**
 * 프로젝트 내 GameplayAbility Base 클래스
 */
UCLASS()
class RISEOFP_API UROPGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
    UROPGameplayAbility();

public:
    /* Ability 활성화 상태에서 수신받은 입력 처리 */
    virtual void OnNotifyAbilityInput(
        const FInputActionValue& InputActionValue,
        const FGameplayTag& InputTag,
        ETriggerEvent InputTrigger
    );

public:
    /* TryActivateAbility 직전 활성화 트리거가 된 입력 태그 지정 */
    void SetLastActivationInputTag(const FGameplayTag& InputTag);

public:
    FORCEINLINE ETriggerEvent GetActivateInputTrigger() const
    {
        return ActivateInputTrigger;
    }

    FORCEINLINE ETriggerEvent GetInputPressedTrigger() const
    {
        return InputPressedTrigger;
    }

    FORCEINLINE ETriggerEvent GetInputReleasedTrigger() const
    {
        return InputReleasedTrigger;
    }

protected:
    void SetActivateInputTrigger(ETriggerEvent InputTrigger);
    void SetPressedInputTrigger(ETriggerEvent InputTrigger);
    void SetReleasedInputTrigger(ETriggerEvent InputTrigger);

protected:
    FORCEINLINE const FGameplayTag& GetLastActivationInputTag() const
    {
        return LastActivationInputTag;
    }

    /* AbilitySystemComponent 내 Tag 지정 여부 반환 */
    bool HasMatchingGameplayTag(const FGameplayTag& Tag) const;

private:
    /* Ability 활성화 트리거가 된 Input Tag */
    UPROPERTY(Transient)
    FGameplayTag LastActivationInputTag;

private:
    /* 해당 Ability가 활성화되기 위한 입력 트리거 조건 */
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    ETriggerEvent ActivateInputTrigger = ETriggerEvent::None;

    /* 해당 Ability에서 InputPressed로 처리할 입력 트리거 조건 */
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    ETriggerEvent InputPressedTrigger = ETriggerEvent::Started;

    /* 해당 Ability에서 InputReleased로 처리할 입력 트리거 조건 */
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    ETriggerEvent InputReleasedTrigger = ETriggerEvent::Completed;
};
