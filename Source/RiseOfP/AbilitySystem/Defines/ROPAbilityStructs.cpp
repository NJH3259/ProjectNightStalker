#include "ROPAbilityStructs.h"
#include <AbilitySystem/Abilities/ROPGameplayAbility.h>
#include <GameplayEffect.h>

bool FROPAbilityGrantInfo::IsValid() const
{
    return AbilityClass != nullptr;
}

bool FROPApplyGameplayEffectInfo::IsValid() const
{
    return ApplyGameplayEffectClass != nullptr;
}