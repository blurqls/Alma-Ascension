// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_GenericPower.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Character/CNF_CharacterBase.h"
#include "CodeNeonForge.h"

UCNF_Ability_GenericPower::UCNF_Ability_GenericPower()
{
	CurrentCardData.bExhaust = true;
}

void UCNF_Ability_GenericPower::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	PlayCardCastMontage();

	ACNF_CharacterBase* AvatarChar = GetCasterCharacter();
	if (AvatarChar)
	{
		PlayCardEffects(AvatarChar->GetActorLocation());
	}

	UAbilitySystemComponent* ASC = GetCasterASC();

	// 1. 턴 지속형 파워 버프인 경우 (TurnBuffEffect != None) -> 캐릭터의 ActiveTurnBuffs에 등록
	if (CurrentCardData.TurnBuffEffect != ECNF_TurnBuffEffect::None && AvatarChar)
	{
		const float PowerValue = (CurrentCardData.TurnBuffValue > 0.0f) ? CurrentCardData.TurnBuffValue : CurrentCardData.BaseDamage;
		AvatarChar->AddTurnBuff(CurrentCardData.TurnBuffEffect, PowerValue, CurrentCardData.CardID);
		UE_LOG(LogCNF, Log, TEXT("[GenericPower] 턴 지속 파워 등록: EffectType=%d, Value=%.1f, CardID=%s"),
			(int32)CurrentCardData.TurnBuffEffect, PowerValue, *CurrentCardData.CardID.ToString());
	}
	// 2. 즉시 발동형 파워인 경우 (예: 발화 등) -> 즉시 영구 힘 가산
	else if (ASC)
	{
		const float BuffVal = (CurrentCardData.BaseDamage > 0.0f) ? CurrentCardData.BaseDamage : CurrentCardData.TurnBuffValue;
		if (BuffVal > 0.0f)
		{
			const float CurrentStrength = ASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), CurrentStrength + BuffVal);
			UE_LOG(LogCNF, Log, TEXT("[GenericPower] 즉시 파워 발동: 영구 힘 +%.1f (현재 총 힘: %.1f)"),
				BuffVal, CurrentStrength + BuffVal);
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

