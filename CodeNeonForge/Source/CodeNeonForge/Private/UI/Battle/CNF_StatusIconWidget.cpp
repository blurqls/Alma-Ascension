// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Battle/CNF_StatusIconWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UCNF_StatusIconWidget::SetupIcon(UTexture2D* IconTexture, int32 Value, bool bShowValue)
{
	if (Icon && IconTexture)
	{
		Icon->SetBrushFromTexture(IconTexture);
	}

	if (ValueText)
	{
		if (bShowValue)
		{
			ValueText->SetText(FText::AsNumber(Value));
			ValueText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			ValueText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}
