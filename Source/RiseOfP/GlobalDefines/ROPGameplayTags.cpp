#include "ROPGameplayTags.h"

namespace ROPGameplayTags
{
    //입력 Tag들 정의
#pragma region [Input Tags]
    UE_DEFINE_GAMEPLAY_TAG(Input, "Input");

    /* Native 입력들(이동, 컨트롤러(카메라) 회전 등) */
    UE_DEFINE_GAMEPLAY_TAG(Input_Native, "Input.Native");
    UE_DEFINE_GAMEPLAY_TAG(Input_Native_Move, "Input.Native.Move");
    UE_DEFINE_GAMEPLAY_TAG(Input_Native_Look, "Input.Native.Look");

    /* Ability 입력들 */
    UE_DEFINE_GAMEPLAY_TAG(Input_Ability, "Input.Ability");
    UE_DEFINE_GAMEPLAY_TAG(Input_Ability_Sprint, "Input.Ability.Sprint");
#pragma endregion

#pragma region [Ability]
    UE_DEFINE_GAMEPLAY_TAG(Ability, "Ability");
    UE_DEFINE_GAMEPLAY_TAG(Ability_Sprint, "Ability.Sprint");
#pragma endregion

#pragma region [State]
    UE_DEFINE_GAMEPLAY_TAG(State, "State");
    UE_DEFINE_GAMEPLAY_TAG(State_Sprint, "State.Sprint");
    UE_DEFINE_GAMEPLAY_TAG(State_Sprint_InputPress, "State.Sprint.InputPress");
    UE_DEFINE_GAMEPLAY_TAG(State_Sprint_Block, "State.Sprint.Block");
    UE_DEFINE_GAMEPLAY_TAG(State_Sprint_Block_Exhausted, "State.Sprint.Block.Exhausted");
    UE_DEFINE_GAMEPLAY_TAG(State_Sprint_Block_Action, "State.Sprint.Block.Action");
    UE_DEFINE_GAMEPLAY_TAG(State_Sprint_Sprinting, "State.Sprint.Sprinting");
#pragma endregion

#pragma region [Data]
    UE_DEFINE_GAMEPLAY_TAG(Data, "Data");
    UE_DEFINE_GAMEPLAY_TAG(Data_Stat, "Data.Stat");
    UE_DEFINE_GAMEPLAY_TAG(Data_Stat_Common, "Data.Stat.Common");
    UE_DEFINE_GAMEPLAY_TAG(Data_Stat_Common_Health, "Data.Stat.Common.Health");
    UE_DEFINE_GAMEPLAY_TAG(Data_Stat_Common_AttackPower, "Data.Stat.Common.AttackPower");
    UE_DEFINE_GAMEPLAY_TAG(Data_Stat_Common_Defense, "Data.Stat.Common.Defense");
    UE_DEFINE_GAMEPLAY_TAG(Data_Stat_Player, "Data.Stat.Player");
    UE_DEFINE_GAMEPLAY_TAG(Data_Stat_Player_Stamina, "Data.Stat.Player.Stamina");
    UE_DEFINE_GAMEPLAY_TAG(Data_Stat_Player_Fable, "Data.Stat.Player.Fable");
    UE_DEFINE_GAMEPLAY_TAG(Data_Stat_Monster, "Data.Stat.Monster");
    UE_DEFINE_GAMEPLAY_TAG(Data_Stat_Monster_GroggyGauge, "Data.Stat.Monster.GroggyGauge");
#pragma endregion

#pragma region [Event]
    UE_DEFINE_GAMEPLAY_TAG(Event, "Event");
    UE_DEFINE_GAMEPLAY_TAG(Event_Character, "Event.Character");
    UE_DEFINE_GAMEPLAY_TAG(Event_Character_Stamina, "Event.Character.Stamina");
    UE_DEFINE_GAMEPLAY_TAG(Event_Character_Stamina_Exhausted, "Event.Character.Stamina.Exhausted");
#pragma endregion
}