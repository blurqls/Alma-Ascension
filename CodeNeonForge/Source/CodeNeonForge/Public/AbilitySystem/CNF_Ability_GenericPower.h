// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "Data/CNF_CardDataRow.h"
#include "CNF_Ability_GenericPower.generated.h"

/**
 * 범용 파워/패시브 카드 어빌리티.
 * FCNF_CardDataRow 데이터테이블의 BaseDamage를 기반으로 전투 동안 영구 지속되는 힘(Strength) 버프를 시전자에게 가산한다.
 * 시전 후 카드는 재사용 불가한 소멸 더미(ExhaustPile)로 이동한다.
 */
UCLASS(BlueprintType, Blueprintable)
class CODENEONFORGE_API UCNF_Ability_GenericPower : public UCNF_Ability_CardBase
{
	GENERATED_BODY()

public:
	UCNF_Ability_GenericPower();

	/* 카드 DataTable 행 데이터. 블루프린트 자식 클래스에서 지정. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	FCNF_CardDataRow CurrentCardData;

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;
};
