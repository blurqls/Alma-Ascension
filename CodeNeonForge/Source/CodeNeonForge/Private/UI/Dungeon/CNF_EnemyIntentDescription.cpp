// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Dungeon/CNF_EnemyIntentDescription.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_AIController.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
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

	// 상태효과 설명 문구 기본값 ({0} = 남은 턴 수 / 스택 수). WBP에서 덮어쓸 수 있음.
	VulnerableStatusFormat = LOCTEXT("VulnerableStatus", "취약 {0}: 받는 피해가 50% 증가합니다.");
	WeakStatusFormat       = LOCTEXT("WeakStatus", "약화 {0}: 주는 피해가 25% 감소합니다.");
	ShockStatusFormat      = LOCTEXT("ShockStatus", "감전 {0}: 4스택이 되면 다음 턴 행동불가가 됩니다.");
	StunStatusFormat       = LOCTEXT("StunStatus", "행동불가 {0}: 해당 턴 동안 행동할 수 없습니다.");
	StrengthStatusFormat   = LOCTEXT("StrengthStatus", "힘 {0}: 공격 피해가 {0} 증가합니다.");
	DexterityStatusFormat  = LOCTEXT("DexterityStatus", "민첩 {0}: 방어도 획득량이 {0} 증가합니다.");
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

	// 상태효과: 적이 실제로 보유한 효과만 골라 행동 설명 아래에 나열한다. 없으면 숨김.
	if (StatusEffectText)
	{
		TArray<FText> Lines;

		if (const UAbilitySystemComponent* ASC = Enemy->GetAbilitySystemComponent())
		{
			// (문구, 어트리뷰트, 0보다 클 때만 표시) 순서대로 검사. 문구가 비어 있으면 건너뛴다.
			auto AppendIfActive = [&](const FText& FormatText, const FGameplayAttribute& Attribute)
			{
				if (FormatText.IsEmpty())
				{
					return;
				}
				const int32 Amount = FMath::RoundToInt(ASC->GetNumericAttribute(Attribute));
				if (Amount > 0)
				{
					Lines.Add(FText::Format(FormatText, FText::AsNumber(Amount)));
				}
			};

			AppendIfActive(VulnerableStatusFormat, UCNF_AttributeSet::GetVulnerableAttribute());
			AppendIfActive(WeakStatusFormat,       UCNF_AttributeSet::GetWeakAttribute());
			AppendIfActive(ShockStatusFormat,      UCNF_AttributeSet::GetShockAttribute());
			AppendIfActive(StunStatusFormat,       UCNF_AttributeSet::GetStunnedAttribute());
			AppendIfActive(StrengthStatusFormat,   UCNF_AttributeSet::GetStrengthAttribute());
			AppendIfActive(DexterityStatusFormat,  UCNF_AttributeSet::GetDexterityAttribute());
		}

		if (Lines.Num() > 0)
		{
			StatusEffectText->SetText(FText::Join(FText::FromString(TEXT("\n")), Lines));
			StatusEffectText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			StatusEffectText->SetText(FText::GetEmpty());
			StatusEffectText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

#undef LOCTEXT_NAMESPACE
