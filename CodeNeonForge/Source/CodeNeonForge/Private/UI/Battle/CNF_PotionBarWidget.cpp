// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Battle/CNF_PotionBarWidget.h"
#include "UI/Battle/CNF_PotionSlotWidget.h"
#include "Component/CNF_PotionComponent.h"
#include "Data/CNF_PotionDataRow.h"
#include "Engine/DataTable.h"
#include "GameFramework/Pawn.h"

void UCNF_PotionBarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UCNF_PotionComponent* PotionComp = GetPotionComponent())
	{
		CachedPotionComp = PotionComp;
		PotionComp->OnPotionUsed.AddUniqueDynamic(this, &UCNF_PotionBarWidget::HandlePotionUsed);
		PotionComp->OnPotionEquipped.AddUniqueDynamic(this, &UCNF_PotionBarWidget::HandlePotionEquipped);
	}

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

void UCNF_PotionBarWidget::RefreshSlots()
{
	UCNF_PotionComponent* PotionComp = CachedPotionComp.IsValid() ? CachedPotionComp.Get() : GetPotionComponent();
	if (!PotionComp)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PotionBar] PotionComponent를 못 찾음 → 슬롯 갱신 안 됨(클릭도 무반응). 플레이어 폰에 컴포넌트가 있는지 확인."));
		return;
	}

	UCNF_PotionSlotWidget* SlotWidgets[3] = { PotionSlot0, PotionSlot1, PotionSlot2 };
	UDataTable* DataTable = PotionComp->PotionDataTable;

	UE_LOG(LogTemp, Warning, TEXT("[PotionBar] Refresh. PotionDataTable=%s, 슬롯위젯 바인딩=[%s,%s,%s]"),
		DataTable ? *DataTable->GetName() : TEXT("NULL(미지정!)"),
		PotionSlot0 ? TEXT("O") : TEXT("X"), PotionSlot1 ? TEXT("O") : TEXT("X"), PotionSlot2 ? TEXT("O") : TEXT("X"));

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
			}
		}

		UE_LOG(LogTemp, Warning, TEXT("[PotionBar]  슬롯 %d: PotionID=%s, 아이콘=%s"),
			i, *PotionID.ToString(), Icon ? TEXT("로드OK") : TEXT("NULL(행없음/DataTable없음/아이콘미지정)"));

		SlotWidget->SetupSlot(i, PotionID, Icon);
	}
}

void UCNF_PotionBarWidget::HandlePotionUsed(int32 /*SlotIndex*/)
{
	RefreshSlots();
}

void UCNF_PotionBarWidget::HandlePotionEquipped(int32 /*SlotIndex*/, FName /*PotionID*/)
{
	RefreshSlots();
}
