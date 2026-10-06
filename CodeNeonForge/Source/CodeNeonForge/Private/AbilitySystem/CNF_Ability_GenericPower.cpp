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
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	CurrentCardData.bExhaust = true;

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	ACNF_CharacterBase* AvatarChar = GetCasterCharacter();
	if (AvatarChar)
	{
		PlayCardEffects(AvatarChar->GetActorLocation());
	}

	FName BaseCardID;
	bool bIsUpgraded = false;
	FCNF_CardDataRow::ParseCardID(CurrentCardData.CardID, BaseCardID, bIsUpgraded);

	UAbilitySystemComponent* ASC = GetCasterASC();
	float BuffVal = CurrentCardData.GetEffectiveTurnBuffValue(bIsUpgraded);
	if (BuffVal <= 0.0f)
	{
		BuffVal = (CurrentCardData.BaseDamage > 0.0f)
			? CurrentCardData.GetEffectiveDamage(bIsUpgraded)
			: CurrentCardData.GetEffectiveBlock(bIsUpgraded);
	}

	switch (CurrentCardData.TurnBuffEffect)
	{
	case ECNF_TurnBuffEffect::ImmediateStrength:
	{
		if (ASC && AvatarChar && AvatarChar->HasAuthority())
		{
			const float CurStr = ASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), CurStr + BuffVal);
			AvatarChar->UpdateStatusEffectWidget();
			UE_LOG(LogCNF, Log, TEXT("[GenericPower] 즉시 영구 힘 증가 (발화): +%.1f (현재 총 힘: %.1f)"), BuffVal, CurStr + BuffVal);
		}
		break;
	}
	case ECNF_TurnBuffEffect::ImmediateDexterity:
	{
		if (ASC && AvatarChar && AvatarChar->HasAuthority())
		{
			const float CurDex = ASC->GetNumericAttribute(UCNF_AttributeSet::GetDexterityAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetDexterityAttribute(), CurDex + BuffVal);
			AvatarChar->UpdateStatusEffectWidget();
			UE_LOG(LogCNF, Log, TEXT("[GenericPower] 즉시 영구 민첩 증가 (발놀림): +%.1f (현재 총 민첩: %.1f)"), BuffVal, CurDex + BuffVal);
		}
		break;
	}
	default:
	{
		// 매 턴 지속 발동형 파워 버프 (악마화, 금속화, 기계학습 등)는 캐릭터의 ActiveTurnBuffs에 등록
		if (CurrentCardData.TurnBuffEffect != ECNF_TurnBuffEffect::None && AvatarChar)
		{
			AvatarChar->AddTurnBuff(CurrentCardData.TurnBuffEffect, BuffVal, CurrentCardData.CardID);
			UE_LOG(LogCNF, Log, TEXT("[GenericPower] 매 턴 지속 파워 등록: EffectType=%d, Value=%.1f, CardID=%s"),
				(int32)CurrentCardData.TurnBuffEffect, BuffVal, *CurrentCardData.CardID.ToString());
		}
		break;
	}
	}

	// 🌟 공통 카드 효과 일괄 적용 (방어도, 드로우, 마나 및 인챈트 효과: 재생, 부유, 마나 충전, 유연 등)
	// 🛡️ 파워 카드는 자기 버프형이므로 PrimaryTarget을 nullptr로 전달하여 시전자 본인에게 중독(Venom)이나 디버프가 역적용되는 자해 버그 방어
	ApplyCommonCardPayload(nullptr, bIsUpgraded);

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

