// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Core/CNF_BattleManager.h"
#include "AbilitySystemComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Tags/CNFGameplayTags.h"

UCNF_Ability_CardBase::UCNF_Ability_CardBase()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UCNF_Ability_CardBase::SetCardData(const FCNF_CardDataRow& InRow)
{
	CurrentCardData = InRow;
}

bool UCNF_Ability_CardBase::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	OUT FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	// Out-of-Turn 해킹 방지: 플레이어 턴 여부 검증 (Fail-Closed)
	UWorld* World = (ActorInfo && ActorInfo->OwnerActor.IsValid()) ? ActorInfo->OwnerActor->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	const ACNF_BattleManager* BM = Cast<ACNF_BattleManager>(
		UGameplayStatics::GetActorOfClass(World, ACNF_BattleManager::StaticClass()));
	if (!BM || !BM->bIsPlayerTurn)
	{
		return false;
	}

	// 에너지(마나) 검증: 현재 마나 >= EnergyCost
	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (!ASC)
	{
		return false;
	}

	const float CurrentMana = ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
	return CurrentMana >= static_cast<float>(CurrentCardData.EnergyCost);
}

bool UCNF_Ability_CardBase::CommitAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	OUT FGameplayTagContainer* OptionalRelevantTags)
{
	if (!Super::CommitAbility(Handle, ActorInfo, ActivationInfo, OptionalRelevantTags))
	{
		return false;
	}

	// 마나 차감: GE_ManaCost 사용 (SetByCaller "Data.ManaCost")
	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (ASC && ManaCostEffectClass)
	{
		const float CostValue = static_cast<float>(CurrentCardData.EnergyCost);
		FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(ManaCostEffectClass, 1.0f, ASC->MakeEffectContext());
		if (SpecHandle.IsValid())
		{
			SpecHandle.Data->SetSetByCallerMagnitude(CNFTags::CNFData::Data_ManaCost, -CostValue);
			ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		}
	}
	else if (ASC)
	{
		// 폴백: CostGameplayEffectClass 지정 안 되었을 시 직접 차감
		const float CurrentMana = ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetManaAttribute(),
			CurrentMana - static_cast<float>(CurrentCardData.EnergyCost));
	}

	return true;
}

void UCNF_Ability_CardBase::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UCNF_Ability_CardBase::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	// 플레이어 턴을 종료하지 않고 유지 — 남은 마나로 추가 카드 시전 가능
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
