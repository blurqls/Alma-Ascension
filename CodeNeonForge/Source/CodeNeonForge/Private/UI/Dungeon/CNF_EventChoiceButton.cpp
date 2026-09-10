// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_EventChoiceButton.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void UCNF_EventChoiceButton::NativeConstruct()
{
	Super::NativeConstruct();

	if (ChoiceButton)
	{
		ChoiceButton->OnClicked.RemoveAll(this);
		ChoiceButton->OnClicked.AddDynamic(this, &UCNF_EventChoiceButton::HandleClicked);
	}
}

void UCNF_EventChoiceButton::NativeDestruct()
{
	if (ChoiceButton)
	{
		ChoiceButton->OnClicked.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UCNF_EventChoiceButton::SetChoiceText(const FText& InText)
{
	if (ChoiceNameText)
	{
		ChoiceNameText->SetAutoWrapText(true);
		ChoiceNameText->SetText(InText);
	}
}

void UCNF_EventChoiceButton::SetChoiceDescription(const FText& InText)
{
	if (ChoiceDescriptionText)
	{
		ChoiceDescriptionText->SetAutoWrapText(true);
		ChoiceDescriptionText->SetText(InText);
	}
}

void UCNF_EventChoiceButton::HandleClicked()
{
	if (ChoiceButton)
	{
		ChoiceButton->SetIsEnabled(false);
	}

	OnEventChoicePicked.Broadcast(ChoiceIndex);
}
