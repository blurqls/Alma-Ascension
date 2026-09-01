// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Battle/CNF_RelicSlotWidget.h"
#include "Components/Image.h"

void UCNF_RelicSlotWidget::SetupSlot(FName InRelicID, UTexture2D* InIcon, const FText& InName, const FText& InDescription)
{
	RelicID = InRelicID;

	if (Image_Icon)
	{
		if (InIcon)
		{
			Image_Icon->SetBrushFromTexture(InIcon);
			Image_Icon->SetColorAndOpacity(FLinearColor::White);
			Image_Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			// 아이콘 에셋이 없으면 아이콘만 숨긴다(슬롯 자체는 툴팁을 위해 보임).
			Image_Icon->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	// 마우스를 올리면 뜨는 툴팁: 이름(윗줄) + 설명(아랫줄).
	// 엔진 기본 툴팁이라 위젯을 배치하지 않아도 자동으로 표시된다.
	const FString Name = InName.ToString();
	const FString Desc = InDescription.ToString();
	const FString TooltipText = Desc.IsEmpty() ? Name : FString::Printf(TEXT("%s\n%s"), *Name, *Desc);
	SetToolTipText(FText::FromString(TooltipText));
}
