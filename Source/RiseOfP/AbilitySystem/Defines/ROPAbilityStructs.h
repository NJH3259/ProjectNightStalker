// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <GameplayTagContainer.h>
#include "ROPAbilityStructs.generated.h"

class UROPGameplayAbility;
class UGameplayEffect;

USTRUCT(BlueprintType)
struct FROPAbilityGrantInfo
{
    GENERATED_BODY()

public:
    /* Ability가 부여될때 그 Ability에 추가할 DynamicTag */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    FGameplayTagContainer DynamicAbilityTags;

    /* 부여될 Ability Class */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    TSubclassOf<UROPGameplayAbility> AbilityClass;

    /* 부여될 Ability Level */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    int32 GrantAbilityLevel = 1;

public:
    bool IsValid() const;
};


USTRUCT(BlueprintType)
struct FROPApplyGameplayEffectInfo
{
    GENERATED_BODY()

public:
    /* 적용할 GameplayEffect Class */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    TSubclassOf<UGameplayEffect> ApplyGameplayEffectClass;

    /* 적용할 GameplayEffect Level */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    float Level = 1.f;

public:
    bool IsValid() const;
};
