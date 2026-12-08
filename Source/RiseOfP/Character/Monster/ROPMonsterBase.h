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
class UBehaviorTree;
class UROPMoveMontageComponent;
class UROPMonsterSkillComponent;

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

#pragma region[AI]
public:
    /* 이 몬스터가 실행할 Behavior Tree (블랙보드는 트리 에셋에 지정된 것을 사용) */
    UFUNCTION(BlueprintPure, Category = "AI")
    UBehaviorTree* GetBehaviorTree() const { return BehaviorTree; }
#pragma endregion

#pragma region[Member Functions]
public:
    /* 이동 몽타주 컴포넌트 반환 */
    UFUNCTION(BlueprintPure, Category = "Character|Component|MoveMontage")
    UROPMoveMontageComponent* GetMoveMontageComponent() const;

    /* 스킬 쿨타임 컴포넌트 반환 */
    UFUNCTION(BlueprintPure, Category = "Character|Component|MonsterSkill")
    UROPMonsterSkillComponent* GetMonsterSkillComponent() const { return MonsterSkillComponent; }
    
private:
    /* 초기 Ability 부여 및 GameplayEffect 적용 (서버) */
    void GiveInitialAbilitySet();
#pragma endregion

private:
    /* 초기 Ability 및 GameplayEffect 적용 여부 */
    uint8 bGrantedInitialAbilitySet : 1;

private:
    /* 이 몬스터가 실행할 Behavior Tree. 배치된 인스턴스에서 바꿀 수 있다. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI", meta = (AllowPrivateAccess))
    TObjectPtr<UBehaviorTree> BehaviorTree;

    /* 몬스터의 기본 스탯 초기화 정보 */
    UPROPERTY(EditDefaultsOnly, Category = "AbilitySystem", meta = (AllowPrivateAccess))
    FROPMonsterStatInitializeData InitialStatData;

private:
    /* 이동 몽타주 재생·복제 (BT 이동 태스크가 사용) */
    UPROPERTY(VisibleAnywhere, Category = "Character|Component|MoveMontage")
    TObjectPtr<UROPMoveMontageComponent> MoveMontageComponent;

    /* 스킬 쿨타임 (BT Use Skill 노드와 몬스터 콤보 어빌리티가 사용, 서버) */
    UPROPERTY(VisibleAnywhere, Category = "Character|Component|MonsterSkill")
    TObjectPtr<UROPMonsterSkillComponent> MonsterSkillComponent;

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
