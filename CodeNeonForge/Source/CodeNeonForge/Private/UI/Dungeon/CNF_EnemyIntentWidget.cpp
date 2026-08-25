// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_EnemyIntentWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UCNF_EnemyIntentWidget::UpdateIntent(ECNF_EnemyIntentType IntentType, float Value)
{
	UTexture2D* IconToShow = nullptr;
	switch (IntentType)
	{
	case ECNF_EnemyIntentType::Attack:  IconToShow = AttackIcon;  break;
	case ECNF_EnemyIntentType::Defend:  IconToShow = DefendIcon;  break;
	case ECNF_EnemyIntentType::Buff:    IconToShow = BuffIcon;    break;
	case ECNF_EnemyIntentType::Debuff:  IconToShow = DebuffIcon;  break;
	}

	if (IntentIcon && IconToShow)
	{
		IntentIcon->SetBrushFromTexture(IconToShow);
	}

	if (IntentValueText)
	{
		// Buff/Debuff는 수치 대신 아이콘만 표시
		if (IntentType == ECNF_EnemyIntentType::Buff || IntentType == ECNF_EnemyIntentType::Debuff)
		{
			IntentValueText->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			IntentValueText->SetText(FText::AsNumber(FMath::RoundToInt(Value)));
			IntentValueText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}
}

