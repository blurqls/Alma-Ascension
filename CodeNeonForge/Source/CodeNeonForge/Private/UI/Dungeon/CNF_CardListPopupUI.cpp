// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardListPopupUI.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/WrapBox.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/WrapBoxSlot.h"
#include "Blueprint/WidgetTree.h"
#include "UI/CNF_CardWidget.h"
#include "Data/CNF_CardDataRow.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

UCNF_CardListPopupUI::UCNF_CardListPopupUI(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FClassFinder<UCNF_CardWidget> CardWidgetFinder(TEXT("/Game/UI/WBP_CardWidget"));
	if (CardWidgetFinder.Succeeded())
	{
		CardWidgetClass = CardWidgetFinder.Class;
	}
	else
	{
		static ConstructorHelpers::FClassFinder<UCNF_CardWidget> CardFinder(TEXT("/Game/UI/WBP_Card"));
		if (CardFinder.Succeeded())
		{
			CardWidgetClass = CardFinder.Class;
		}
	}
}

void UCNF_CardListPopupUI::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Close)
	{
		Btn_Close->OnClicked.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnCloseButtonClicked);
	}

	if (CachedCardIDs.Num() > 0)
	{
		PopulateCardGrid(CachedCardIDs, CachedCardDataTable);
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
	CachedMode = InMode;
	CachedCardIDs = InCardIDs;
	CachedCardDataTable = InCardDataTable;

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
	if (WidgetTree)
	{
		TArray<UWidget*> AllWidgets;
		WidgetTree->GetAllWidgets(AllWidgets);
		UVerticalBox* FoundVBox = nullptr;

		for (UWidget* W : AllWidgets)
		{
			if (!WrapBox_CardList)
			{
				if (UWrapBox* WB = Cast<UWrapBox>(W))
				{
					WrapBox_CardList = WB;
					UE_LOG(LogCNF, Log, TEXT("[CardListPopupUI] WrapBox_CardList 자동 탐색 매칭 성공: %s"), *WB->GetName());
				}
			}
			if (!ScrollBox_CardList)
			{
				if (UScrollBox* SB = Cast<UScrollBox>(W))
				{
					ScrollBox_CardList = SB;
					UE_LOG(LogCNF, Log, TEXT("[CardListPopupUI] ScrollBox_CardList 자동 탐색 매칭 성공: %s"), *SB->GetName());
				}
			}
			if (!FoundVBox)
			{
				if (UVerticalBox* VB = Cast<UVerticalBox>(W))
				{
					FoundVBox = VB;
					if (UOverlaySlot* OverlaySlot = Cast<UOverlaySlot>(VB->Slot))
					{
						OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
						OverlaySlot->SetVerticalAlignment(VAlign_Fill);
					}
				}
			}
			if (UImage* Img = Cast<UImage>(W))
			{
				if (Img->GetName().Contains(TEXT("Divider")) || Img->GetName().Contains(TEXT("Header")))
				{
					if (UVerticalBoxSlot* DividerSlot = Cast<UVerticalBoxSlot>(Img->Slot))
					{
						DividerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
					}
				}
			}
		}

		// Failsafe: UMG 에셋에 ScrollBox/WrapBox 연결이 누락되었을 경우 C++이 동적으로 자동 생성 및 배치!
		if (FoundVBox && (!ScrollBox_CardList || !WrapBox_CardList))
		{
			if (!ScrollBox_CardList)
			{
				ScrollBox_CardList = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), FName("DynamicScrollBox"));
				if (ScrollBox_CardList)
				{
					if (UVerticalBoxSlot* VertSlot = FoundVBox->AddChildToVerticalBox(ScrollBox_CardList))
					{
						VertSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
					}
					UE_LOG(LogCNF, Log, TEXT("[CardListPopupUI] 동적 ScrollBox 생성 및 VBox_DialogLayout 추가 완료"));
				}
			}

			if (ScrollBox_CardList && !WrapBox_CardList)
			{
				WrapBox_CardList = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass(), FName("DynamicWrapBox"));
				if (WrapBox_CardList)
				{
					if (UScrollBoxSlot* ScrollSlot = Cast<UScrollBoxSlot>(ScrollBox_CardList->AddChild(WrapBox_CardList)))
					{
						ScrollSlot->SetHorizontalAlignment(HAlign_Fill);
						ScrollSlot->SetVerticalAlignment(VAlign_Fill);
					}
					UE_LOG(LogCNF, Log, TEXT("[CardListPopupUI] 동적 WrapBox 생성 및 ScrollBox 추가 완료"));
				}
			}
		}
	}

	if (WrapBox_CardList)
	{
		WrapBox_CardList->ClearChildren();
	}
	if (ScrollBox_CardList)
	{
		ScrollBox_CardList->ClearChildren();
	}

	if (!CardWidgetClass)
	{
		CardWidgetClass = LoadClass<UCNF_CardWidget>(nullptr, TEXT("/Game/UI/WBP_CardWidget.WBP_CardWidget_C"));
		if (!CardWidgetClass)
		{
			CardWidgetClass = LoadClass<UCNF_CardWidget>(nullptr, TEXT("/Game/UI/WBP_Card.WBP_Card_C"));
		}
		if (!CardWidgetClass)
		{
			CardWidgetClass = LoadClass<UCNF_CardWidget>(nullptr, TEXT("/Game/UI/Dungeon/WBP_CardWidget.WBP_CardWidget_C"));
		}
	}

	if (!CardDataTable)
	{
		CardDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_CardData")));
	}

	UE_LOG(LogCNF, Log, TEXT("[CardListPopupUI] PopulateCardGrid 시작: CardIDs=%d장, CardWidgetClass=%s, CardDataTable=%s, WrapBox_CardList=%s, ScrollBox_CardList=%s"),
		CardIDs.Num(),
		CardWidgetClass ? *CardWidgetClass->GetName() : TEXT("NULL"),
		CardDataTable ? *CardDataTable->GetName() : TEXT("NULL"),
		WrapBox_CardList ? TEXT("Valid") : TEXT("NULL (UMG 변수명 확인 필요!)"),
		ScrollBox_CardList ? TEXT("Valid") : TEXT("NULL"));

	if (!CardWidgetClass || !CardDataTable)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CardListPopupUI] PopulateCardGrid 중단: CardWidgetClass 또는 CardDataTable이 null입니다."));
		return;
	}

	if (!WrapBox_CardList && !ScrollBox_CardList)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CardListPopupUI] PopulateCardGrid 중단: WrapBox_CardList와 ScrollBox_CardList가 둘 다 null입니다! UMG 변수명을 확인하세요."));
		return;
	}

	if (ScrollBox_CardList && WrapBox_CardList)
	{
		if (WrapBox_CardList->GetParent() != ScrollBox_CardList)
		{
			WrapBox_CardList->RemoveFromParent();
			if (UScrollBoxSlot* ScrollSlot = Cast<UScrollBoxSlot>(ScrollBox_CardList->AddChild(WrapBox_CardList)))
			{
				ScrollSlot->SetHorizontalAlignment(HAlign_Fill);
				ScrollSlot->SetVerticalAlignment(VAlign_Fill);
			}
			UE_LOG(LogCNF, Warning, TEXT("[CardListPopupUI] WrapBox_CardList를 ScrollBox_CardList 자식으로 C++ 자동 재배치 완료!"));
		}
	}

	if (ScrollBox_CardList)
	{
		ScrollBox_CardList->SetVisibility(ESlateVisibility::Visible);
		ScrollBox_CardList->SetRenderOpacity(1.0f);
		ScrollBox_CardList->SetRenderScale(FVector2D(1.f, 1.f));
		if (UVerticalBoxSlot* VertSlot = Cast<UVerticalBoxSlot>(ScrollBox_CardList->Slot))
		{
			VertSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	}
	if (WrapBox_CardList)
	{
		WrapBox_CardList->SetVisibility(ESlateVisibility::Visible);
		WrapBox_CardList->SetRenderOpacity(1.0f);
		WrapBox_CardList->SetRenderScale(FVector2D(1.f, 1.f));
		if (UScrollBoxSlot* ScrollSlot = Cast<UScrollBoxSlot>(WrapBox_CardList->Slot))
		{
			ScrollSlot->SetHorizontalAlignment(HAlign_Fill);
			ScrollSlot->SetVerticalAlignment(VAlign_Fill);
		}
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
			UE_LOG(LogCNF, Warning, TEXT("[CardListPopupUI] CreateWidget 실패: Index=%d, CardID=%s"), i, *SortedIDs[i].ToString());
			continue;
		}

		CardWidget->CardID = SortedIDs[i];
		CardWidget->HandIndex = i;
		CardWidget->UpdateCardUI(CardDataTable);
		CardWidget->ResetDragVisualState();
		CardWidget->SetRenderScale(FVector2D(1.f, 1.f));
		CardWidget->SetRenderTranslation(FVector2D::ZeroVector);
		CardWidget->SetRenderTransformAngle(0.f);
		CardWidget->SetRenderOpacity(1.f);
		CardWidget->SetVisibility(ESlateVisibility::Visible);

		if (WrapBox_CardList)
		{
			if (UWrapBoxSlot* WrapSlot = Cast<UWrapBoxSlot>(WrapBox_CardList->AddChildToWrapBox(CardWidget)))
			{
				WrapSlot->SetPadding(FMargin(12.f, 15.f));
				WrapSlot->SetHorizontalAlignment(HAlign_Center);
				WrapSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		else if (ScrollBox_CardList)
		{
			ScrollBox_CardList->AddChild(CardWidget);
		}
	}

	int32 WrapCount = WrapBox_CardList ? WrapBox_CardList->GetChildrenCount() : 0;
	UE_LOG(LogCNF, Log, TEXT("[CardListPopupUI] PopulateCardGrid 완료: 카드 %d장 그리드 주입 완료 (WrapBox 자식수=%d)"), SortedIDs.Num(), WrapCount);
}
