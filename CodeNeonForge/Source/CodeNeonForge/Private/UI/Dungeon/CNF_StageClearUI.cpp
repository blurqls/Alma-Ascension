// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_StageClearUI.h"
#include "UI/Dungeon/CNF_EventChoiceButton.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Character/CNF_PlayerController.h"
#include "CodeNeonForge.h"

void UCNF_StageClearUI::NativeDestruct()
{
	if (ButtonBox)
	{
		for (UWidget* Child : ButtonBox->GetAllChildren())
		{
			if (UCNF_EventChoiceButton* ChoiceBtn = Cast<UCNF_EventChoiceButton>(Child))
			{
				ChoiceBtn->OnEventChoicePicked.RemoveDynamic(this, &UCNF_StageClearUI::HandleButtonPicked);
			}
		}
		ButtonBox->ClearChildren();
	}

	Super::NativeDestruct();
}

void UCNF_StageClearUI::OnLanguageRefreshed_Implementation()
{
	// UI가 떠있지 않으면(전체 클리어 등) 갱신할 것이 없다.
	if (GetVisibility() == ESlateVisibility::Collapsed)
	{
		return;
	}

	// 선택지 라벨을 현재 언어로 다시 평가한 뒤 버튼을 재구성한다(표시 중이면 항상 비-최종 상태).
	NextStageLabel = CNFLOC("UI.StageClear.NextStage", "다음 스테이지로 진행");
	ReturnToHallLabel = CNFLOC("UI.StageClear.ReturnHall", "진행 저장 후 Hall로 복귀");
	HandleStageCleared(0, false);
}

void UCNF_StageClearUI::HandleStageCleared(int32 ClearedStageIndex, bool bIsFinalStage)
{
	// 전체 클리어(마지막 스테이지)는 선택지 없이 GameMode/NodeManager 가 자동으로 Hall 로 이동시키므로
	// 이 선택 UI는 띄우지 않는다.
	if (bIsFinalStage)
	{
		UE_LOG(LogCNF, Log, TEXT("[StageClearUI] 전체 클리어(Stage=%d) - 선택 UI 없이 자동 진행"), ClearedStageIndex);
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[StageClearUI] Stage=%d 클리어 - 선택 UI 표시"), ClearedStageIndex);
	SetVisibility(ESlateVisibility::Visible);

	// 🛡️ 보상 화면 활성화 시 마우스 커서 강제 노출 및 GameAndUI 입력 모드 설정 (커서 상실 소프트락 방어)
	if (APlayerController* PC = GetOwningPlayer())
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}

	if (!ButtonBox || !ChoiceButtonClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[StageClearUI] ButtonBox 또는 ChoiceButtonClass 미설정"));
		return;
	}

	for (UWidget* Child : ButtonBox->GetAllChildren())
	{
		if (UCNF_EventChoiceButton* ChoiceBtn = Cast<UCNF_EventChoiceButton>(Child))
		{
			ChoiceBtn->OnEventChoicePicked.RemoveDynamic(this, &UCNF_StageClearUI::HandleButtonPicked);
		}
	}
	ButtonBox->ClearChildren();
	ButtonBox->SetIsEnabled(true);

	AddChoiceButton(0, NextStageLabel);
	AddChoiceButton(1, ReturnToHallLabel);
}

void UCNF_StageClearUI::AddChoiceButton(int32 Index, const FText& Label)
{
	UCNF_EventChoiceButton* Button = CreateWidget<UCNF_EventChoiceButton>(this, ChoiceButtonClass);
	if (!Button)
	{
		return;
	}

	Button->ChoiceIndex = Index;
	Button->SetChoiceText(Label);
	Button->SetChoiceDescription(FText::GetEmpty());
	Button->OnEventChoicePicked.RemoveDynamic(this, &UCNF_StageClearUI::HandleButtonPicked);
	Button->OnEventChoicePicked.AddUniqueDynamic(this, &UCNF_StageClearUI::HandleButtonPicked);

	if (UVerticalBoxSlot* NewSlot = ButtonBox->AddChildToVerticalBox(Button))
	{
		NewSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
		NewSlot->SetHorizontalAlignment(HAlign_Fill);
		NewSlot->SetPadding(FMargin(0.f, 4.f));
	}
}

void UCNF_StageClearUI::HandleButtonPicked(int32 ChoiceIndex)
{
	// 🛡️ 더블클릭/연타로 인한 다중 Server RPC 전송 및 중복 스테이지 전환 방어
	if (ButtonBox && !ButtonBox->GetIsEnabled())
	{
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[StageClearUI] 선택: Index=%d"), ChoiceIndex);

	if (ButtonBox)
	{
		ButtonBox->SetIsEnabled(false);
	}

	SetVisibility(ESlateVisibility::Collapsed);

	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		if (ChoiceIndex == 0)
		{
			PC->Server_ChooseNextStage();
		}
		else
		{
			PC->Server_ChooseReturnToHall();
		}
	}
}
