// Fill out your copyright notice in the Description page of Project Settings.


#include "ROPMonsterBase.h"
#include <GameFramework/CharacterMovementComponent.h>
#include <AbilitySystem/Component/ROPAbilitySystemComponent.h>
#include <AbilitySystem/Attributes/ROPAttributeSetCommon.h>
#include <AbilitySystem/Attributes/ROPAttributeSetMonster.h>
#include <Data/Abilities/AbilitySet/ROPAbilitySet.h>
#include <GlobalDefines/ROPLogDefines.h>
#include <GlobalDefines/ROPGameplayTags.h>
#include <Character/Monster/AIController/ROPAIController.h>
#include <Character/Components/ROPMoveMontageComponent.h>
#include <Character/Components/ROPMonsterSkillComponent.h>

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

    /* 이동 몽타주는 복제되는 컴포넌트로 재생한다 (ACharacter::PlayAnimMontage는 복제되지 않음) */
    MoveMontageComponent = CreateDefaultSubobject<UROPMoveMontageComponent>(TEXT("MoveMontageComponent"));

    /* 스킬 쿨타임 (서버) */
    MonsterSkillComponent = CreateDefaultSubobject<UROPMonsterSkillComponent>(TEXT("MonsterSkillComponent"));

    /* 컨트롤러 Yaw Rotaiton Off */
    bUseControllerRotationYaw = false;

    UCharacterMovementComponent* MovementComp = GetCharacterMovement();
    checkf(MovementComp, TEXT("[%s]Invalid MovementComp"), LOG_CALLINFO);

    /* 이동방향으로 회전 off */
    MovementComp->bOrientRotationToMovement = false;
    
    /* 몸을 컨트롤러가 바라보는 방향으로 돌림 */
    MovementComp->bUseControllerDesiredRotation = true;

    /* 루트모션 몽타주 재생 중에도 위 두 회전을 허용함 */
    MovementComp->bAllowPhysicsRotationDuringAnimRootMotion = true;

    /* 배치되거나 스폰되면 ROPAIController가 빙의해 BehaviorTree를 실행한다 */
    AIControllerClass = AROPAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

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
UROPMoveMontageComponent* AROPMonsterBase::GetMoveMontageComponent() const
{
    return MoveMontageComponent;
}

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
