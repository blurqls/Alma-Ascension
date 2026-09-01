// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Battle/CNF_RelicBarWidget.h"
#include "UI/Battle/CNF_RelicSlotWidget.h"
#include "Component/CNF_RelicComponent.h"
#include "Data/CNF_RelicDataRow.h"
#include "Components/WrapBox.h"
#include "Engine/DataTable.h"
#include "GameFramework/Pawn.h"

void UCNF_RelicBarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UCNF_RelicComponent* RelicComp = GetRelicComponent())
	{
		CachedRelicComp = RelicComp;
		RelicComp->OnRelicObtained.AddUniqueDynamic(this, &UCNF_RelicBarWidget::HandleRelicObtained);
	}

	RefreshRelics();
}

void UCNF_RelicBarWidget::NativeDestruct()
{
	if (CachedRelicComp.IsValid())
	{
		CachedRelicComp->OnRelicObtained.RemoveDynamic(this, &UCNF_RelicBarWidget::HandleRelicObtained);
	}

	Super::NativeDestruct();
}

UCNF_RelicComponent* UCNF_RelicBarWidget::GetRelicComponent() const
{
	if (const APawn* Pawn = GetOwningPlayerPawn())
	{
		return Pawn->FindComponentByClass<UCNF_RelicComponent>();
	}
	return nullptr;
}

void UCNF_RelicBarWidget::RefreshRelics()
{
	if (!Box_Relics)
	{
		return;
	}

	// 매번 통째로 다시 그린다(획득 개수가 적어 비용 부담 없음).
	Box_Relics->ClearChildren();

	UCNF_RelicComponent* RelicComp = CachedRelicComp.IsValid() ? CachedRelicComp.Get() : GetRelicComponent();
	if (!RelicComp || RelicComp->Relics.Num() == 0)
	{
		// 보유 성유물이 없으면 바 전체를 접는다(안 보이고 자리도 차지 안 함).
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	if (!RelicSlotClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[RelicBar] RelicSlotClass가 지정되지 않았습니다. WBP_RelicBar에서 WBP_RelicSlot을 지정하세요."));
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	UDataTable* DataTable = RelicComp->RelicDataTable;

	for (const FCNF_RelicItem& Item : RelicComp->Relics)
	{
		if (Item.RelicID.IsNone())
		{
			continue;
		}

		UCNF_RelicSlotWidget* SlotWidget = CreateWidget<UCNF_RelicSlotWidget>(this, RelicSlotClass);
		if (!SlotWidget)
		{
			continue;
		}

		UTexture2D* Icon = nullptr;
		FText Name;
		FText Description;
		if (DataTable)
		{
			if (const FCNF_RelicDataRow* Row = DataTable->FindRow<FCNF_RelicDataRow>(Item.RelicID, TEXT("RelicBarRefresh")))
			{
				Icon        = Row->RelicIcon.LoadSynchronous();
				Name        = Row->RelicName;
				Description = Row->Description;
			}
		}

		SlotWidget->SetupSlot(Item.RelicID, Icon, Name, Description);
		Box_Relics->AddChildToWrapBox(SlotWidget);
	}

	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UCNF_RelicBarWidget::HandleRelicObtained(FCNF_RelicItem /*NewRelic*/)
{
	RefreshRelics();
}
