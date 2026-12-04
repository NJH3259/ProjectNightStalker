// Fill out your copyright notice in the Description page of Project Settings.


#include "ROPGA_Sprint.h"
#include <GlobalDefines/ROPGameplayTags.h>
#include <FunctionLibrary/ROPGameplayFunctionLibrary.h>
#include <Character/Components/ROPCharacterMovementComponent.h>
#include <GlobalDefines/ROPLogDefines.h>
#include <AbilitySystemComponent.h>

UROPGA_Sprint::UROPGA_Sprint()
{
    /* Ability 활성화 입력 트리거 지정 */
    SetActivateInputTrigger(ETriggerEvent::Triggered);

    /* 어빌리티 식별 태그 */
    SetAssetTags(FGameplayTagContainer(ROPGameplayTags::Ability_Sprint));

    /* 질주 입력 누르는동안 부여되는 상태 태그*/
    ActivationOwnedTags.AddTag(ROPGameplayTags::State_Sprint_InputPress);

    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void UROPGA_Sprint::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!IsActive())
    {
        return;
    }

    if (IsLocallyControlled())
    {
        /* 조작 중인 쪽에서 질주 입력 의도를 MovementComponent에 전달. 실제 질주 여부는 MovementComponent가 결정 */
        if (!StartSprintMove())
        {
            CancelAbility(Handle, ActorInfo, ActivationInfo, true);
            return;
        }
    }

    if (HasAuthority(&ActivationInfo))
    {
        /* 서버는 실제 질주 이동 여부를 수신받아 Stamina 감소 Effect를 관리 */
        BindActiveMovementState();
    }
}

void UROPGA_Sprint::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    if (IsEndAbilityValid(Handle, ActorInfo))
    {
        if (IsLocallyControlled())
        {
            /* 어빌리티 종료시 질주 입력 해제 */
            StopSprintMove();
        }

        if (HasAuthority(&ActivationInfo))
        {
            /* 서버는 이벤트 수신 해제 및 Stamina 감소 Effect 제거 */
            UnbindActiveMovementState();
        }
    }

    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UROPGA_Sprint::OnNotifyAbilityInput(const FInputActionValue& InputActionValue, const FGameplayTag& InputTag, ETriggerEvent InputTrigger)
{
    Super::OnNotifyAbilityInput(InputActionValue, InputTag, InputTrigger);

    /* Sprint 입력 키가 떼어지면 EndAbility 호출 */
    if (ETriggerEvent::Completed == InputTrigger)
    {
        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
    }
}

bool UROPGA_Sprint::StartSprintMove()
{
    AActor* AvatarActor = GetActorInfo().AvatarActor.Get();
    if (!IsValid(AvatarActor))
    {
        return false;
    }

    UROPCharacterMovementComponent* CharacterMovementComponent = UROPGameplayFunctionLibrary::GetCharacterMovementComponent(AvatarActor);
    checkf(CharacterMovementComponent, TEXT("[%s], Invalid CharacterMovementComponent"), LOG_CALLINFO);

    CharacterMovementComponent->StartSprint();

    return true;
}

bool UROPGA_Sprint::StopSprintMove()
{
    AActor* AvatarActor = GetActorInfo().AvatarActor.Get();
    if (!IsValid(AvatarActor))
    {
        return false;
    }

    UROPCharacterMovementComponent* CharacterMovementComponent = UROPGameplayFunctionLibrary::GetCharacterMovementComponent(AvatarActor);
    checkf(CharacterMovementComponent, TEXT("[%s], Invalid CharacterMovementComponent"), LOG_CALLINFO);

    CharacterMovementComponent->StopSprint();

    return true;
}

void UROPGA_Sprint::BindActiveMovementState()
{
    AActor* AvatarActor = GetActorInfo().AvatarActor.Get();
    UROPCharacterMovementComponent* CharacterMovementComponent = IsValid(AvatarActor) ? UROPGameplayFunctionLibrary::GetCharacterMovementComponent(AvatarActor) : nullptr;
    if (!CharacterMovementComponent || ActiveMovementStateChangedHandle.IsValid())
    {
        return;
    }

    ActiveMovementStateChangedHandle = CharacterMovementComponent->OnActiveMovementStateChanged.AddUObject(this, &UROPGA_Sprint::OnActiveMovementStateChanged);

    /* 이동 패킷이 어빌리티 활성화보다 먼저 도착해 이미 질주 이동 중일 수 있으므로 현재 상태를 한 번 반영한다 */
    UpdateSprintDrainEffect(EnumHasAnyFlags(CharacterMovementComponent->GetActiveMovementStateFlags(), EROPMovementStateFlags::Sprint));
}

void UROPGA_Sprint::UnbindActiveMovementState()
{
    if (ActiveMovementStateChangedHandle.IsValid())
    {
        AActor* AvatarActor = GetActorInfo().AvatarActor.Get();
        if (UROPCharacterMovementComponent* CharacterMovementComponent = IsValid(AvatarActor) ? UROPGameplayFunctionLibrary::GetCharacterMovementComponent(AvatarActor) : nullptr)
        {
            CharacterMovementComponent->OnActiveMovementStateChanged.Remove(ActiveMovementStateChangedHandle);
        }

        ActiveMovementStateChangedHandle.Reset();
    }

    UpdateSprintDrainEffect(false);
}

void UROPGA_Sprint::UpdateSprintDrainEffect(bool bActuallySprinting)
{
    UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
    if (!ASC)
    {
        return;
    }

    if (bActuallySprinting)
    {
        /* 이미 적용 중이거나 Effect가 지정되지 않았으면 무시 */
        if (SprintDrainEffectHandle.IsValid() || !SprintDrainEffectClass)
        {
            return;
        }

        const FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(SprintDrainEffectClass, GetAbilityLevel());
        if (SpecHandle.IsValid())
        {
            SprintDrainEffectHandle = ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
        }
    }
    else if (SprintDrainEffectHandle.IsValid())
    {
        ASC->RemoveActiveGameplayEffect(SprintDrainEffectHandle);
        SprintDrainEffectHandle.Invalidate();
    }
}

void UROPGA_Sprint::OnActiveMovementStateChanged(EROPMovementStateFlags OldMovementStateFlags, EROPMovementStateFlags NewMovementStateFlags)
{
    const bool bWasSprinting = EnumHasAnyFlags(OldMovementStateFlags, EROPMovementStateFlags::Sprint);
    const bool bIsSprinting = EnumHasAnyFlags(NewMovementStateFlags, EROPMovementStateFlags::Sprint);
    if (bWasSprinting != bIsSprinting)
    {
        UpdateSprintDrainEffect(bIsSprinting);
    }
}
