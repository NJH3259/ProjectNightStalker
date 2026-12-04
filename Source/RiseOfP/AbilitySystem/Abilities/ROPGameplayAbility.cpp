// Fill out your copyright notice in the Description page of Project Settings.


#include "ROPGameplayAbility.h"
#include <AbilitySystemComponent.h>

UROPGameplayAbility::UROPGameplayAbility()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UROPGameplayAbility::OnNotifyAbilityInput(const FInputActionValue& InputActionValue, const FGameplayTag& InputTag, ETriggerEvent InputTrigger)
{

}

void UROPGameplayAbility::SetLastActivationInputTag(const FGameplayTag& InputTag)
{
    LastActivationInputTag = InputTag;
}

void UROPGameplayAbility::SetActivateInputTrigger(ETriggerEvent InputTrigger)
{
    ActivateInputTrigger = InputTrigger;
}

void UROPGameplayAbility::SetPressedInputTrigger(ETriggerEvent InputTrigger)
{
    InputPressedTrigger = InputTrigger;
}

void UROPGameplayAbility::SetReleasedInputTrigger(ETriggerEvent InputTrigger)
{
    InputReleasedTrigger = InputTrigger;
}

bool UROPGameplayAbility::HasMatchingGameplayTag(const FGameplayTag& Tag) const
{
    const UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();

    return ASC && ASC->HasMatchingGameplayTag(Tag);
}
