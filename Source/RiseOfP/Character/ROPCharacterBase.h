// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include <GameFramework/Character.h>
#include <AbilitySystemInterface.h>
#include "ROPCharacterBase.generated.h"

class UROPAttributeSetCommon;
class UMotionWarpingComponent;

UCLASS(Abstract)
class RISEOFP_API AROPCharacterBase : public ACharacter
                                    , public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AROPCharacterBase(const FObjectInitializer& ObjectInitializer);

#pragma region[Interfaces]
protected:
    virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
#pragma endregion

#pragma region[Member Functions]
public:
    /* 모션 워핑 컴포넌트 반환 */
    UFUNCTION(BlueprintPure, Category = "MotionWarping")
    UMotionWarpingComponent* GetMotionWarpingComponent() const;

    /* 현재 체력 / 최대 체력. 공통 AttributeSet이 없으면 0 */
    UFUNCTION(BlueprintPure, Category = "Attributes")
    float GetHealth() const;

    UFUNCTION(BlueprintPure, Category = "Attributes")
    float GetMaxHealth() const;

public:
    /*
     * 공통 AttributeSet. AttributeSet은 AbilitySystemComponent의 소유 액터에 있으므로
     * (플레이어 = PlayerState, 몬스터 = 자기 자신) AbilitySystemComponent를 거쳐 찾는다.
     * AbilitySystemComponent가 없으면(NPC, PlayerState 연결 전) nullptr.
     */
    const UROPAttributeSetCommon* GetCommonAttributeSet() const;
#pragma endregion

private:
    /* 모션워핑 컴포넌트 */
    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UMotionWarpingComponent> MotionWarpingComponent;
};
