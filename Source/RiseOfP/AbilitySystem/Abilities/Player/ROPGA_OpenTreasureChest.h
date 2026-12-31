// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include "ROPGA_InteractBase.h"
#include "ROPGA_OpenTreasureChest.generated.h"

/**
 * 보물 상자 열기 Ability
 *
 * 상자(AROPTreasureChest)가 돌려주는 Event.Interact.TreasureChest로 발동한다.
 *  1. 서버 : 상자를 선점한다. 실패하면 취소한다 (먼저 누른 한 명만 연다)
 *  2. 여는 몽타주 재생 (액션 그룹 동작 OpenActionName)
 *  3. 서버 : 몽타주의 Event.Ability.TreasureChest.Open 노티파이에서 상자를 연다.
 *     노티파이가 없으면 취소가 아닌 종료 시점에 연다
 * 열기 전에 끊기면 선점을 풀어 다시 열 수 있게 한다
 */
UCLASS()
class RISEOFP_API UROPGA_OpenTreasureChest : public UROPGA_InteractBase
{
    GENERATED_BODY()

public:
    UROPGA_OpenTreasureChest();

    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
    virtual void OnInteract(AActor* Target, const FGameplayEventData& EventData) override;

private:
    /* 서버 : 몽타주에서 뚜껑이 열리는 시점 */
    UFUNCTION()
    void OnChestOpenEvent(FGameplayEventData Payload);

    UFUNCTION()
    void OnOpenMontageFinished();

    UFUNCTION()
    void OnOpenMontageInterrupted();

    /* 서버 : 대상을 다시 검사하고 상자를 연다. 이미 열었으면 무시 */
    void OpenChest();

private:
    /* 여는 몽타주의 동작 이름. 없으면 몽타주 없이 바로 연다 */
    UPROPERTY(EditDefaultsOnly, Category = "TreasureChest")
    FName OpenActionName = TEXT("Interaction_Chest");

    /* 서버 전용 : 이번 발동에서 이미 열었는지 */
    bool bChestOpened = false;
};