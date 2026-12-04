// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include <AbilitySystem/Abilities/ROPGameplayAbility.h>
#include <Character/Defines/ROPCharacterEnums.h>
#include "ROPGA_Sprint.generated.h"

/**
 * Sprint Ability
 */
UCLASS()
class RISEOFP_API UROPGA_Sprint : public UROPGameplayAbility
{
	GENERATED_BODY()
	
public:
    UROPGA_Sprint();

public:
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
    virtual void OnNotifyAbilityInput(
        const FInputActionValue& InputActionValue,
        const FGameplayTag& InputTag,
        ETriggerEvent InputTrigger
    ) override;

private:
    /* 질주 입력 시작 (조작 중인 클라이언트 전용. 입력 의도만 이동 컴포넌트에 전달) */
    bool StartSprintMove();

    /* 질주 입력 종료 (조작 중인 클라이언트 전용) */
    bool StopSprintMove();

    /* 이동 컴포넌트의 실제 이동 상태 변경 이벤트 수신 시작 (Authority 전용) */
    void BindActiveMovementState();

    /* 이동 컴포넌트의 실제 이동 상태 변경 이벤트 수신 해제 및 Stamina 감소 Effect 제거 (Authority 전용) */
    void UnbindActiveMovementState();

    /* 실제 질주 여부에 따라 Stamina 감소 Effect 적용/제거 (Authority 전용) */
    void UpdateSprintDrainEffect(bool bActuallySprinting);

private:
    /* 이동 컴포넌트로부터 실제 활성화된 이동 상태변경에 대한 이벤트 콜백 */
    void OnActiveMovementStateChanged(EROPMovementStateFlags OldMovementStateFlags, EROPMovementStateFlags NewMovementStateFlags);

private:
    /* Stamina 감소 Effect (실제로 질주 이동 중일 때만 서버에서 적용) */
    UPROPERTY(EditDefaultsOnly, Category = "Sprint")
    TSubclassOf<UGameplayEffect> SprintDrainEffectClass;

    /* 이동 컴포넌트 이벤트 바인딩 핸들 */
    FDelegateHandle ActiveMovementStateChangedHandle;

    /* 현재 적용 중인 Stamina 감소 Effect 핸들 */
    FActiveGameplayEffectHandle SprintDrainEffectHandle;
};
