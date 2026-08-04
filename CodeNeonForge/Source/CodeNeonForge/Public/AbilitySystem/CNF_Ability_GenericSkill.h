// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "CNF_Ability_GenericSkill.generated.h"

/**
 * 범용 방어/기술(Skill) 카드 어빌리티.
 * 시전자 자신의 Block 수치에 BaseBlock을 가산한다. 대상 지정 없음.
 * 파이프라인: CommitAbility → 방어도 가산 → RelicComp::OnCardPlayed(false) → EndAbility
 */
UCLASS(BlueprintType, Blueprintable)
class CODENEONFORGE_API UCNF_Ability_GenericSkill : public UCNF_Ability_CardBase
{
	GENERATED_BODY()

public:
	UCNF_Ability_GenericSkill();

	/* 스킬 시전 시 가산할 기본 방어도 수치. FCNF_CardDataRow::BaseBlock과 연동. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	float BaseBlock = 8.0f;

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;
};
