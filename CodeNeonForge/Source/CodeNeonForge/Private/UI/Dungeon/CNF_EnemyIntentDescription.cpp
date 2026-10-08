// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Dungeon/CNF_EnemyIntentDescription.h"
#include "CodeNeonForge.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_AIController.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "UI/Dungeon/CNF_EnemyStatusPanel.h"

#define LOCTEXT_NAMESPACE "EnemyIntentDescription"

UCNF_EnemyIntentDescription::UCNF_EnemyIntentDescription(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 유형명 기본값 (WBP에서 덮어쓸 수 있음)
	AttackTypeName = LOCTEXT("Attack", "공격");
	DefendTypeName = LOCTEXT("Defend", "방어");
	BuffTypeName   = LOCTEXT("Buff", "강화");
	DebuffTypeName = LOCTEXT("Debuff", "약화");
	
	// 설명 문구 안에 숫자({0})를 포함시킨다. 언어별로 어순이 다르므로(영어는 "Deals {0} damage."처럼
	// 동사-숫자-목적어 순) 숫자를 별도 위젯으로 떼어 문장 앞/뒤에 붙이면 번역 시 어순이 깨진다.
	// WBP에서 덮어쓸 수 있음.
	AttackDescFormat = LOCTEXT("AttackDesc", "{0}의 피해를 줍니다.");
	DefendDescFormat = LOCTEXT("DefendDesc", "{0}의 방어도를 얻습니다.");
	BuffDescFormat   = LOCTEXT("BuffDesc", "자신을 강화합니다.");
	DebuffDescFormat = LOCTEXT("DebuffDesc", "당신을 약화시킵니다.");

	// 글자 색상 기본값: 유형명 노란색, 수치 빨간색 (WBP에서 덮어쓸 수 있음)
	TypeNameColor = FLinearColor(1.0f, 0.85f, 0.1f, 1.0f);   // 노랑
	ValueColor    = FLinearColor(0.9f, 0.15f, 0.15f, 1.0f);  // 빨강

	// 상태효과 설명 문구 기본값 ({0} = 남은 턴 수 / 스택 수). WBP에서 덮어쓸 수 있음.
	VulnerableStatusFormat = LOCTEXT("VulnerableStatus", "취약 {0}: 받는 피해가 50% 증가합니다.");
	WeakStatusFormat       = LOCTEXT("WeakStatus", "약화 {0}: 주는 피해가 25% 감소합니다.");
	ShockStatusFormat      = LOCTEXT("ShockStatus", "감전 {0}: 4스택이 되면 다음 턴 행동불가가 됩니다.");
	StunStatusFormat       = LOCTEXT("StunStatus", "행동불가 {0}: 해당 턴 동안 행동할 수 없습니다.");
	StrengthStatusFormat   = LOCTEXT("StrengthStatus", "힘 {0}: 공격 피해가 {0} 증가합니다.");
	DexterityStatusFormat  = LOCTEXT("DexterityStatus", "민첩 {0}: 방어도 획득량이 {0} 증가합니다.");
}

