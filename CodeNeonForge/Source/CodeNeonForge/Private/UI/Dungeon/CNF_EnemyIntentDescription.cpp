// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Dungeon/CNF_EnemyIntentDescription.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_AIController.h"
#include "Components/TextBlock.h"

#define LOCTEXT_NAMESPACE "EnemyIntentDescription"

UCNF_EnemyIntentDescription::UCNF_EnemyIntentDescription(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 유형명 기본값 (WBP에서 덮어쓸 수 있음)
	AttackTypeName = LOCTEXT("Attack", "공격");
	DefendTypeName = LOCTEXT("Defend", "방어");
	BuffTypeName   = LOCTEXT("Buff", "강화");
	DebuffTypeName = LOCTEXT("Debuff", "약화");

	// 유형별 설명 문구 포맷 기본값 ({0} = 의도 수치)이고 WBP에서 덮어쓸 수 있게 했어용
	AttackDescFormat = LOCTEXT("AttackDesc", "{0}의 피해를 줍니다.");
	DefendDescFormat = LOCTEXT("DefendDesc", "{0}의 방어도를 얻습니다.");
	BuffDescFormat   = LOCTEXT("BuffDesc", "자신을 강화합니다.");
	DebuffDescFormat = LOCTEXT("DebuffDesc", "당신을 약화시킵니다.");
}

void UCNF_EnemyIntentDescription::UpdateFromEnemy(ACNF_CharacterBase* Enemy)
{
	if (!Enemy)
	{
		return;
	}

	ACNF_AIController* AI = Cast<ACNF_AIController>(Enemy->GetController());
	if (!AI)
	{
		return;
	}

	const ECNF_EnemyIntentType IntentType = AI->CurrentIntent.IntentType;
	const int32 IntentValue = FMath::RoundToInt(AI->GetPreviewIntentDamage());

	// 유형명
	if (IntentNameText)
	{
		FText TypeName;
		switch (IntentType)
		{
		case ECNF_EnemyIntentType::Attack:  TypeName = AttackTypeName;  break;
		case ECNF_EnemyIntentType::Defend:  TypeName = DefendTypeName;  break;
		case ECNF_EnemyIntentType::Buff:    TypeName = BuffTypeName;    break;
		case ECNF_EnemyIntentType::Debuff:  TypeName = DebuffTypeName;  break;
		}
		IntentNameText->SetText(TypeName);
	}

	// 수치 (Buff/Debuff는 IntentWidget과 동일하게 숨김)
	if (IntentValueText)
	{
		if (IntentType == ECNF_EnemyIntentType::Buff || IntentType == ECNF_EnemyIntentType::Debuff)
		{
			IntentValueText->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			IntentValueText->SetText(FText::AsNumber(IntentValue));
			IntentValueText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}

	// 설명: 유형별 포맷 문구에 수치({0})를 채워 넣는다.
	if (IntentDescriptionText)
	{
		FText Format;
		switch (IntentType)
		{
		case ECNF_EnemyIntentType::Attack:  Format = AttackDescFormat;  break;
		case ECNF_EnemyIntentType::Defend:  Format = DefendDescFormat;  break;
		case ECNF_EnemyIntentType::Buff:    Format = BuffDescFormat;    break;
		case ECNF_EnemyIntentType::Debuff:  Format = DebuffDescFormat;  break;
		}
		IntentDescriptionText->SetText(FText::Format(Format, FText::AsNumber(IntentValue)));
	}
}

#undef LOCTEXT_NAMESPACE
