#include "UI/Dungeon/CNF_EnemyStatusPanel.h"

#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Character/CNF_CharacterBase.h"
#include "Components/TextBlock.h"
#include "Subsystem/CNF_LocSubsystem.h"

#define LOCTEXT_NAMESPACE "EnemyStatusPanel"

UCNF_EnemyStatusPanel::UCNF_EnemyStatusPanel(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	VulnerableStatusFormat = LOCTEXT("VulnerableStatus", "취약 {0}: 받는 피해가 50% 증가합니다.");
	WeakStatusFormat       = LOCTEXT("WeakStatus", "약화 {0}: 주는 피해가 25% 감소합니다.");
	ShockStatusFormat      = LOCTEXT("ShockStatus", "감전 {0}: 4스택이 되면 다음 턴 행동불가가 됩니다.");
	StunStatusFormat       = LOCTEXT("StunStatus", "행동불가 {0}: 해당 턴 동안 행동할 수 없습니다.");
	StrengthStatusFormat   = LOCTEXT("StrengthStatus", "힘 {0}: 공격 피해가 {0} 증가합니다.");
	DexterityStatusFormat  = LOCTEXT("DexterityStatus", "민첩 {0}: 방어도 획득량이 {0} 증가합니다.");
}

void UCNF_EnemyStatusPanel::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (StatusEffectText)
	{
		StatusEffectText->SetAutoWrapText(false);
		StatusEffectText->SetWrapTextAt(BodyWrapWidth);
	}
}

void UCNF_EnemyStatusPanel::UpdateFromEnemy(ACNF_CharacterBase* Enemy)
{
	TArray<FText> Lines;
	if (Enemy)
	{
		if (const UAbilitySystemComponent* ASC = Enemy->GetAbilitySystemComponent())
		{
			auto AppendIfActive = [&](const FText& FormatText, const FGameplayAttribute& Attribute)
			{
				if (FormatText.IsEmpty()) return;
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

			const FText PoisonStatusFormat = LOCTEXT("PoisonStatus", "중독 {0}: 턴 시작 시 {0}의 피해를 입고 1 감소합니다.");
			AppendIfActive(PoisonStatusFormat,     UCNF_AttributeSet::GetPoisonAttribute());
		}
	}

	if (StatusEffectText)
	{
		StatusEffectText->SetText(Lines.IsEmpty()
			? FText::GetEmpty()
			: FText::Join(FText::FromString(TEXT("\n")), Lines));
	}
	SetVisibility(Lines.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

#undef LOCTEXT_NAMESPACE
