// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_EventRoomUI.h"
#include "UI/Dungeon/CNF_EventChoiceButton.h"
#include "CodeNeonForge.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/CNF_GameInstance.h"

namespace
{
	// 확인/재도전 버튼도 기존 선택지 버튼(UCNF_EventChoiceButton)을 그대로 재사용하기 위한 구분용 인덱스.
	// 실제 선택지 인덱스는 항상 0 이상이라 음수와 겹치지 않는다.
	constexpr int32 ResultConfirmChoiceIndex = -1;
	constexpr int32 ResultRetryChoiceIndex = -2;

	// 데이터테이블 그리드 에디터에서 실제 개행을 입력하기 어려워, 리터럴 "\n"(백슬래시+n 두 글자)으로
	// 대신 입력된 줄바꿈을 표시 직전에 실제 개행 문자로 변환한다.
	FText ConvertLiteralNewlines(const FText& InText)
	{
		FString Str = InText.ToString();
		if (!Str.Contains(TEXT("\\n")))
		{
			return InText;
		}

		Str.ReplaceInline(TEXT("\\n"), TEXT("\n"));
		return FText::FromString(Str);
	}
}

void UCNF_EventRoomUI::InitializeEvent(const FCNF_EventDataRow& EventRow)
{
	if (EventNameTextBlock)
	{
		EventNameTextBlock->SetText(EventRow.EventTitle);
	}

	if (EventDescriptionTextBlock)
	{
		EventDescriptionTextBlock->SetAutoWrapText(true);
		EventDescriptionTextBlock->SetText(ConvertLiteralNewlines(EventRow.DescriptionText));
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

	int32 CurrentPlayerGold = 0;
	int32 CurrentBabelFloor = 1;
	if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
	{
		CurrentPlayerGold = GI->PlayerGold;
		CurrentBabelFloor = GI->CurrentBabelFloor;
	}

	for (int32 i = 0; i < EventRow.Choices.Num(); ++i)
	{
		UCNF_EventChoiceButton* NewChoiceButton = CreateWidget<UCNF_EventChoiceButton>(this, ChoiceButtonClass);
		if (!NewChoiceButton)
		{
			continue;
		}

		const FCNF_EventChoice& Choice = EventRow.Choices[i];

		// 카드 설명({damage}/{block} 등)과 동일한 방식: {chance}/{gold}/{hp} 등을 선택지 데이터 값으로 자동 치환
		FFormatNamedArguments DescArgs;
		DescArgs.Add(TEXT("chance"), FText::AsNumber(FMath::RoundToInt(Choice.SuccessChance * 100.f)));
		DescArgs.Add(TEXT("gold"), FText::AsNumber(FMath::Abs(Choice.GoldDelta)));
		const float FloorScaledHealthDelta = Choice.HealthDelta + Choice.PerFloorHealthDeltaIncrease * FMath::Max(0, CurrentBabelFloor - 1);
		DescArgs.Add(TEXT("hp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(FloorScaledHealthDelta))));
		DescArgs.Add(TEXT("maxhp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(Choice.MaxHealthDelta))));
		DescArgs.Add(TEXT("cards"), FText::AsNumber(Choice.CardRemoveCount));
		DescArgs.Add(TEXT("relics"), FText::AsNumber(Choice.RelicRemoveCount));
		DescArgs.Add(TEXT("failhp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(Choice.FailureOutcome.HealthDelta))));
		DescArgs.Add(TEXT("failgold"), FText::AsNumber(FMath::Abs(Choice.FailureOutcome.GoldDelta)));
		DescArgs.Add(TEXT("wager"), FText::AsNumber(CurrentPlayerGold));

		NewChoiceButton->ChoiceIndex = i;
		NewChoiceButton->SetChoiceText(Choice.ChoiceName);
		NewChoiceButton->SetChoiceDescription(ConvertLiteralNewlines(FText::Format(Choice.ChoiceDescription, DescArgs)));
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
	if (ChoiceIndex == ResultConfirmChoiceIndex)
	{
		UE_LOG(LogCNF, Log, TEXT("[EventRoomUI] 결과 화면 확인 버튼 클릭"));
		OnEventResultConfirmed.Broadcast();
		return;
	}

	if (ChoiceIndex == ResultRetryChoiceIndex)
	{
		UE_LOG(LogCNF, Log, TEXT("[EventRoomUI] 결과 화면 재도전 버튼 클릭"));
		OnEventResultRetryRequested.Broadcast();
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[EventRoomUI] 선택지 버튼 클릭 수신: ChoiceIndex=%d"), ChoiceIndex);
	if (ButtonBox)
	{
		ButtonBox->SetIsEnabled(false);
	}
	OnEventChoiceSelected.Broadcast(ChoiceIndex);
}

void UCNF_EventRoomUI::ShowResult(const FText& ResultText, bool bCanRetry)
{
	// 새 위젯 없이 기존 EventDescriptionTextBlock에 결과 텍스트를 띄우고,
	// ButtonBox를 "확인"(+ 재도전 가능하면 "재도전") 선택지 버튼으로 재구성한다.
	if (EventDescriptionTextBlock)
	{
		EventDescriptionTextBlock->SetAutoWrapText(true);
		EventDescriptionTextBlock->SetText(ConvertLiteralNewlines(ResultText));
	}

	if (!ButtonBox || !ChoiceButtonClass)
	{
		OnEventResultConfirmed.Broadcast();
		return;
	}

	ButtonBox->SetIsEnabled(true);
	ButtonBox->ClearChildren();

	if (UCNF_EventChoiceButton* ConfirmButton = CreateWidget<UCNF_EventChoiceButton>(this, ChoiceButtonClass))
	{
		ConfirmButton->ChoiceIndex = ResultConfirmChoiceIndex;
		ConfirmButton->SetChoiceText(FText::FromString(TEXT("확인")));
		ConfirmButton->SetChoiceDescription(FText::GetEmpty());
		ConfirmButton->OnEventChoicePicked.AddUniqueDynamic(this, &UCNF_EventRoomUI::HandleChoiceButtonClicked);

		if (UVerticalBoxSlot* NewSlot = ButtonBox->AddChildToVerticalBox(ConfirmButton))
		{
			NewSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
			NewSlot->SetHorizontalAlignment(HAlign_Fill);
			NewSlot->SetPadding(FMargin(0.f, 4.f));
		}
	}

	if (bCanRetry)
	{
		if (UCNF_EventChoiceButton* RetryButton = CreateWidget<UCNF_EventChoiceButton>(this, ChoiceButtonClass))
		{
			RetryButton->ChoiceIndex = ResultRetryChoiceIndex;
			RetryButton->SetChoiceText(FText::FromString(TEXT("재도전")));
			RetryButton->SetChoiceDescription(FText::GetEmpty());
			RetryButton->OnEventChoicePicked.AddUniqueDynamic(this, &UCNF_EventRoomUI::HandleChoiceButtonClicked);

			if (UVerticalBoxSlot* NewSlot = ButtonBox->AddChildToVerticalBox(RetryButton))
			{
				NewSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
				NewSlot->SetHorizontalAlignment(HAlign_Fill);
				NewSlot->SetPadding(FMargin(0.f, 4.f));
			}
		}
	}
}
