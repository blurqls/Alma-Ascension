// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_EventRoomUI.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "UI/Dungeon/CNF_EventChoiceButton.h"
#include "UI/Dungeon/CNF_DungeonStatusBar.h"
#include "CodeNeonForge.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/PanelWidget.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/OverlaySlot.h"
#include "Blueprint/WidgetTree.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"

UCNF_EventRoomUI::UCNF_EventRoomUI(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FClassFinder<UCNF_EventChoiceButton> ChoiceBtnFinder(TEXT("/Game/UI/Dungeon/WBP_EventChoiceButton"));
	if (ChoiceBtnFinder.Succeeded())
	{
		ChoiceButtonClass = ChoiceBtnFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_DungeonStatusBar> StatusBarFinder(TEXT("/Game/UI/Dungeon/WBP_DungeonStatusBar"));
	if (StatusBarFinder.Succeeded())
	{
		DungeonStatusBarClass = StatusBarFinder.Class;
	}
}

namespace
{
	// 확인/재도전 버튼도 기존 선택지 버튼(UCNF_EventChoiceButton)을 그대로 재사용하기 위한 구분용 인덱스.
	// 실제 선택지 인덱스는 항상 0 이상이라 음수와 겹치지 않는다.
	constexpr int32 ResultConfirmChoiceIndex = -1;
	constexpr int32 ResultRetryChoiceIndex = -2;
	constexpr int32 LeaveEventChoiceIndex = -3;

	// 선택지의 고정 골드 및 체력 비용을 감당할 수 있는지 확인.
	// - bWagerAllGold(전재산 도박)는 있는 만큼만 거는 방식이라 항상 선택 가능(0골드면 EventManager가 자동 실패 처리).
	// - 그 외에는 GoldDelta(확정 지불형)와 FailureOutcome.GoldDelta(도박형 실패 시 손실)중 음수인 쪽의
	//   절댓값을 "필요 금액"으로 보고, 현재 골드가 그보다 적으면 선택 불가로 취급한다.
	// - 확정 체력 소모(HealthDelta < 0)의 경우, 소모 후 체력이 0 이하로 떨어지면(사망) 선택 불가(최소 1 HP 생존 필요).
	// - 최대 체력 감소(MaxHealthDelta < 0)의 경우, 최대 체력이 0 이하가 되면 선택 불가.
	bool CanAffordChoice(const FCNF_EventChoice& Choice, int32 CurrentGold, float CurrentHealth, int32 CurrentFloor)
	{
		if (!Choice.bWagerAllGold)
		{
			int32 RequiredGold = 0;
			if (Choice.GoldDelta < 0)
			{
				RequiredGold = FMath::Max(RequiredGold, -Choice.GoldDelta);
			}
			if (Choice.FailureOutcome.GoldDelta < 0)
			{
				RequiredGold = FMath::Max(RequiredGold, -Choice.FailureOutcome.GoldDelta);
			}

			if (CurrentGold < RequiredGold)
			{
				return false;
			}
		}

		const float FloorScaledHealthDelta = Choice.HealthDelta + Choice.PerFloorHealthDeltaIncrease * (FMath::Max(0, CurrentFloor - 1) / 10);
		if (FloorScaledHealthDelta < 0.f && CurrentHealth <= -FloorScaledHealthDelta)
		{
			return false;
		}

		if (Choice.MaxHealthDelta < 0.f && CurrentHealth + Choice.MaxHealthDelta <= 0.f)
		{
			return false;
		}

		return true;
	}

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

	// MaxHealthDelta가 있으면 로컬라이즈된 한 줄을 새 줄로 덧붙인다. 기존에 작성된 BaseText 내용은 건드리지 않는다.
	FText AppendMaxHealthDeltaLine(const FText& BaseText, float MaxHealthDelta)
	{
		if (MaxHealthDelta == 0.f)
		{
			return BaseText;
		}

		FFormatNamedArguments Args;
		Args.Add(TEXT("maxhp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(MaxHealthDelta))));

		const FText LineFormat = MaxHealthDelta > 0.f
			? CNFLOC("UI.Event.MaxHealthIncrease", "최대 체력 {maxhp} 증가")
			: CNFLOC("UI.Event.MaxHealthDecrease", "최대 체력 {maxhp} 감소");

		return FText::FromString(BaseText.ToString() + TEXT("\n") + FText::Format(LineFormat, Args).ToString());
	}
}

void UCNF_EventRoomUI::NativeConstruct()
{
	Super::NativeConstruct();

	if (!WBP_DungeonStatusBar && WidgetTree)
	{
		TArray<UWidget*> AllWidgets;
		WidgetTree->GetAllWidgets(AllWidgets);
		for (UWidget* W : AllWidgets)
		{
			if (UCNF_DungeonStatusBar* SB = Cast<UCNF_DungeonStatusBar>(W))
			{
				WBP_DungeonStatusBar = SB;
				break;
			}
		}

		if (!WBP_DungeonStatusBar && DungeonStatusBarClass)
		{
			WBP_DungeonStatusBar = WidgetTree->ConstructWidget<UCNF_DungeonStatusBar>(DungeonStatusBarClass, FName("DynamicEventDungeonStatusBar"));
			if (WBP_DungeonStatusBar)
			{
				if (UPanelWidget* RootPanel = Cast<UPanelWidget>(WidgetTree->RootWidget))
				{
					RootPanel->AddChild(WBP_DungeonStatusBar);
				}
			}
		}
	}

	if (WBP_DungeonStatusBar)
	{
		WBP_DungeonStatusBar->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		WBP_DungeonStatusBar->RefreshGoldAndFloorText();

		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(WBP_DungeonStatusBar->Slot))
		{
			CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f)); // Top-Stretch (가로 100% 자동 반응형)
			CanvasSlot->SetOffsets(FMargin(0.0f, 0.0f, 0.0f, 80.0f)); // Left:0, Top:0, Right:0, Bottom/Height:80
			CanvasSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		}
		else if (UOverlaySlot* OverlaySlot = Cast<UOverlaySlot>(WBP_DungeonStatusBar->Slot))
		{
			OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
			OverlaySlot->SetVerticalAlignment(VAlign_Top);
		}
	}
}

