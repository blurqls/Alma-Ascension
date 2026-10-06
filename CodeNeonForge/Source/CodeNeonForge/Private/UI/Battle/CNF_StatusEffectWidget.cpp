// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Battle/CNF_StatusEffectWidget.h"
#include "Data/CNF_CardDataRow.h"
#include "Components/PanelWidget.h"
#include "Components/HorizontalBoxSlot.h"

UTexture2D* UCNF_StatusEffectWidget::GetIconTexture(ECNF_StatusIconKind Kind) const
{
	switch (Kind)
	{
	case ECNF_StatusIconKind::Vulnerable:
		return VulnerableIconTexture ? VulnerableIconTexture.Get() : Cast<UTexture2D>(StaticLoadObject(UTexture2D::StaticClass(), nullptr, TEXT("/Game/Art/Icons/vulnerable.vulnerable")));
	case ECNF_StatusIconKind::Weak:
		return WeakIconTexture ? WeakIconTexture.Get() : Cast<UTexture2D>(StaticLoadObject(UTexture2D::StaticClass(), nullptr, TEXT("/Game/Art/Icons/debuff.debuff")));
	case ECNF_StatusIconKind::Shock:
		return ShockIconTexture ? ShockIconTexture.Get() : Cast<UTexture2D>(StaticLoadObject(UTexture2D::StaticClass(), nullptr, TEXT("/Game/Art/Icons/ShockIcon.ShockIcon")));
	case ECNF_StatusIconKind::Stunned:
		return StunnedIconTexture ? StunnedIconTexture.Get() : (ShockIconTexture ? ShockIconTexture.Get() : Cast<UTexture2D>(StaticLoadObject(UTexture2D::StaticClass(), nullptr, TEXT("/Game/Art/Icons/ShockIcon.ShockIcon"))));
	case ECNF_StatusIconKind::Mark:
		return MarkIconTexture;
	case ECNF_StatusIconKind::Strength:
		return StrengthIconTexture ? StrengthIconTexture.Get() : Cast<UTexture2D>(StaticLoadObject(UTexture2D::StaticClass(), nullptr, TEXT("/Game/Art/Icons/StrengthIcon.StrengthIcon")));
	case ECNF_StatusIconKind::Dexterity:
		return DexterityIconTexture ? DexterityIconTexture.Get() : Cast<UTexture2D>(StaticLoadObject(UTexture2D::StaticClass(), nullptr, TEXT("/Game/Art/Icons/DexterityIcon.DexterityIcon")));
	case ECNF_StatusIconKind::Poison:
		return PoisonIconTexture ? PoisonIconTexture.Get() : FCNF_CardDataRow::GetDefaultEnchantmentIcon(ECNF_CardEnchantment::Venom);
	}
	return nullptr;
}

void UCNF_StatusEffectWidget::RefreshIcons(const TArray<FCNF_StatusIconEntry>& Entries)
{
	if (!IconContainer || !StatusIconWidgetClass)
	{
		return;
	}

	IconContainer->ClearChildren();

	bool bIsFirstIcon = true;
	for (const FCNF_StatusIconEntry& Entry : Entries)
	{
		UCNF_StatusIconWidget* IconWidget = CreateWidget<UCNF_StatusIconWidget>(this, StatusIconWidgetClass);
		if (!IconWidget)
		{
			continue;
		}

		IconWidget->SetupIcon(GetIconTexture(Entry.Kind), Entry.Value, Entry.bShowValue);

		UPanelSlot* NewSlot = IconContainer->AddChild(IconWidget);
		if (UHorizontalBoxSlot* HBoxSlot = Cast<UHorizontalBoxSlot>(NewSlot))
		{
			HBoxSlot->SetPadding(FMargin(bIsFirstIcon ? 0.0f : IconSpacing, 0.0f, 0.0f, 0.0f));
		}
		bIsFirstIcon = false;
	}
}
