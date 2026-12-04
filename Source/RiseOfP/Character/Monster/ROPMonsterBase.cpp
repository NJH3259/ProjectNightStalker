// Fill out your copyright notice in the Description page of Project Settings.


#include "ROPMonsterBase.h"
#include <AbilitySystem/Component/ROPAbilitySystemComponent.h>
#include <AbilitySystem/Attributes/ROPAttributeSetCommon.h>
#include <AbilitySystem/Attributes/ROPAttributeSetMonster.h>
#include <Data/Abilities/AbilitySet/ROPAbilitySet.h>
#include <GlobalDefines/ROPLogDefines.h>
#include <GlobalDefines/ROPGameplayTags.h>

AROPMonsterBase::AROPMonsterBase(const FObjectInitializer& ObjectInitializer)
    :Super(ObjectInitializer)
{
    //몬스터는 AI가 조종하므로 자기 자신에 AbilitySystemComponent를 만든다.
    //GameplayEffect는 서버에서만 다루고, 태그·큐만 클라이언트로 보내는 Minimal 모드를 쓴다.
    AbilitySystemComponent = CreateDefaultSubobject<UROPAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
    AbilitySystemComponent->SetIsReplicated(true);
    AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

    //AttributeSet은 AbilitySystemComponent의 소유 액터(몬스터)에 서브오브젝트로 만들면 자동으로 등록된다.
    AttributeSetCommon = CreateDefaultSubobject<UROPAttributeSetCommon>(TEXT("AttributeSetCommon"));
    AttributeSetMonster = CreateDefaultSubobject<UROPAttributeSetMonster>(TEXT("AttributeSetMonster"));

    bGrantedInitialAbilitySet = false;
}

#pragma region[Interfaces]
UAbilitySystemComponent* AROPMonsterBase::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent;
}
#pragma endregion

#pragma region[Parent Functions Override]
void AROPMonsterBase::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    //에디터가 아닌 실제 인게임에서만 호출되는 로직 실행
    if (GetWorld() && GetWorld()->IsGameWorld() && AbilitySystemComponent)
    {
        /* Owner = Avatar = 몬스터 자신 */
        AbilitySystemComponent->InitAbilityActorInfo(this, this);

        if (HasAuthority() && !bGrantedInitialAbilitySet)
        {
            GiveInitialAbilitySet();
            bGrantedInitialAbilitySet = true;
        }
    }
}
#pragma endregion

#pragma region[Member Functions]
void AROPMonsterBase::GiveInitialAbilitySet()
{
    if (!IsValid(InitialAbilitySet) || !InitialAbilitySet->IsValid() ||
        !InitialStatData.IsValid() ||
        !IsValid(AbilitySystemComponent))
    {
        return;
    }

    /* 기본 스텟 지정 */
    const FROPMonsterStatData* StatData = InitialStatData.StatDataTableHandle.GetRow<FROPMonsterStatData>(TEXT("InitialAbilitySet"));
    if (!StatData)
    {
        return;
    }

    FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
    Context.AddSourceObject(this);

    FGameplayEffectSpecHandle SpecHandle = 
        AbilitySystemComponent->MakeOutgoingSpec(
            InitialStatData.InitStatGameplayEffect,
            1.f,
            Context);

    if (!SpecHandle.IsValid())
    {
        return;
    }

    SpecHandle.Data->MergeSetByCallerMagnitudes(StatData->StatValues);
    FGameplayEffectSpec* Spec = SpecHandle.Data.Get();
    AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec);
    
    for (const FROPAbilityGrantInfo& AbilityGrantInfo : InitialAbilitySet->GrantAbilities)
    {
        AbilitySystemComponent->GrantAbilityFromInfo(AbilityGrantInfo);
    }

    for (const FROPApplyGameplayEffectInfo& Effect : InitialAbilitySet->GameplayEffects)
    {
        AbilitySystemComponent->ApplyGameplayEffectFromInfo(Effect);
    }
}
#pragma endregion
