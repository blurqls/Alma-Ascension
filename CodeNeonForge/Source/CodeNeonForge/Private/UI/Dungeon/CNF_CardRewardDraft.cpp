// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardRewardDraft.h"
#include "Core/CNF_GameInstance.h"
#include "UI/CNF_CardWidget.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "CodeNeonForge.h"

void UCNF_CardRewardDraft::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Skip)
	{
		Btn_Skip->OnClicked.AddDynamic(this, &UCNF_CardRewardDraft::OnSkipButtonClicked);
	}

	if (Text_Title)
	{
		Text_Title->SetText(FText::FromString(TEXT("카드 보상을 선택하세요")));
	}
}

void UCNF_CardRewardDraft::SetupRewardCards(const TArray<FName>& InCardOptions)
{
	if (!CardDraftContainer)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CardRewardDraft] CardDraftContainer가 null"));
		return;
	}

	CardDraftContainer->ClearChildren();

	for (int32 i = 0; i < InCardOptions.Num(); ++i)
	{
		const FName CardID = InCardOptions[i];
		if (CardID.IsNone())
		{
			continue;
		}

		if (CardWidgetClass)
		{
			UUserWidget* CreatedWidget = CreateWidget<UUserWidget>(this, CardWidgetClass);
			if (UCNF_CardWidget* CardWidget = Cast<UCNF_CardWidget>(CreatedWidget))
			{
				CardWidget->CardID = CardID;
				CardWidget->HandIndex = i;
				CardWidget->UpdateCardUI(CardDataTable);
				CardDraftContainer->AddChild(CardWidget);
			}
			else if (CreatedWidget)
			{
				CardDraftContainer->AddChild(CreatedWidget);
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[CardRewardDraft] 보상 카드 %d장 화면 배치 완료"), InCardOptions.Num());
}

void UCNF_CardRewardDraft::SelectCard(FName ChosenCardID)
{
	if (ChosenCardID.IsNone())
	{
		return;
	}

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->AddCardToDeck(ChosenCardID);
		UE_LOG(LogCNF, Log, TEXT("[CardRewardDraft] 보상 카드 덱에 추가 완료: %s (현재 덱 크기: %d장)"),
			*ChosenCardID.ToString(), GI->MasterDeckCardIDs.Num());
	}

	OnCardRewardSelected.Broadcast(ChosenCardID);
	ClosePopup();
}

void UCNF_CardRewardDraft::OnSkipButtonClicked()
{
	UE_LOG(LogCNF, Log, TEXT("[CardRewardDraft] 카드 보상 건너뛰기(SKIP)"));
	OnCardRewardSkipped.Broadcast();
	ClosePopup();
}

UCNF_GameInstance* UCNF_CardRewardDraft::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}
