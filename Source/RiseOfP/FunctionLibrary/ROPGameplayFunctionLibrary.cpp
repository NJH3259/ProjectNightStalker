// Fill out your copyright notice in the Description page of Project Settings.


#include "ROPGameplayFunctionLibrary.h"
#include <Character/ROPCharacterBase.h>
#include <Character/Components/ROPCharacterMovementComponent.h>
#include <GameFramework/PlayerState.h>

UROPCharacterMovementComponent* UROPGameplayFunctionLibrary::GetCharacterMovementComponent(const AActor* Actor)
{
    if (!Actor)
    {
        return nullptr;
    }

    // Character/Pawn을 전달한 경우
    if (const AROPCharacterBase* BaseCharacter = Cast<AROPCharacterBase>(Actor))
    {
        return BaseCharacter->GetCharacterMovement<UROPCharacterMovementComponent>();
    }

    // Controller를 전달한 경우
    if (const AController* Controller = Cast<AController>(Actor))
    {
        if (const AROPCharacterBase* BaseCharacter = Controller->GetPawn<AROPCharacterBase>())
        {
            return BaseCharacter->GetCharacterMovement<UROPCharacterMovementComponent>();
        }
    }

    // PlayerState를 전달한 경우
    if (const APlayerState* PlayerState = Cast<APlayerState>(Actor))
    {
        if (const AROPCharacterBase* BaseCharacter = PlayerState->GetPawn<AROPCharacterBase>())
        {
            return BaseCharacter->GetCharacterMovement<UROPCharacterMovementComponent>();
        }
    }

    return nullptr;
}

UMotionWarpingComponent* UROPGameplayFunctionLibrary::GetMotionWarpingComponent(const AActor* Actor)
{
    if (!Actor)
    {
        return nullptr;
    }

    // Character/Pawn을 전달한 경우
    if (const AROPCharacterBase* BaseCharacter = Cast<AROPCharacterBase>(Actor))
    {
        return BaseCharacter->GetMotionWarpingComponent();
    }

    // Controller를 전달한 경우
    if (const AController* Controller = Cast<AController>(Actor))
    {
        if (const AROPCharacterBase* BaseCharacter = Controller->GetPawn<AROPCharacterBase>())
        {
            return BaseCharacter->GetMotionWarpingComponent();
        }
    }

    // PlayerState를 전달한 경우
    if (const APlayerState* PlayerState = Cast<APlayerState>(Actor))
    {
        if (const AROPCharacterBase* BaseCharacter = PlayerState->GetPawn<AROPCharacterBase>())
        {
            return BaseCharacter->GetMotionWarpingComponent();
        }
    }

    return nullptr;
}
