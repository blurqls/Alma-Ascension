// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_NodeSelectUI.h"
#include "UI/Dungeon/CNF_EventChoiceButton.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Character/CNF_PlayerController.h"

void UCNF_NodeSelectUI::HandleNodeOptionsReady(TArray<FCNF_NodeOption> Options)
{
	if (Options.IsEmpty())
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	SetVisibility(ESlateVisibility::Visible);

	if (!ButtonBox || !ChoiceButtonClass)
	{
		return;
	}

	ButtonBox->ClearChildren();

	for (const FCNF_NodeOption& Option : Options)
	{
		UCNF_EventChoiceButton* Button = CreateWidget<UCNF_EventChoiceButton>(this, ChoiceButtonClass);
		if (!Button)
		{
			continue;
		}

		Button->ChoiceIndex = Option.OptionIndex;
		Button->SetChoiceText(GetLabelForNodeType(Option.NodeType));
		Button->SetChoiceDescription(FText::GetEmpty());
		Button->OnEventChoicePicked.AddDynamic(this, &UCNF_NodeSelectUI::HandleButtonPicked);

		if (UVerticalBoxSlot* NewSlot = ButtonBox->AddChildToVerticalBox(Button))
		{
			NewSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
			NewSlot->SetHorizontalAlignment(HAlign_Fill);
			NewSlot->SetPadding(FMargin(0.f, 4.f));
		}
	}
}

FText UCNF_NodeSelectUI::GetLabelForNodeType(ECNF_NodeType NodeType) const
{
	switch (NodeType)
	{
	case ECNF_NodeType::Combat: return CombatLabel;
	case ECNF_NodeType::Reward: return RewardLabel;
	case ECNF_NodeType::Event:  return EventLabel;
	default:                    return FText::GetEmpty();
	}
}

void UCNF_NodeSelectUI::HandleButtonPicked(int32 ChoiceIndex)
{
	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		PC->Server_SelectDungeonNode(ChoiceIndex);
	}
}
