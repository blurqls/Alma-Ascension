// Fill out your copyright notice in the Description page of Project Settings.

#include "CodeNeonForge/Public/Tags/CNFGameplayTags.h"

namespace CNFTags
{
    namespace CNFAbilities
    {
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Card_Attack_Single,"Ability.Card.Attack.Single","단일 적 타격 전술 아카나 카드 시전 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Card_Attack_AOE,"Ability.Card.Attack.AOE","적 전체 광역 타격 전술 아카나 카드 시전 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Card_Attack_Vampire,"Ability.Card.Attack.Vampire","피해량 기반 체력 흡혈 전술 카드 시전 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Card_Attack_Finisher,"Ability.Card.Attack.Finisher","체력 저하 대상 처형 필살 카드 시전 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Card_Heal_Single,"Ability.Card.Heal.Single","단일 아군 체력 회복 아카나 카드 시전 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Card_Heal_AOE,"Ability.Card.Heal.AOE","파티 전체 체력 치유 아카나 카드 시전 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Card_Shield_Single,"Ability.Card.Shield.Single","단일 아군 전술 보호막 생성 카드 시전 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Card_Shield_AOE,"Ability.Card.Shield.AOE","파티 전체 보호막 장벽 생성 카드 시전 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Card_Utility_ManaGain,"Ability.Card.Utility.ManaGain","기초 마나 수급 증대 유틸리티 카드 시전 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Card_Utility_Draw,"Ability.Card.Utility.Draw","덱에서 카드를 추가 드로우하는 유틸리티 카드 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Card_Utility_BurstCharge, "Ability.Card.Utility.BurstCharge", "버스트 오버드라이브 게이지 충전 유틸리티 카드 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Burst_Transform,"Ability.Burst.Transform","버스트 게이지 100% 시 패의 카드를 버스트 카드로 교체 변환하는 태그");
    }

    namespace CNFCharacter
    {
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Character_Role_Dealer,"Character.Role.Dealer","공격형 데미지 딜러 영웅 역할군 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Character_Role_Tanker,"Character.Role.Tanker","수호형 방어 탱커 영웅 역할군 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Character_Role_Supporter,"Character.Role.Supporter","지원형 보조 서포터 영웅 역할군 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Character_Role_Boss,"Character.Role.Boss","바벨탑 층별 보스 몬스터 식별 태그");
    }

    namespace CNFData
    {
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Damage, "Data.Damage", "SetByCaller 전술 대미지 전달 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Block, "Data.Block", "SetByCaller 전술 방어도 전달 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_ManaCost, "Data.ManaCost", "SetByCaller 마나 차감 코스트 전달 태그");
    }

    namespace CNFStates
    {
        namespace Core
        {
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_TurnActive,"State.TurnActive","RTA 턴 티커에서 턴 권한을 부여받은 상태 태그 (Out-of-turn 패킷 해킹 방어용)");
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead,"State.Dead","체력 고갈 사망 상태 레이어 태그 (행동 및 카드 시전 차단)");
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Burst_Ready,"State.Burst.Ready","버스트 게이지 100% 충전 완료 상태 태그");
        }

        namespace Status
        {
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Mark, "Status.Mark", "콤보 연계 폭발 전술 표식 태그");
        }

        namespace Buff
        {
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Buff_CR_Accel,"State.Buff.CR.Accel","RTA 행동게이지(CR) 상승 속도 가속 버프 태그");
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Shield_Active,"State.Shield.Active","데미지 흡수 전술 보호막 활성화 버프 태그");
        }

        namespace Debuff
        {
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Debuff_CR_Slow,"State.Debuff.CR.Slow","RTA 행동게이지(CR) 상승 속도 감산 둔화 디버프 태그");
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Taunt_Active,"State.Taunt.Active","도발되어 강제 타겟팅되는 디버프 태그");
        }
    }

    namespace Events
    {
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_TakeDamage,"Event.TakeDamage","피격 및 데미지 수신 시 사출되는 마스터 이벤트 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_BurstGauge_Fill,"Event.BurstGauge.Fill","버스트 게이지 적재 시 사출되는 마스터 이벤트 태그");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Card_Played,"Event.Card.Played","전술 카드 시전 완료 시 사출되는 마스터 이벤트 태그");
    }

    namespace CNFEnchantment
    {
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Venom, "Enchantment.Venom", "카드 독소 인챈트 태그 (공격 시 중독 틱 대미지 3)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Sharp, "Enchantment.Sharp", "카드 날카로움 인챈트 태그 (기본 공격 대미지 +3)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Reflex, "Enchantment.Reflex", "카드 기민 인챈트 태그 (방어도 +3 추가 획득)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Omniscience, "Enchantment.Omniscience", "카드 전지 인챈트 태그 (전투 첫 턴 100% 손패 드로우)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Flex, "Enchantment.Flex", "카드 유연 인챈트 태그 (시전 시 카드 1장 즉시 추가 드로우)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Regrowth, "Enchantment.Regrowth", "카드 재생 인챈트 태그 (시전 시 플레이어 체력 2 회복)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Tempest, "Enchantment.Tempest", "카드 광풍 인챈트 태그 (적 전체 범위 공격으로 전환)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Engraved, "Enchantment.Engraved", "카드 각인 인챈트 태그 (턴 종료 시 손패 유지 Retain)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Lightweight, "Enchantment.Lightweight", "카드 경량 인챈트 태그 (마나 코스트 1 감소)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Vitality, "Enchantment.Vitality", "카드 기혈 인챈트 태그 (다음 공격 대미지 +4)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_SoulAwaken, "Enchantment.SoulAwaken", "카드 영혼각성 인챈트 태그 (적 처치 시 Max HP +2)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Affluence, "Enchantment.Affluence", "카드 부유 인챈트 태그 (시전 시 골드 +10 획득)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_ManaInfuse, "Enchantment.ManaInfuse", "카드 마력주입 인챈트 태그 (시전 시 마나 +1 획득)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Binding, "Enchantment.Binding", "카드 구속 인챈트 태그 (적에게 약화 1턴 부여)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Echo, "Enchantment.Echo", "카드 잔상 인챈트 태그 (복사본 1장 버린 더미 생성)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_OrmaEmber, "Enchantment.OrmaEmber", "카드 오르마의화염 인챈트 태그 (적 전체 화상 5 대미지)");
        UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enchantment_Instinct, "Enchantment.Instinct", "카드 직관 인챈트 태그 (드로우 시 0코스트 자동 시전)");
    }
}



