// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Engine/DataTable.h"
#include "Data/CNF_CardDataRow.h"
#include "CNF_Ability_CardBase.generated.h"

UCLASS(Abstract, BlueprintType, Blueprintable)
class CODENEONFORGE_API UCNF_Ability_CardBase : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UCNF_Ability_CardBase();

	/* 시전되는 카드의 DataTable 행 데이터 전체. 여러 카드가 같은 어빌리티 블루프린트(예: 기본 공격)를
	 * 공유할 수 있도록, 카드마다 새로 만들 필요 없이 시전 직전에 SetCardData()로 주입됩니다. */
	UPROPERTY(BlueprintReadOnly, Category = "Card")
	FCNF_CardDataRow CurrentCardData;

	/* Server_PlayCardAbility_Implementation이 실제 시전 직전에 호출하여 이 어빌리티 인스턴스에
	 * 해당 카드의 실제 수치(BaseDamage, EnergyCost, ComboRole, bExhaust, bEthereal 등)를 채워 넣습니다. */
	void SetCardData(const FCNF_CardDataRow& InRow);

	// 마나 차감 적용 GameplayEffect (GE_ManaCost). SetByCaller "Data.ManaCost" 사용.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	TSubclassOf<UGameplayEffect> ManaCostEffectClass;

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
