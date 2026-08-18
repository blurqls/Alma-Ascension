#include "UI/Dungeon/CNF_NodeSelectUI.h"
#include "UI/Dungeon/CNF_EventChoiceButton.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Character/CNF_PlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "CodeNeonForge.h"

void UCNF_NodeSelectUI::HandleNodeOptionsReady(TArray<FCNF_NodeOption> Options)
{
	UE_LOG(LogCNF, Log, TEXT("[NodeSelectUI] HandleNodeOptionsReady 수신: Options 수=%d"), Options.Num());

	if (Options.IsEmpty())
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	SetVisibility(ESlateVisibility::Visible);

	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->bShowMouseCursor = true;
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
	}

	if (!ButtonBox && WidgetTree)
	{
		TArray<UWidget*> AllWidgets;
		WidgetTree->GetAllWidgets(AllWidgets);
		for (UWidget* W : AllWidgets)
		{
			if (UVerticalBox* VB = Cast<UVerticalBox>(W))
			{
				ButtonBox = VB;
				UE_LOG(LogCNF, Log, TEXT("[NodeSelectUI] ButtonBox를 WidgetTree에서 자동 탐색 성공: %s"), *VB->GetName());
				break;
			}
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
		UE_LOG(LogCNF, Error, TEXT("[NodeSelectUI] ButtonBox(%s) 또는 ChoiceButtonClass(%s)가 null - 선택지 버튼 생성 실패!"),
			ButtonBox ? *ButtonBox->GetName() : TEXT("Null"),
			ChoiceButtonClass ? *ChoiceButtonClass->GetName() : TEXT("Null"));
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
		Button->OnEventChoicePicked.RemoveDynamic(this, &UCNF_NodeSelectUI::HandleButtonPicked);
		Button->OnEventChoicePicked.AddUniqueDynamic(this, &UCNF_NodeSelectUI::HandleButtonPicked);

		if (UVerticalBoxSlot* NewSlot = ButtonBox->AddChildToVerticalBox(Button))
		{
			NewSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
			NewSlot->SetHorizontalAlignment(HAlign_Fill);
			NewSlot->SetPadding(FMargin(0.f, 4.f));
		}
		UE_LOG(LogCNF, Log, TEXT("[NodeSelectUI] 선택지 버튼 생성 완료: Index=%d, Type=%d, Text=%s"),
			Option.OptionIndex, (int32)Option.NodeType, *GetLabelForNodeType(Option.NodeType).ToString());
	}
}

FText UCNF_NodeSelectUI::GetLabelForNodeType(ECNF_NodeType NodeType) const
{
	switch (NodeType)
	{
	case ECNF_NodeType::Combat:   return CombatLabel;
	case ECNF_NodeType::Event:    return EventLabel;
	case ECNF_NodeType::Shop:     return ShopLabel;
	case ECNF_NodeType::Campfire: return CampfireLabel;
	case ECNF_NodeType::Reward:   return RewardLabel;
	default:                      return FText::GetEmpty();
	}
}

void UCNF_NodeSelectUI::HandleButtonPicked(int32 ChoiceIndex)
{
	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		PC->Server_SelectDungeonNode(ChoiceIndex);
	}
}
