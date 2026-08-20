// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_GenericSkill.h"
#include "Character/CNF_CharacterBase.h"
#include "AbilitySystemComponent.h"
#include "Tags/CNFGameplayTags.h"
#include "CodeNeonForge.h"

UCNF_Ability_GenericSkill::UCNF_Ability_GenericSkill()
{
}

void UCNF_Ability_GenericSkill::ActivateAbility(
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

	if (ACNF_CharacterBase* Caster = GetCasterCharacter())
	{
		PlayCardEffects(Caster->GetActorLocation());
	}

	FName BaseCardID;
	bool bIsUpgraded = false;
	FCNF_CardDataRow::ParseCardID(CurrentCardData.CardID, BaseCardID, bIsUpgraded);

	ACNF_CharacterBase* PrimaryTarget = nullptr;
	ResolveTargetEnemies(TriggerEventData, CurrentCardData.bTargetAllEnemies, PrimaryTarget);

	// 1. 공통 스킬 효과 일괄 적용 (방어도 + 드로우 + 마나 + 단일/광역 디버프 및 힘 감소)
	ApplyCommonCardPayload(PrimaryTarget, bIsUpgraded);

	// 2. 표식 폭파 (MarkDetonation): 표식이 있는 모든 적을 폭파하여 피해 적용 후 표식 소모
	static const FName MarkDetonationName = TEXT("MarkDetonation");
	if (CurrentCardData.ComboRole == MarkDetonationName || CurrentCardData.CardID.ToString().Contains(TEXT("MarkDetonation")))
	{
		const float Dmg = (CurrentCardData.BaseDamage > 0.0f) ? CurrentCardData.GetEffectiveDamage(bIsUpgraded) : (bIsUpgraded ? 26.0f : 20.0f);
		const FGameplayTag MarkTag = CNFTags::CNFStates::Status::Status_Mark;
		for (ACNF_CharacterBase* Enemy : GetAliveEnemies())
		{
			if (Enemy && Enemy->GetAbilitySystemComponent())
			{
				UAbilitySystemComponent* TargetASC = Enemy->GetAbilitySystemComponent();
				if (TargetASC && TargetASC->HasMatchingGameplayTag(MarkTag))
				{
					TargetASC->RemoveLooseGameplayTag(MarkTag);
					PlayCardEffects(Enemy->GetActorLocation());
					ApplyDamageToTarget(Enemy, Dmg);
					UE_LOG(LogCNF, Log, TEXT("[GenericSkill] 표식 폭파 발동: %s 대상 %.1f 피해"), *Enemy->GetName(), Dmg);
				}
			}
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