void UCNF_EventRoomUI::NativeDestruct()
{
	if (WBP_DungeonStatusBar && WBP_DungeonStatusBar->GetName().Contains(TEXT("DynamicEventDungeonStatusBar")))
	{
		WBP_DungeonStatusBar->RemoveFromParent();
		WBP_DungeonStatusBar = nullptr;
	}

	if (ButtonBox)
	{
		for (UWidget* Child : ButtonBox->GetAllChildren())
		{
			if (UCNF_EventChoiceButton* ChoiceBtn = Cast<UCNF_EventChoiceButton>(Child))
			{
				ChoiceBtn->OnEventChoicePicked.RemoveAll(this);
			}
		}
		ButtonBox->ClearChildren();
	}

	Super::NativeDestruct();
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
		UE_LOG(LogCNF, Warning, TEXT("[EventRoomUI] ChoiceButtonClass가 지정되지 않아 기본 C++ 클래스로 폴백합니다."));
		ChoiceButtonClass = UCNF_EventChoiceButton::StaticClass();
	}

	if (!ButtonBox || !ChoiceButtonClass)
	{
		return;
	}

	ButtonBox->SetIsEnabled(true);
	ButtonBox->ClearChildren();

	int32 CurrentPlayerGold = 0;
	int32 CurrentBabelFloor = 1;
	float CurrentPlayerHealth = 100.0f;
	if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
	{
		CurrentPlayerGold = GI->PlayerGold;
		CurrentBabelFloor = GI->CurrentBabelFloor;
		CurrentPlayerHealth = GI->PlayerCurrentHP;
	}
	if (APawn* Pawn = GetOwningPlayerPawn())
	{
		if (ACNF_CharacterBase* Char = Cast<ACNF_CharacterBase>(Pawn))
		{
			if (UAbilitySystemComponent* ASC = Char->GetAbilitySystemComponent())
			{
				CurrentPlayerHealth = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			}
		}
	}

	bool bAnyAffordableChoice = false;

	for (int32 i = 0; i < EventRow.Choices.Num(); ++i)
	{
		UCNF_EventChoiceButton* NewChoiceButton = CreateWidget<UCNF_EventChoiceButton>(this, ChoiceButtonClass);
		if (!NewChoiceButton)
		{
			continue;
		}

		const FCNF_EventChoice& Choice = EventRow.Choices[i];
		const bool bAffordable = CanAffordChoice(Choice, CurrentPlayerGold, CurrentPlayerHealth, CurrentBabelFloor);
		bAnyAffordableChoice |= bAffordable;

		// 카드 설명({damage}/{block} 등)과 동일한 방식: {chance}/{gold}/{hp} 등을 선택지 데이터 값으로 자동 치환
		FFormatNamedArguments DescArgs;
		DescArgs.Add(TEXT("chance"), FText::AsNumber(FMath::RoundToInt(Choice.SuccessChance * 100.f)));
		DescArgs.Add(TEXT("gold"), FText::AsNumber(FMath::Abs(Choice.GoldDelta)));
		const float FloorScaledHealthDelta = Choice.HealthDelta + Choice.PerFloorHealthDeltaIncrease * (FMath::Max(0, CurrentBabelFloor - 1) / 10);
		DescArgs.Add(TEXT("hp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(FloorScaledHealthDelta))));
		DescArgs.Add(TEXT("maxhp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(Choice.MaxHealthDelta))));
		DescArgs.Add(TEXT("cards"), FText::AsNumber(Choice.CardRemoveCount));
		DescArgs.Add(TEXT("relics"), FText::AsNumber(Choice.RelicRemoveCount));
		DescArgs.Add(TEXT("failhp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(Choice.FailureOutcome.HealthDelta))));
		DescArgs.Add(TEXT("failgold"), FText::AsNumber(FMath::Abs(Choice.FailureOutcome.GoldDelta)));
		DescArgs.Add(TEXT("wager"), FText::AsNumber(CurrentPlayerGold));

		NewChoiceButton->ChoiceIndex = i;
		NewChoiceButton->SetChoiceText(Choice.ChoiceName);
		const FText FormattedDescription = AppendMaxHealthDeltaLine(FText::Format(Choice.ChoiceDescription, DescArgs), Choice.MaxHealthDelta);
		NewChoiceButton->SetChoiceDescription(ConvertLiteralNewlines(FormattedDescription));
		NewChoiceButton->OnEventChoicePicked.AddUniqueDynamic(this, &UCNF_EventRoomUI::HandleChoiceButtonClicked);
		NewChoiceButton->SetIsEnabled(bAffordable);

		if (UVerticalBoxSlot* NewSlot = ButtonBox->AddChildToVerticalBox(NewChoiceButton))
		{
			NewSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
			NewSlot->SetHorizontalAlignment(HAlign_Fill);
			NewSlot->SetPadding(FMargin(0.f, 4.f));
		}
	}

	// 골드 부족으로 선택 가능한 선택지가 하나도 없으면(전부 비활성화), 이벤트에 갇히지 않도록
	// "떠나기" 버튼을 추가해 아무 보상/페널티 없이 이벤트를 종료할 수 있게 한다.
	if (!bAnyAffordableChoice && EventRow.Choices.Num() > 0)
	{
		if (UCNF_EventChoiceButton* LeaveButton = CreateWidget<UCNF_EventChoiceButton>(this, ChoiceButtonClass))
		{
			LeaveButton->ChoiceIndex = LeaveEventChoiceIndex;
			LeaveButton->SetChoiceText(CNFLOC("UI.Event.Leave", "이 자리를 떠난다"));
			LeaveButton->SetChoiceDescription(FText::GetEmpty());
			LeaveButton->OnEventChoicePicked.AddUniqueDynamic(this, &UCNF_EventRoomUI::HandleChoiceButtonClicked);

			if (UVerticalBoxSlot* NewSlot = ButtonBox->AddChildToVerticalBox(LeaveButton))
			{
				NewSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
				NewSlot->SetHorizontalAlignment(HAlign_Fill);
				NewSlot->SetPadding(FMargin(0.f, 4.f));
			}
		}
	}
}

void UCNF_EventRoomUI::HandleChoiceButtonClicked(int32 ChoiceIndex)
{
	if (ChoiceIndex == ResultConfirmChoiceIndex)
	{
		UE_LOG(LogCNF, Log, TEXT("[EventRoomUI] 결과 화면 확인 버튼 클릭"));
		if (ButtonBox)
		{
			ButtonBox->SetIsEnabled(false);
		}
		OnEventResultConfirmed.Broadcast();
		return;
	}

	if (ChoiceIndex == ResultRetryChoiceIndex)
	{
		UE_LOG(LogCNF, Log, TEXT("[EventRoomUI] 결과 화면 재도전 버튼 클릭"));
		if (ButtonBox)
		{
			ButtonBox->SetIsEnabled(false);
		}
		OnEventResultRetryRequested.Broadcast();
		return;
	}

	if (ChoiceIndex == LeaveEventChoiceIndex)
	{
		UE_LOG(LogCNF, Log, TEXT("[EventRoomUI] 골드 부족 - 떠나기 버튼 클릭"));
		if (ButtonBox)
		{
			ButtonBox->SetIsEnabled(false);
		}
		OnEventLeaveRequested.Broadcast();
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
		ConfirmButton->SetChoiceText(CNFLOC("UI.Common.Confirm", "확인"));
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
			RetryButton->SetChoiceText(CNFLOC("UI.Common.Retry", "재도전"));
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
