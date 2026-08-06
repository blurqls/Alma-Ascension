// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_EventRoomUI.h"
#include "UI/Dungeon/CNF_EventChoiceButton.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UCNF_EventRoomUI::InitializeEvent(const FCNF_EventDataRow& EventRow)
{
	if (EventNameTextBlock)
	{
		EventNameTextBlock->SetText(EventRow.EventTitle);
	}

	if (EventDescriptionTextBlock)
	{
		EventDescriptionTextBlock->SetAutoWrapText(true);
		EventDescriptionTextBlock->SetText(EventRow.DescriptionText);
	}

	if (EventBackgroundImage)
	{
		if (UTexture2D* Illustration = EventRow.EventIllustration.LoadSynchronous())
		{
			EventBackgroundImage->SetBrushFromTexture(Illustration);
		}
	}

	if (!ButtonBox || !ChoiceButtonClass)
	{
		return;
	}

	ButtonBox->ClearChildren();

	for (int32 i = 0; i < EventRow.Choices.Num(); ++i)
	{
		UCNF_EventChoiceButton* NewChoiceButton = CreateWidget<UCNF_EventChoiceButton>(this, ChoiceButtonClass);
		if (!NewChoiceButton)
		{
			continue;
		}

		NewChoiceButton->ChoiceIndex = i;
		NewChoiceButton->SetChoiceText(EventRow.Choices[i].ChoiceName);
		NewChoiceButton->SetChoiceDescription(EventRow.Choices[i].ChoiceDescription);
		NewChoiceButton->OnEventChoicePicked.AddDynamic(this, &UCNF_EventRoomUI::HandleChoiceButtonClicked);

		if (UVerticalBoxSlot* NewSlot = ButtonBox->AddChildToVerticalBox(NewChoiceButton))
		{
			NewSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
			NewSlot->SetHorizontalAlignment(HAlign_Fill);
			NewSlot->SetPadding(FMargin(0.f, 4.f));
		}
	}
}

void UCNF_EventRoomUI::HandleChoiceButtonClicked(int32 ChoiceIndex)
{
	OnEventChoiceSelected.Broadcast(ChoiceIndex);
}
