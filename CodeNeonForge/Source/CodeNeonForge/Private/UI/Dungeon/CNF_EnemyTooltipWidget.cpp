// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_EnemyTooltipWidget.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_AIController.h"
#include "Components/TextBlock.h"

void UCNF_EnemyTooltipWidget::InitializeFromEnemy(ACNF_CharacterBase* Enemy)
{
	if (!Enemy || !TooltipNameText) return;

	ACNF_AIController* AI = Cast<ACNF_AIController>(Enemy->GetController());
	FText Name = AI ? AI->MonsterData.MonsterName : FText::FromString(Enemy->GetName());
	TooltipNameText->SetText(Name);
}