void UCNF_EnemyIntentDescription::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 내용의 길이로 패널 폭이 무한히 커지는 것을 막는다. 높이는 내용에 따라 늘어난다.
	// Auto Wrap Text가 켜져 있으면 Slate가 WrapTextAt을 무시하고 당시 부모 컨테이너의
	// 가용 폭(최초 Hover 시점엔 아직 확정되지 않음)으로 줄바꿈 폭을 대체해 버려
	// 배경 밖으로 텍스트가 삐져나가는 원인이 된다. 고정 폭이 항상 이기도록 강제한다.
	auto ForceFixedWrap = [](UTextBlock* TextBlock, float WrapWidth)
	{
		if (!TextBlock) return;
		TextBlock->SetAutoWrapText(false);
		TextBlock->SetWrapTextAt(WrapWidth);
	};

	ForceFixedWrap(IntentNameText, TitleWrapWidth);
	ForceFixedWrap(RelicNameText, TitleWrapWidth);
	ForceFixedWrap(IntentDescriptionText, BodyWrapWidth);
	ForceFixedWrap(RelicDescText, BodyWrapWidth);
	ForceFixedWrap(StatusEffectText, BodyWrapWidth);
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

	// 유형 아이콘 (슬더스처럼 유형명과 함께 상단에 표시)
	if (IntentIcon)
	{
		UTexture2D* IconToShow = nullptr;
		switch (IntentType)
		{
		case ECNF_EnemyIntentType::Attack:  IconToShow = AttackIcon;  break;
		case ECNF_EnemyIntentType::Defend:  IconToShow = DefendIcon;  break;
		case ECNF_EnemyIntentType::Buff:    IconToShow = BuffIcon;    break;
		case ECNF_EnemyIntentType::Debuff:  IconToShow = DebuffIcon;  break;
		}

		if (IconToShow)
		{
			IntentIcon->SetBrushFromTexture(IconToShow);
			IntentIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			IntentIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 유형명 (노란색)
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
		IntentNameText->SetText(UCNF_LocSubsystem::TranslateBySource(TypeName));
		IntentNameText->SetColorAndOpacity(FSlateColor(TypeNameColor));
	}

	// 수치 (빨간색, Buff/Debuff는 IntentWidget과 동일하게 숨김)
	if (IntentValueText)
	{
		if (IntentType == ECNF_EnemyIntentType::Buff || IntentType == ECNF_EnemyIntentType::Debuff)
		{
			IntentValueText->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			IntentValueText->SetText(FText::AsNumber(IntentValue));
			IntentValueText->SetColorAndOpacity(FSlateColor(ValueColor));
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
		IntentDescriptionText->SetText(FText::Format(UCNF_LocSubsystem::TranslateBySource(Format), FText::AsNumber(IntentValue)));
	}

	// 상태효과: StatusPanel이 WBP에 배치돼 있으면 갱신을 전부 위임한다(새 분리 위젯 경로).
	// 아직 배치되지 않았다면(레거시) 기존처럼 이 위젯이 직접 StatusBox/StatusEffectText를 채운다.
	if (StatusPanel)
	{
		StatusPanel->UpdateFromEnemy(Enemy);
	}
	else if (StatusEffectText)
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
					Lines.Add(FText::Format(UCNF_LocSubsystem::TranslateBySource(FormatText), FText::AsNumber(Amount)));
				}
			};

			AppendIfActive(VulnerableStatusFormat, UCNF_AttributeSet::GetVulnerableAttribute());
			AppendIfActive(WeakStatusFormat,       UCNF_AttributeSet::GetWeakAttribute());
			AppendIfActive(ShockStatusFormat,      UCNF_AttributeSet::GetShockAttribute());
			AppendIfActive(StunStatusFormat,       UCNF_AttributeSet::GetStunnedAttribute());
			AppendIfActive(StrengthStatusFormat,   UCNF_AttributeSet::GetStrengthAttribute());
			AppendIfActive(DexterityStatusFormat,  UCNF_AttributeSet::GetDexterityAttribute());

			const int32 PoisonAmount = FMath::RoundToInt(ASC->GetNumericAttribute(UCNF_AttributeSet::GetPoisonAttribute()));
			if (PoisonAmount > 0)
			{
				Lines.Add(FText::Format(CNFLOC("UI.EnemyStatus.Poison", "중독 {0}"), FText::AsNumber(PoisonAmount)));
			}
		}

		const bool bHasStatus = Lines.Num() > 0;

		if (bHasStatus)
		{
			StatusEffectText->SetText(FText::Join(FText::FromString(TEXT("\n")), Lines));
			StatusEffectText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			StatusEffectText->SetText(FText::GetEmpty());
			StatusEffectText->SetVisibility(ESlateVisibility::Collapsed);
		}

		// 상태 박스(배경 Image + 텍스트)를 통째로 껐다 켠다. 상태가 없으면 두 번째 박스 자체가 사라진다.
		if (StatusBox)
		{
			StatusBox->SetVisibility(bHasStatus ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

void UCNF_EnemyIntentDescription::UpdateFromRelic(const FText& RelicName, const FText& RelicDescription, UTexture2D* RelicIcon)
{
	UE_LOG(LogCNF, Verbose, TEXT("[RelicDesc] 바인딩 상태 - RelicNameText=%s, IntentNameText=%s, RelicDescText=%s, IntentDescriptionText=%s"),
		RelicNameText ? TEXT("O") : TEXT("X"),
		IntentNameText ? TEXT("O") : TEXT("X"),
		RelicDescText ? TEXT("O") : TEXT("X"),
		IntentDescriptionText ? TEXT("O") : TEXT("X"));

	// 아이콘: 유물 아이콘이 있으면 표시, 없으면 숨김.
	if (IntentIcon)
	{
		if (RelicIcon)
		{
			IntentIcon->SetBrushFromTexture(RelicIcon);
			IntentIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			IntentIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 이름: 전용 RelicNameText가 있으면 그걸, 없으면 적 유형명 칸(IntentNameText)을 재사용.
	if (UTextBlock* NameTarget = RelicNameText ? RelicNameText.Get() : IntentNameText.Get())
	{
		NameTarget->SetText(RelicName);
		NameTarget->SetColorAndOpacity(FSlateColor(TypeNameColor));
		NameTarget->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	// 수치 칸은 유물에 없으므로 숨긴다.
	if (IntentValueText)
	{
		IntentValueText->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 설명: 전용 RelicDescText가 있으면 그걸, 없으면 의도 설명 칸(IntentDescriptionText)을 재사용.
	if (UTextBlock* DescTarget = RelicDescText ? RelicDescText.Get() : IntentDescriptionText.Get())
	{
		DescTarget->SetText(RelicDescription);
		DescTarget->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	// 적 전용 상태효과 박스/텍스트(및 분리된 StatusPanel)는 유물에서 숨긴다.
	if (StatusBox)
	{
		StatusBox->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (StatusEffectText)
	{
		StatusEffectText->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (StatusPanel)
	{
		StatusPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

#undef LOCTEXT_NAMESPACE
