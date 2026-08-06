// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_AIController.h"
#include "Character/CNF_CharacterBase.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Core/CNF_BattleManager.h"
#include "Kismet/GameplayStatics.h"

ACNF_AIController::ACNF_AIController()
{
}

void ACNF_AIController::SelectNextIntent()
{
	if (MonsterData.IntentPattern.Num() == 0)
	{
		return;
	}

	// 의도 패턴 배열에서 무작위 선택
	const int32 RandomIndex = FMath::RandRange(0, MonsterData.IntentPattern.Num() - 1);
	CurrentIntent = MonsterData.IntentPattern[RandomIndex];
}

void ACNF_AIController::ExecuteCurrentIntent()
{
	APawn* ControlledPawn = GetPawn();
	ACNF_CharacterBase* SelfChar = Cast<ACNF_CharacterBase>(ControlledPawn);
	if (!SelfChar)
	{
		return;
	}

	UWorld* World = GetWorld();
	ACNF_BattleManager* BM = World ? Cast<ACNF_BattleManager>(UGameplayStatics::GetActorOfClass(World, ACNF_BattleManager::StaticClass())) : nullptr;
	ACNF_CharacterBase* PlayerTarget = BM ? BM->PlayerCharacter : nullptr;

	UAbilitySystemComponent* SelfASC = SelfChar->GetAbilitySystemComponent();
	UAbilitySystemComponent* TargetASC = PlayerTarget ? PlayerTarget->GetAbilitySystemComponent() : nullptr;

	switch (CurrentIntent.IntentType)
	{
	case ECNF_EnemyIntentType::Attack:
	{
		if (TargetASC && SelfASC)
		{
			// 기본 공격 대미지 계산 및 플레이어 방어도/체력 차감
			const float Strength = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
			const float TotalDamage = CurrentIntent.Value + Strength;
			const float TargetBlock = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());

			const float FinalDamage = FMath::Max(0.0f, TotalDamage - TargetBlock);
			const float RemainingBlock = FMath::Max(0.0f, TargetBlock - TotalDamage);

			TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), RemainingBlock);

			const float CurrentHealth = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Max(0.0f, CurrentHealth - FinalDamage));
		}
		break;
	}
	case ECNF_EnemyIntentType::Defend:
	{
		if (SelfASC)
		{
			// 몬스터 방어도 획득
			const float CurrentBlock = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
			SelfASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), CurrentBlock + CurrentIntent.Value);
		}
		break;
	}
	default:
		break;
	}
}
