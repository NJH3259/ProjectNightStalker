// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NativeGameplayTags.h"

namespace ROPGameplayTags
{
#pragma region [Input Tags]
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input);

    /* Native 입력들(이동, 컨트롤러(카메라) 회전 등) */
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Native);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Native_Move);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Native_Look);

    /* Ability 입력들 */
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Ability);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Ability_Sprint);
#pragma endregion

#pragma region [Ability]
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Sprint);
#pragma endregion

#pragma region [State]
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Sprint);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Sprint_InputPress);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Sprint_Block);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Sprint_Block_Exhausted);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Sprint_Block_Action);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Sprint_Sprinting);
#pragma endregion

#pragma region [Data]
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Common);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Common_Health);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Common_AttackPower);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Common_Defense);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Player);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Player_Stamina);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Player_Fable);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Monster);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Stat_Monster_GroggyGauge);
#pragma endregion

#pragma region [Event]
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Character);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Character_Stamina);
    RISEOFP_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Character_Stamina_Exhausted);
#pragma endregion
}