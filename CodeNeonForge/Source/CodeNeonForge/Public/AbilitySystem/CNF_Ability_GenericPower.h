// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "CNF_Ability_GenericPower.generated.h"

/**
 * 범용 파워/패시브 카드 어빌리티.
 * 전투 동안 영구 지속되는 힘(Strength) 버프를 시전자에게 가산한다.
 * 시전 후 카드는 재사용 불가한 소멸 더미(ExhaustPile)로 이동한다.
 * 파이프라인: CommitAbility → Strength 가산 → RelicComp::OnCardPlayed(false) → EndAbility
 */
UCLASS(BlueprintType, Blueprintable)
class CODENEONFORGE_API UCNF_Ability_GenericPower : public UCNF_Ability_CardBase
{
	GENERATED_BODY()

public:
	UCNF_Ability_GenericPower();

	/* 파워 카드가 전투 동안 영구히 부여할 힘 버프 수치. FCNF_CardDataRow와 연동. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	float GrantedStrength = 3.0f;

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;
};
