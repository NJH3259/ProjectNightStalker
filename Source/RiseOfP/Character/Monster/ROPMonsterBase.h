// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include <Character/ROPCharacterBase.h>
#include <Data/Stat/ROPMonsterStatData.h>
#include "ROPMonsterBase.generated.h"

class UROPAbilitySystemComponent;
class UROPAbilitySet;
class UROPAttributeSetCommon;
class UROPAttributeSetMonster;

/**
 * 캐릭터 - 몬스터 베이스 클래스
 *
 * 몬스터는 PlayerState가 없으므로 AbilitySystemComponent와 AttributeSet을 자기 자신이 가진다
 * (Owner = Avatar = 몬스터).
 */
UCLASS(Abstract)
class RISEOFP_API AROPMonsterBase : public AROPCharacterBase
{
	GENERATED_BODY()

public:
    AROPMonsterBase(const FObjectInitializer& ObjectInitializer);

#pragma region[Interfaces]
protected:
    virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
#pragma endregion

#pragma region[Parent Functions Override]
protected:
    virtual void PostInitializeComponents() override;
#pragma endregion

#pragma region[Member Functions]
private:
    /* 초기 Ability 부여 및 GameplayEffect 적용 (서버) */
    void GiveInitialAbilitySet();
#pragma endregion

private:
    /* 초기 Ability 및 GameplayEffect 적용 여부 */
    uint8 bGrantedInitialAbilitySet : 1;

private:
    /* 몬스터의 기본 스탯 초기화 정보 */
    UPROPERTY(EditDefaultsOnly, Category = "AbilitySystem", meta = (AllowPrivateAccess))
    FROPMonsterStatInitializeData InitialStatData;

    /* 기본 부여할 Ability 및 GameplayEffect Set */
    UPROPERTY(EditDefaultsOnly, Category = "AbilitySystem", meta = (AllowPrivateAccess))
    TObjectPtr<UROPAbilitySet> InitialAbilitySet;

    /* Ability System Component */
    UPROPERTY(VisibleAnywhere, Category = "AbilitySystem")
    TObjectPtr<UROPAbilitySystemComponent> AbilitySystemComponent;

    /* 공통 Attribute (체력, 공격력, 방어력) */
    UPROPERTY(VisibleAnywhere, Category = "AbilitySystem")
    TObjectPtr<UROPAttributeSetCommon> AttributeSetCommon;

    /* 몬스터 전용 Attribute (그로기 게이지) */
    UPROPERTY(VisibleAnywhere, Category = "AbilitySystem")
    TObjectPtr<UROPAttributeSetMonster> AttributeSetMonster;
};
