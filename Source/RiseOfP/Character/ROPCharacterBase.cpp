// Fill out your copyright notice in the Description page of Project Settings.


#include "ROPCharacterBase.h"
#include <Character/Components/ROPCharacterMovementComponent.h>
#include <AbilitySystemComponent.h>
#include <AbilitySystem/Attributes/ROPAttributeSetCommon.h>
#include <MotionWarpingComponent.h>

AROPCharacterBase::AROPCharacterBase(const FObjectInitializer& ObjectInitializer)
    :Super(ObjectInitializer.SetDefaultSubobjectClass<UROPCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
    MotionWarpingComponent = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarpingComponent"));
    checkf(MotionWarpingComponent, TEXT("Invalid MotionWarpingComponent"));

	PrimaryActorTick.bCanEverTick = false;
}

#pragma region[Interfaces]
UAbilitySystemComponent* AROPCharacterBase::GetAbilitySystemComponent() const
{
    return nullptr;
}
#pragma endregion

#pragma region[Member Functions]
UMotionWarpingComponent* AROPCharacterBase::GetMotionWarpingComponent() const
{
    return MotionWarpingComponent;
}

float AROPCharacterBase::GetHealth() const
{
    const UROPAttributeSetCommon* Common = GetCommonAttributeSet();
    return Common ? Common->GetHealth() : 0.f;
}

float AROPCharacterBase::GetMaxHealth() const
{
    const UROPAttributeSetCommon* Common = GetCommonAttributeSet();
    return Common ? Common->GetMaxHealth() : 0.f;
}

const UROPAttributeSetCommon* AROPCharacterBase::GetCommonAttributeSet() const
{
    const UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    return ASC ? ASC->GetSet<UROPAttributeSetCommon>() : nullptr;
}
#pragma endregion
