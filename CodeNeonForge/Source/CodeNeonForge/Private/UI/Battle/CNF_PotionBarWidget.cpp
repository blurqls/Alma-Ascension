// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Battle/CNF_PotionBarWidget.h"
#include "UI/Battle/CNF_PotionSlotWidget.h"
#include "Component/CNF_PotionComponent.h"
#include "Data/CNF_PotionDataRow.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Engine/DataTable.h"
#include "GameFramework/Pawn.h"

void UCNF_PotionBarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	EnsureComponentBound();
	RefreshSlots();
}

void UCNF_PotionBarWidget::NativeDestruct()
{
	if (CachedPotionComp.IsValid())
	{
		CachedPotionComp->OnPotionUsed.RemoveDynamic(this, &UCNF_PotionBarWidget::HandlePotionUsed);
		CachedPotionComp->OnPotionEquipped.RemoveDynamic(this, &UCNF_PotionBarWidget::HandlePotionEquipped);
	}

	Super::NativeDestruct();
}

UCNF_PotionComponent* UCNF_PotionBarWidget::GetPotionComponent() const
{
	if (const APawn* Pawn = GetOwningPlayerPawn())
	{
		return Pawn->FindComponentByClass<UCNF_PotionComponent>();
	}
	return nullptr;
}

void UCNF_PotionBarWidget::EnsureComponentBound()
{
	if (!CachedPotionComp.IsValid())
	{
		if (UCNF_PotionComponent* PotionComp = GetPotionComponent())
		{
			CachedPotionComp = PotionComp;
			PotionComp->OnPotionUsed.AddUniqueDynamic(this, &UCNF_PotionBarWidget::HandlePotionUsed);
			PotionComp->OnPotionEquipped.AddUniqueDynamic(this, &UCNF_PotionBarWidget::HandlePotionEquipped);
		}
	}
}

void UCNF_PotionBarWidget::RefreshSlots()
{
	EnsureComponentBound();

	UCNF_PotionComponent* PotionComp = CachedPotionComp.IsValid() ? CachedPotionComp.Get() : GetPotionComponent();
	if (!PotionComp)
	{
		// 컴포넌트가 없으면 보여줄 게 없으니 바 전체를 숨긴다.
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	UCNF_PotionSlotWidget* SlotWidgets[3] = { PotionSlot0, PotionSlot1, PotionSlot2 };
	UDataTable* DataTable = PotionComp->PotionDataTable;

	int32 ActivePotions = 0;
	for (int32 i = 0; i < 3; ++i)
	{
		UCNF_PotionSlotWidget* SlotWidget = SlotWidgets[i];
		if (!SlotWidget)
		{
			continue;
		}

		const FName PotionID = PotionComp->PotionSlots.IsValidIndex(i) ? PotionComp->PotionSlots[i].PotionID : NAME_None;

		UTexture2D* Icon = nullptr;
		if (!PotionID.IsNone() && DataTable)
		{
			if (const FCNF_PotionDataRow* Row = DataTable->FindRow<FCNF_PotionDataRow>(PotionID, TEXT("PotionBarRefresh")))
			{
				Icon = Row->PotionIcon.LoadSynchronous();
				FText EffectText;
				const FText ValText = FText::AsNumber(FMath::RoundToInt(Row->Value));
				switch (Row->EffectType)
				{
				case ECNF_PotionEffectType::Heal:       EffectText = FText::Format(CNFLOC("UI.Potion.Heal", "체력 +{0} HP 즉시 회복"), ValText); break;
				case ECNF_PotionEffectType::Energy:     EffectText = FText::Format(CNFLOC("UI.Potion.Energy", "마나 +{0} 획득"), ValText); break;
				case ECNF_PotionEffectType::Block:      EffectText = FText::Format(CNFLOC("UI.Potion.Block", "방어도 +{0} 획득"), ValText); break;
				case ECNF_PotionEffectType::DebuffWeak: EffectText = FText::Format(CNFLOC("UI.Potion.Weak", "적 전체에 약화 {0}턴 부여"), ValText); break;
				case ECNF_PotionEffectType::Poison:     EffectText = FText::Format(CNFLOC("UI.Potion.Poison", "적 전체에 중독 {0} 부여"), ValText); break;
				case ECNF_PotionEffectType::BombDamage: EffectText = FText::Format(CNFLOC("UI.Potion.Bomb", "적 전체에 폭탄 피해 {0}"), ValText); break;
				case ECNF_PotionEffectType::Resurrect:  EffectText = FText::Format(CNFLOC("UI.Potion.Resurrect", "사망 시 체력 {0}%로 부활"), ValText); break;
				}
				const FString TooltipStr = FString::Printf(TEXT("[%s]\n%s"),
					Row->PotionName.IsEmpty() ? *PotionID.ToString() : *Row->PotionName.ToString(),
					*EffectText.ToString());
				SlotWidget->SetToolTipText(FText::FromString(TooltipStr));
			}
		}
		else
		{
			SlotWidget->SetToolTipText(FText::GetEmpty());
		}

		SlotWidget->SetupSlot(i, PotionID, Icon);

		if (!PotionID.IsNone())
		{
			++ActivePotions;
		}
	}

	// 포션이 하나도 없으면 바 전체를 접는다. 하나 이상이면 그 개수만큼 슬롯이 보인다(빈 슬롯은 접힘).
	SetVisibility(ActivePotions > 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
}

void UCNF_PotionBarWidget::HandlePotionUsed(int32 /*SlotIndex*/)
{
	// 🛡️ UsePotion 시 ClearSlot이 즉시 뒤따라 호출되며 OnPotionEquipped(SlotIndex, NAME_None)가 브로드캐스트되므로,
	// 여기서 중복으로 RefreshSlots() 및 텍스처 동기 로딩(LoadSynchronous)을 2회 연속 실행하지 않도록 스킵
}

void UCNF_PotionBarWidget::HandlePotionEquipped(int32 /*SlotIndex*/, FName /*PotionID*/)
{
	RefreshSlots();
}
