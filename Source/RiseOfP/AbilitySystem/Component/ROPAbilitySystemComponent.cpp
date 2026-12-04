// Fill out your copyright notice in the Description page of Project Settings.


#include "ROPAbilitySystemComponent.h"
#include <GlobalDefines/ROPGameplayTags.h>
#include <GlobalDefines/ROPLogDefines.h>
#include <AbilitySystem/Defines/ROPAbilityStructs.h>
#include <AbilitySystem/Abilities/ROPGameplayAbility.h>

const FGameplayAbilitySpecHandle UROPAbilitySystemComponent::GrantAbilityFromInfo(const FROPAbilityGrantInfo& AbilityGrantInfo,
    int32 InInputID,
    UObject* InSourceObject)
{
    if (!AbilityGrantInfo.AbilityClass)
    {
        ROP_SUBLOG(LogROPAbilitySystem, Error, TEXT("Invalid Ability Class"));
        return FGameplayAbilitySpecHandle();
    }

    FGameplayAbilitySpec AbilitySpec(AbilityGrantInfo.AbilityClass, AbilityGrantInfo.GrantAbilityLevel, InInputID, InSourceObject);

    /* 부여될 Ability에 지정할 Dynamic Tag 부여 */
    AbilitySpec.GetDynamicSpecSourceTags().AppendTags(AbilityGrantInfo.DynamicAbilityTags);

    return GiveAbility(AbilitySpec);
}

const FActiveGameplayEffectHandle UROPAbilitySystemComponent::ApplyGameplayEffectFromInfo(const FROPApplyGameplayEffectInfo& ApplyGameplayEffectInfo)
{
    if (!ApplyGameplayEffectInfo.ApplyGameplayEffectClass)
    {
        ROP_SUBLOG(LogROPAbilitySystem, Error, TEXT("Invalid GameplayEffect Class"));
        return FActiveGameplayEffectHandle();
    }

    const UGameplayEffect* GameplayEffectCDO = ApplyGameplayEffectInfo.ApplyGameplayEffectClass->GetDefaultObject<UGameplayEffect>();
    checkf(GameplayEffectCDO, TEXT("[%s], Invalid GameplayEffectCDO"), LOG_CALLINFO);

    return ApplyGameplayEffectToSelf(GameplayEffectCDO, ApplyGameplayEffectInfo.Level, MakeEffectContext());
}

void UROPAbilitySystemComponent::OnAbilityInput(const FInputActionValue& InputActionValue, FGameplayTag InputTag, ETriggerEvent InputTrigger)
{
    /* 현재 부여된 Ability List 목록 순회전 LOCK 필수 */
    ABILITYLIST_SCOPE_LOCK();

    /* 현재 부여된 Ability Spec 조회 */
    TArray<FGameplayAbilitySpec>& ActivatableAbilitySpecs = GetActivatableAbilities();
    for (FGameplayAbilitySpec& Spec : ActivatableAbilitySpecs)
    {
        /* Ability에 부여된 Dynamic Tag들 중 InputTag가 지정된 Ability만 입력 처리 */
        if (!Spec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
        {
            continue;
        }

        const UROPGameplayAbility* Ability = Cast<UROPGameplayAbility>(Spec.Ability);
        if (!Ability)
        {
            continue;
        }

        /* AbilitySpec 입력 상태 갱신 */
        if (InputTrigger != ETriggerEvent::None &&
            InputTrigger == Ability->GetInputPressedTrigger())
        {
            if (!Spec.InputPressed)
            {
                AbilitySpecInputPressed(Spec);
            }
        }
        else if (InputTrigger != ETriggerEvent::None &&
            InputTrigger == Ability->GetInputReleasedTrigger())
        {
            if (Spec.InputPressed)
            {
                AbilitySpecInputReleased(Spec);
            }
        }

        // 이미 활성화된 Ability에는 입력 전달
        if (Spec.IsActive())
        {
            NotifyInputToActiveAbility(Spec, InputActionValue, InputTag, InputTrigger);
        }
        else
        {
            // 비활성 Ability는 입력 트리거 검사후 Ability 활성화
            if (InputTrigger != ETriggerEvent::None &&
                Ability->GetActivateInputTrigger() == InputTrigger)
            {
                /* 활성화 트리거가된 Input 태그 정보 Ability에 저장(InstancedPerActor가 지정된 Ability만 저장됨) */
                if (UROPGameplayAbility* AbilityPrimaryInstance = Cast<UROPGameplayAbility>(Spec.GetPrimaryInstance()))
                {
                    AbilityPrimaryInstance->SetLastActivationInputTag(InputTag);
                }

                TryActivateAbility(Spec.Handle);
            }
        }
    }
}

void UROPAbilitySystemComponent::NotifyInputToActiveAbility(FGameplayAbilitySpec& Spec, 
                                                            const FInputActionValue& InputActionValue, 
                                                            const FGameplayTag& InputTag, 
                                                            ETriggerEvent InputTrigger)
{
    if (!Spec.IsActive())
    {
        return;
    }

    // 활성화된 Ability 인스턴스에 입력 이벤트 전달
    const TArray<UGameplayAbility*> AbilityInstances = Spec.GetAbilityInstances();
    for (UGameplayAbility* Instance : AbilityInstances)
    {
        UROPGameplayAbility* Ability = Cast<UROPGameplayAbility>(Instance);
        if (!Ability || !Ability->IsActive())
        {
            continue;
        }

        Ability->OnNotifyAbilityInput(
            InputActionValue,
            InputTag,
            InputTrigger
        );
    }
}