// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_GenericSkill.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"

UCNF_Ability_GenericSkill::UCNF_Ability_GenericSkill()
{
	ComboRole = FName("Guard");
}

// ─────────────────────────────────────────────────────────────────────────────
// ActivateAbility
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_Ability_GenericSkill::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	// CommitAbility — 마나 검증 및 차감. 실패 시 즉시 취소.
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (ASC)
	{
		// 방어도 가산 — FinalBlock = CurrentBlock + BaseBlock
		const float CurrentBlock = ASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), CurrentBlock + BaseBlock);
	}

	//  TODO — RelicComponent->OnCardPlayed(false) 스킬 카드 성유물 패시브 트리거
	// RelicComponent 구현 완료 후 AvatarActor의 RelicComponent를 조회하여 호출

	// 정상 종료
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
