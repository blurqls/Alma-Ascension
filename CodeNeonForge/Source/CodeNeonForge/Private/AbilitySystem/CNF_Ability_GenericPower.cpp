// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_GenericPower.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"

UCNF_Ability_GenericPower::UCNF_Ability_GenericPower()
{
	ComboRole  = FName("Power");
	bExhausted = true;	// 파워 카드는 시전 후 ExhaustPile로 이동 (재사용 불가)
}

// ─────────────────────────────────────────────────────────────────────────────
// ActivateAbility
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_Ability_GenericPower::ActivateAbility(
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
		//  영구 Strength 가산 — FinalStrength = CurrentStrength + GrantedStrength
		const float CurrentStrength = ASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), CurrentStrength + GrantedStrength);
	}

	// TODO — RelicComponent->OnCardPlayed(false) 파워 카드 성유물 패시브 트리거
	// RelicComponent 구현 완료 후 AvatarActor의 RelicComponent를 조회하여 호출

	// 정상 종료 — bExhausted=true 이므로 DeckComponent::OnCardPlayed가 ExhaustPile로 라우팅
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
