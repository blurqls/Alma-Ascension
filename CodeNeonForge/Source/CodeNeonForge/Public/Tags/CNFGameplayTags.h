#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

/**
 * CodeNeonForge 네이티브 게임플레이 태그 매니저 (Modern UE5 Native GameplayTags)
 * CodeNeonForge 고유 카드 배틀 시스템 태그를 중첩 네임스페이스 및 UE_DECLARE_GAMEPLAY_TAG_EXTERN 체계로 변환한 아키텍처입니다.
 */

namespace CNFTags
{
    namespace CNFAbilities
    {
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Card_Attack_Single);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Card_Attack_AOE);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Card_Attack_Vampire);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Card_Attack_Finisher);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Card_Heal_Single);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Card_Heal_AOE);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Card_Shield_Single);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Card_Shield_AOE);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Card_Utility_ManaGain);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Card_Utility_Draw);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Card_Utility_BurstCharge);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Burst_Transform);
    }

    namespace CNFCharacter
    {
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Character_Role_Dealer);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Character_Role_Tanker);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Character_Role_Supporter);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Character_Role_Boss);
    }

    namespace CNFData
    {
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Damage);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Block);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_ManaCost);
    }

    namespace CNFStates
    {
        namespace Core
        {
            CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_TurnActive);
            CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
            CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Burst_Ready);
        }

        namespace Status
        {
            CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Mark);
        }

        namespace Buff
        {
            CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Buff_CR_Accel);
            CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Shield_Active);
        }

        namespace Debuff
        {
            CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Debuff_CR_Slow);
            CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Taunt_Active);
        }
    }

    namespace Events
    {
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_TakeDamage);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_BurstGauge_Fill);
        CODENEONFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Card_Played);
    }
}

