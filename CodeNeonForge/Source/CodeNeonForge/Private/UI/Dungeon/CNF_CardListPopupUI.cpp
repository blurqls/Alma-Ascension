// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardListPopupUI.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/WrapBox.h"
#include "UI/CNF_CardWidget.h"
#include "Data/CNF_CardDataRow.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

UCNF_CardListPopupUI::UCNF_CardListPopupUI(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FClassFinder<UCNF_CardWidget> CardWidgetFinder(TEXT("/Game/UI/WBP_Card"));
	if (CardWidgetFinder.Succeeded())
	{
		CardWidgetClass = CardWidgetFinder.Class;
	}
}

void UCNF_CardListPopupUI::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Close)
	{
		Btn_Close->OnClicked.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnCloseButtonClicked);
	}
}

void UCNF_CardListPopupUI::NativeDestruct()
{
	if (Btn_Close)
	{
		Btn_Close->OnClicked.RemoveDynamic(this, &UCNF_CardListPopupUI::OnCloseButtonClicked);
	}

	Super::NativeDestruct();
}

void UCNF_CardListPopupUI::OnCloseButtonClicked()
{
	ClosePopup();
}

void UCNF_CardListPopupUI::SetupCardListView(ECNF_CardListViewMode InMode, const TArray<FName>& InCardIDs, UDataTable* InCardDataTable)
{
	FString TitleStr;
	switch (InMode)
	{
	case ECNF_CardListViewMode::MasterDeck:
		TitleStr = TEXT("전체 마스터 덱");
		break;
	case ECNF_CardListViewMode::DrawPile:
		TitleStr = TEXT("뽑을 카드 더미");
		break;
	case ECNF_CardListViewMode::DiscardPile:
		TitleStr = TEXT("버린 카드 더미");
		break;
	case ECNF_CardListViewMode::ExhaustPile:
		TitleStr = TEXT("소멸 카드 목록");
		break;
	}

	if (Text_Title)
	{
		Text_Title->SetText(FText::FromString(TitleStr));
	}

	if (Text_CardCount)
	{
		Text_CardCount->SetText(FText::FromString(FString::Printf(TEXT("(%d장)"), InCardIDs.Num())));
	}

	PopulateCardGrid(InCardIDs, InCardDataTable);
}

void UCNF_CardListPopupUI::PopulateCardGrid(const TArray<FName>& CardIDs, UDataTable* CardDataTable)
{
	if (WrapBox_CardList)
	{
		WrapBox_CardList->ClearChildren();
	}
	if (ScrollBox_CardList)
	{
		ScrollBox_CardList->ClearChildren();
	}

	if (!CardWidgetClass || !CardDataTable)
	{
		return;
	}

	// 카드를 알파벳/ID 순서대로 정렬
	TArray<FName> SortedIDs = CardIDs;
	SortedIDs.Sort([](const FName& A, const FName& B) {
		return A.ToString() < B.ToString();
	});

	for (int32 i = 0; i < SortedIDs.Num(); ++i)
	{
		UCNF_CardWidget* CardWidget = CreateWidget<UCNF_CardWidget>(this, CardWidgetClass);
		if (!CardWidget)
		{
			continue;
		}

		CardWidget->CardID = SortedIDs[i];
		CardWidget->HandIndex = i;
		CardWidget->UpdateCardUI(CardDataTable);
		CardWidget->ResetDragVisualState();

		if (WrapBox_CardList)
		{
			WrapBox_CardList->AddChildToWrapBox(CardWidget);
		}
		else if (ScrollBox_CardList)
		{
			ScrollBox_CardList->AddChild(CardWidget);
		}
	}
}
