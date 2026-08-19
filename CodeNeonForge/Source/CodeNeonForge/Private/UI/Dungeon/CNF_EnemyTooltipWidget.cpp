// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_EnemyTooltipWidget.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_AIController.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Components/TextBlock.h"

void UCNF_EnemyTooltipWidget::InitializeFromEnemy(ACNF_CharacterBase* Enemy)
{
	if (!Enemy) return;

	ACNF_AIController* AI = Cast<ACNF_AIController>(Enemy->GetController());

	if (TooltipNameText)
	{
		FText Name = AI ? AI->MonsterData.MonsterName : FText::FromString(Enemy->GetName());
		TooltipNameText->SetText(Name);
	}

	if (TooltipTypeText && AI)
	{
		FString TypeStr;
		switch (AI->MonsterData.MonsterType)
		{
			case ECNF_MonsterType::Minion: TypeStr = TEXT("일반"); break;
			case ECNF_MonsterType::Elite:  TypeStr = TEXT("엘리트"); break;
			case ECNF_MonsterType::Boss:   TypeStr = TEXT("보스"); break;
			default:                       TypeStr = TEXT(""); break;
		}
		TooltipTypeText->SetText(FText::FromString(TypeStr));
	}

	if (TooltipHPText)
	{
		if (UAbilitySystemComponent* ASC = Enemy->GetAbilitySystemComponent())
		{
			const float HP    = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
			TooltipHPText->SetText(FText::FromString(
				FString::Printf(TEXT("HP: %d / %d"), FMath::RoundToInt(HP), FMath::RoundToInt(MaxHP))));
		}
	}

	if (TooltipIntentText && AI)
	{
		FString IntentStr;
		switch (AI->CurrentIntent.IntentType)
		{
			case ECNF_EnemyIntentType::Attack: IntentStr = FString::Printf(TEXT("공격: %.0f"), AI->GetPreviewIntentDamage()); break;
			case ECNF_EnemyIntentType::Defend: IntentStr = FString::Printf(TEXT("방어: %.0f"), AI->CurrentIntent.Value); break;
			case ECNF_EnemyIntentType::Buff:   IntentStr = FString::Printf(TEXT("버프: %.0f"), AI->CurrentIntent.Value); break;
			case ECNF_EnemyIntentType::Debuff: IntentStr = FString::Printf(TEXT("디버프: %.0f"), AI->CurrentIntent.Value); break;
			default:                           IntentStr = TEXT("대기"); break;
		}
		TooltipIntentText->SetText(FText::FromString(IntentStr));
	}
}
