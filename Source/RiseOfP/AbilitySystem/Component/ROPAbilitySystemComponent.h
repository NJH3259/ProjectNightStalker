// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include <AbilitySystemComponent.h>
#include <GameplayTagContainer.h>
#include <InputTriggers.h>
#include "ROPAbilitySystemComponent.generated.h"

struct FInputActionValue;
struct FROPAbilityGrantInfo;
struct FROPApplyGameplayEffectInfo;

/**
 * 플레이어 및 캐릭터의 Gameplay Ability를 관리하는 AbilitySystemComponent.
 *
 * 캐릭터에 부여되는 Ability 실행과 상태 관리를 담당한다.
 * 플레이어의 경우 입력 태그를 기반으로 GameplayAbility의 활성화 및 입력 이벤트를 처리한다.
 *
 */

UCLASS()
class RISEOFP_API UROPAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()
	
public:
    /* Ability Grant Info로부터 Ability 부여 */
    const FGameplayAbilitySpecHandle GrantAbilityFromInfo(
        const FROPAbilityGrantInfo& AbilityGrantInfo,
        int32 InInputID = INDEX_NONE,
        UObject* InSourceObject = nullptr
    );

    /* Apply GameplayEffect Info로부터 GameplayEffect 적용 */
    const FActiveGameplayEffectHandle ApplyGameplayEffectFromInfo(
        const FROPApplyGameplayEffectInfo& ApplyGameplayEffectInfo
    );

    /* Ability에 대한 입력 처리 */
    void OnAbilityInput(
        const FInputActionValue& InputActionValue,
        FGameplayTag InputTag,
        ETriggerEvent InputTrigger
    );

private:
    /* 활성화된 Ability Instance들에게 들어온 입력 정보 전달 */
    void NotifyInputToActiveAbility(
        FGameplayAbilitySpec& Spec,
        const FInputActionValue& InputActionValue,
        const FGameplayTag& InputTag,
        ETriggerEvent InputTrigger
    );
};
