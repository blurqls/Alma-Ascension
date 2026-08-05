// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "Data/CNF_CardDataRow.h"
#include "CNF_Ability_GenericAttack.generated.h"

class ACNF_CharacterBase;

/**
 * 기본 공격 카드 어빌리티.
 * FCNF_CardDataRow 데이터테이블의 BaseDamage를 기반으로 ComboRole에 따라 대미지 공식을 전환한다.
 *   MarkFinisher  — 표식 소지 시 (BaseDamage × 2)+STR, 미소지 시 BaseDamage+STR (표식 소비)
 *   ShieldFinisher — Block×2+STR
 *   ChainFinisher  — BaseDamage+(TurnCardsPlayed×4)+STR
 *   기본            — BaseDamage+STR
 */
UCLASS(BlueprintType, Blueprintable)
class CODENEONFORGE_API UCNF_Ability_GenericAttack : public UCNF_Ability_CardBase
{
	GENERATED_BODY()

public:
	/* 카드 DataTable 행 데이터. 블루프린트 자식 클래스에서 지정. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	FCNF_CardDataRow CurrentCardData;

	/* 대미지 적용 GameplayEffect (GE_GenericDamage). SetByCaller "Data.Damage" 사용. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	TSubclassOf<UGameplayEffect> GenericDamageEffectClass;

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

private:
	/* ComboRole에 따른 최종 대미지 계산. MarkFinisher 명중 시 표식 태그를 소비한다. */
	float CalculateDamage(ACNF_CharacterBase* TargetChar, UAbilitySystemComponent* SourceASC, int32 TurnCardsPlayed) const;
};
