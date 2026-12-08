// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include <Character/ROPCharacterBase.h>
#include <GenericTeamAgentInterface.h>
#include "ROPPlayerCharacter.generated.h"

/* 전방 선언 */
class USpringArmComponent;
class UCameraComponent;
class UAbilitySystemComponent;

/**
 * 캐릭터 - 플레이어 베이스 클래스
 */
UCLASS(Abstract)
class RISEOFP_API AROPPlayerCharacter : public AROPCharacterBase, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
    AROPPlayerCharacter(const FObjectInitializer& ObjectInitializer);

#pragma region[Interfaces]
private:
    virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
#pragma endregion

#pragma region[Parent Functions Override]
private:
    /* Pawn과 연동되는 PlayerState가 변경될때 호출, 여기서 AbilitySystem 초기화 */
    virtual void OnPlayerStateChanged(APlayerState* NewPlayerState, APlayerState* OldPlayerState) override;
#pragma endregion

#pragma region[Member Functions]
protected:
    UFUNCTION(BlueprintNativeEvent)
    void OnSetPlayerState();

    UFUNCTION(BlueprintNativeEvent)
    void OnResetPlayerState();
#pragma endregion

private:
    TWeakObjectPtr<UAbilitySystemComponent> CachedAbilitySystemComponent;
	
private:
    /* 카메라 컴포넌트 조작 SpringArm*/
    UPROPERTY(VisibleAnywhere, Category = Camera)
    TObjectPtr<USpringArmComponent> CameraBoom;

    /* 캐릭터에 붙은 카메라 컴포넌트 */
    UPROPERTY(VisibleAnywhere, Category = Camera)
    TObjectPtr<UCameraComponent> FollowCamera;
};
