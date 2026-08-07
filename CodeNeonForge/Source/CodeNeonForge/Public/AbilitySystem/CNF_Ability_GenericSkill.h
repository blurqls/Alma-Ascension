// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "Data/CNF_CardDataRow.h"
#include "CNF_Ability_GenericSkill.generated.h"

/**
 * 범용 방어/기술(Skill) 카드 어빌리티.
 * FCNF_CardDataRow 데이터테이블의 BaseBlock을 기반으로 시전자 자신의 Block 수치를 가산한다.
 */
UCLASS(BlueprintType, Blueprintable)
class CODENEONFORGE_API UCNF_Ability_GenericSkill : public UCNF_Ability_CardBase
{
	GENERATED_BODY()

public:
	UCNF_Ability_GenericSkill();

	/* 카드 DataTable 행 데이터. 블루프린트 자식 클래스에서 지정. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	FCNF_CardDataRow CurrentCardData;

	/* 방어도 적용 GameplayEffect (GE_GenericBlock). SetByCaller "Data.Block" 사용. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	TSubclassOf<UGameplayEffect> GenericBlockEffectClass;

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;
};
