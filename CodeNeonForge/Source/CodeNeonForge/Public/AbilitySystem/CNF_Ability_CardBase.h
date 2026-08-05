// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Engine/DataTable.h"
#include "CNF_Ability_CardBase.generated.h"

UCLASS(Abstract, BlueprintType, Blueprintable)
class CODENEONFORGE_API UCNF_Ability_CardBase : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UCNF_Ability_CardBase();

	/** DataTable 행 참조. UI에서 카드 이름·아이콘·설명 등을 꺼낼 때 사용. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	FDataTableRowHandle CardDataHandle;

	// 에너지 소모량
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	int32 EnergyCost = 1;

	// 마나 차감 적용 GameplayEffect (GE_ManaCost). SetByCaller "Data.ManaCost" 사용.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	TSubclassOf<UGameplayEffect> ManaCostEffectClass;

	// 콤보 역할 태그 (Starter / Finisher / Enhancer 등 블루프린트에서 지정)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	FName ComboRole;

	// true 이면 시전 후 ExhaustPile 로 이동
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	bool bExhausted = false;

	// true 이면 턴 종료 시 버리지 않고 유지
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	bool bEthereal = false;

	// UGameplayAbility overrides
	virtual bool CanActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr,
		const FGameplayTagContainer* TargetTags = nullptr,
		OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual bool CommitAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) override;

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;
};
