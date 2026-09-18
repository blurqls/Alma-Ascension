// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Battle/CNF_RelicSlotWidget.h"
#include "CodeNeonForge.h"
#include "UI/Battle/CNF_RelicBarWidget.h"
#include "Components/Image.h"

void UCNF_RelicSlotWidget::SetupSlot(FName InRelicID, UTexture2D* InIcon, const FText& InName, const FText& InDescription)
{
	RelicID = InRelicID;

	// hover 설명 패널에 넘길 값들을 캐싱해 둔다.
	CachedIcon        = InIcon;
	CachedName        = InName;
	CachedDescription = InDescription;

	if (Image_Icon)
	{
		if (InIcon)
		{
			Image_Icon->SetBrushFromTexture(InIcon);
			Image_Icon->SetColorAndOpacity(FLinearColor::White);
			// 아이콘 자체는 hit-test 대상에서 빼고(슬롯이 hover를 받도록) 표시만 한다.
			Image_Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			// 아이콘 에셋이 없으면 아이콘만 숨긴다(슬롯 자체는 hover를 위해 보임).
			Image_Icon->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	// 슬롯 루트를 hit-test 가능하게 만들어 마우스 enter/leave가 확실히 들어오게 한다.
	SetVisibility(ESlateVisibility::Visible);
}

void UCNF_RelicSlotWidget::SetOwnerBar(UCNF_RelicBarWidget* InBar)
{
	OwnerBar = InBar;
}

void UCNF_RelicSlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	UE_LOG(LogCNF, Verbose, TEXT("[RelicSlot] MouseEnter: RelicID=%s, OwnerBar=%s"),
		*RelicID.ToString(), OwnerBar.IsValid() ? TEXT("valid") : TEXT("NULL"));

	if (OwnerBar.IsValid())
	{
		OwnerBar->ShowRelicDescription(InGeometry, CachedName, CachedDescription, CachedIcon);
	}
}

void UCNF_RelicSlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	UE_LOG(LogCNF, Verbose, TEXT("[RelicSlot] MouseLeave: RelicID=%s"), *RelicID.ToString());

	if (OwnerBar.IsValid())
	{
		OwnerBar->HideRelicDescription();
	}
}
