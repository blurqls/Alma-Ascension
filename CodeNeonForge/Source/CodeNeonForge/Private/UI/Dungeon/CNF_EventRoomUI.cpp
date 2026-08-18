// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_EventRoomUI.h"
#include "UI/Dungeon/CNF_EventChoiceButton.h"
#include "CodeNeonForge.h"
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

	if (!ChoiceButtonClass)
	{
		ChoiceButtonClass = StaticLoadClass(UCNF_EventChoiceButton::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_EventChoiceButton.WBP_EventChoiceButton_C"));
		if (!ChoiceButtonClass)
		{
			ChoiceButtonClass = UCNF_EventChoiceButton::StaticClass();
		}
	}

	if (!ButtonBox || !ChoiceButtonClass)
	{
		return;
	}

	ButtonBox->SetIsEnabled(true);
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
		NewChoiceButton->OnEventChoicePicked.AddUniqueDynamic(this, &UCNF_EventRoomUI::HandleChoiceButtonClicked);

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
	UE_LOG(LogCNF, Log, TEXT("[EventRoomUI] 선택지 버튼 클릭 수신: ChoiceIndex=%d"), ChoiceIndex);
	if (ButtonBox)
	{
		ButtonBox->SetIsEnabled(false);
	}
	OnEventChoiceSelected.Broadcast(ChoiceIndex);
}
