// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardListPopupUI.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/WrapBox.h"
#include "Components/SizeBox.h"
#include "Components/CheckBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/WrapBoxSlot.h"
#include "Blueprint/WidgetTree.h"
#include "UI/CNF_CardWidget.h"
#include "Data/CNF_CardDataRow.h"
#include "UObject/ConstructorHelpers.h"
#include "Algo/Reverse.h"
#include "CodeNeonForge.h"

static TWeakObjectPtr<UCNF_CardListPopupUI> ActiveCardListPopupInstance = nullptr;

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

	// ⭐️ UI 중복 생성 방지: 이미 오픈된 이전 팝업 인스턴스가 존재한다면 안전하게 정리
	if (ActiveCardListPopupInstance.IsValid() && ActiveCardListPopupInstance.Get() != this)
	{
		ActiveCardListPopupInstance->ClosePopup();
	}
	ActiveCardListPopupInstance = this;

	if (Btn_Close)
	{
		Btn_Close->OnClicked.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnCloseButtonClicked);
	}

	if (Btn_SortAcquired)
	{
		Btn_SortAcquired->OnClicked.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnSortAcquiredClicked);
	}
	if (Btn_SortType)
	{
		Btn_SortType->OnClicked.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnSortTypeClicked);
	}
	if (Btn_SortCost)
	{
		Btn_SortCost->OnClicked.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnSortCostClicked);
	}
	if (Btn_SortName)
	{
		Btn_SortName->OnClicked.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnSortNameClicked);
	}

	if (CheckBox_ViewUpgrade)
	{
		CheckBox_ViewUpgrade->OnCheckStateChanged.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnUpgradeCheckStateChanged);
	}
	if (CheckBox_DetailViewUpgrade)
	{
		CheckBox_DetailViewUpgrade->OnCheckStateChanged.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnUpgradeCheckStateChanged);
	}

	if (Btn_NavPrev)
	{
		Btn_NavPrev->OnClicked.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnNavPrevClicked);
	}
	if (Btn_NavNext)
	{
		Btn_NavNext->OnClicked.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnNavNextClicked);
	}
	if (Btn_CloseDetailInspect)
	{
		Btn_CloseDetailInspect->OnClicked.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnCloseDetailInspectClicked);
	}

	if (Overlay_CardDetailInspect)
	{
		Overlay_CardDetailInspect->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (Text_FooterDesc)
	{
		Text_FooterDesc->SetText(FText::FromString(TEXT("여기에 있는 모든 카드와 함께 전투를 시작합니다.")));
	}

	if (CachedCardIDs.Num() > 0)
	{
		SetupCardListView(CachedMode, CachedCardIDs, CachedCardDataTable);
	}
}

void UCNF_CardListPopupUI::NativeDestruct()
{
	if (Btn_Close)
	{
		Btn_Close->OnClicked.RemoveDynamic(this, &UCNF_CardListPopupUI::OnCloseButtonClicked);
	}
	if (Btn_SortAcquired)
	{
		Btn_SortAcquired->OnClicked.RemoveDynamic(this, &UCNF_CardListPopupUI::OnSortAcquiredClicked);
	}
	if (Btn_SortType)
	{
		Btn_SortType->OnClicked.RemoveDynamic(this, &UCNF_CardListPopupUI::OnSortTypeClicked);
	}
	if (Btn_SortCost)
	{
		Btn_SortCost->OnClicked.RemoveDynamic(this, &UCNF_CardListPopupUI::OnSortCostClicked);
	}
	if (Btn_SortName)
	{
		Btn_SortName->OnClicked.RemoveDynamic(this, &UCNF_CardListPopupUI::OnSortNameClicked);
	}
	if (CheckBox_ViewUpgrade)
	{
		CheckBox_ViewUpgrade->OnCheckStateChanged.RemoveDynamic(this, &UCNF_CardListPopupUI::OnUpgradeCheckStateChanged);
	}
	if (CheckBox_DetailViewUpgrade)
	{
		CheckBox_DetailViewUpgrade->OnCheckStateChanged.RemoveDynamic(this, &UCNF_CardListPopupUI::OnUpgradeCheckStateChanged);
	}
	if (Btn_NavPrev)
	{
		Btn_NavPrev->OnClicked.RemoveDynamic(this, &UCNF_CardListPopupUI::OnNavPrevClicked);
	}
	if (Btn_NavNext)
	{
		Btn_NavNext->OnClicked.RemoveDynamic(this, &UCNF_CardListPopupUI::OnNavNextClicked);
	}
	if (Btn_CloseDetailInspect)
	{
		Btn_CloseDetailInspect->OnClicked.RemoveDynamic(this, &UCNF_CardListPopupUI::OnCloseDetailInspectClicked);
	}

	if (WrapBox_CardList)
	{
		for (UWidget* Child : WrapBox_CardList->GetAllChildren())
		{
			if (UCNF_CardWidget* CardWidget = Cast<UCNF_CardWidget>(Child))
			{
				CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_CardListPopupUI::OnCardWidgetClickedInGrid);
			}
		}
		WrapBox_CardList->ClearChildren();
	}

	if (ActiveCardListPopupInstance.Get() == this)
	{
		ActiveCardListPopupInstance = nullptr;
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

	SortAndRefreshGrid();
}

void UCNF_CardListPopupUI::OnSortAcquiredClicked()
{
	if (CurrentSortMode == ECNF_CardSortMode::AcquiredOrder)
	{
		bSortAscending = !bSortAscending;
	}
	else
	{
		CurrentSortMode = ECNF_CardSortMode::AcquiredOrder;
		bSortAscending = true;
	}
	SortAndRefreshGrid();
}

void UCNF_CardListPopupUI::OnSortTypeClicked()
{
	if (CurrentSortMode == ECNF_CardSortMode::Type)
	{
		bSortAscending = !bSortAscending;
	}
	else
	{
		CurrentSortMode = ECNF_CardSortMode::Type;
		bSortAscending = true;
	}
	SortAndRefreshGrid();
}

void UCNF_CardListPopupUI::OnSortCostClicked()
{
	if (CurrentSortMode == ECNF_CardSortMode::Cost)
	{
		bSortAscending = !bSortAscending;
	}
	else
	{
		CurrentSortMode = ECNF_CardSortMode::Cost;
		bSortAscending = true;
	}
	SortAndRefreshGrid();
}

void UCNF_CardListPopupUI::OnSortNameClicked()
{
	if (CurrentSortMode == ECNF_CardSortMode::Name)
	{
		bSortAscending = !bSortAscending;
	}
	else
	{
		CurrentSortMode = ECNF_CardSortMode::Name;
		bSortAscending = true;
	}
	SortAndRefreshGrid();
}

void UCNF_CardListPopupUI::OnUpgradeCheckStateChanged(bool bIsChecked)
{
	bViewUpgraded = bIsChecked;

	if (CheckBox_ViewUpgrade && CheckBox_ViewUpgrade->IsChecked() != bIsChecked)
	{
		CheckBox_ViewUpgrade->SetIsChecked(bIsChecked);
	}
	if (CheckBox_DetailViewUpgrade && CheckBox_DetailViewUpgrade->IsChecked() != bIsChecked)
	{
		CheckBox_DetailViewUpgrade->SetIsChecked(bIsChecked);
	}

	UE_LOG(LogCNF, Log, TEXT("[CardListPopupUI] 강화 상태 보기 변경: %s"), bIsChecked ? TEXT("True") : TEXT("False"));
	SortAndRefreshGrid();

	if (Overlay_CardDetailInspect && Overlay_CardDetailInspect->IsVisible())
	{
		OpenDetailInspectView(FocusedCardIndex);
	}
}

void UCNF_CardListPopupUI::SortAndRefreshGrid()
{
	CurrentlyDisplayedCardIDs = CachedCardIDs;

	if (!CachedCardDataTable)
	{
		CachedCardDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_CardData")));
	}

	if (CurrentSortMode == ECNF_CardSortMode::Type)
	{
		CurrentlyDisplayedCardIDs.Sort([this](const FName& A, const FName& B) {
			int32 TypeA = 0, TypeB = 0;
			FName BaseA, BaseB;
			bool bUpA, bUpB;
			int32 LvlA, LvlB;
			FCNF_CardDataRow::ParseCardID(A, BaseA, bUpA, LvlA);
			FCNF_CardDataRow::ParseCardID(B, BaseB, bUpB, LvlB);

			if (CachedCardDataTable)
			{
				if (const FCNF_CardDataRow* RowA = CachedCardDataTable->FindRow<FCNF_CardDataRow>(BaseA, TEXT("Sort")))
				{
					TypeA = (int32)RowA->CardType;
				}
				if (const FCNF_CardDataRow* RowB = CachedCardDataTable->FindRow<FCNF_CardDataRow>(BaseB, TEXT("Sort")))
				{
					TypeB = (int32)RowB->CardType;
				}
			}
			return bSortAscending ? (TypeA < TypeB) : (TypeA > TypeB);
		});
	}
	else if (CurrentSortMode == ECNF_CardSortMode::Cost)
	{
		CurrentlyDisplayedCardIDs.Sort([this](const FName& A, const FName& B) {
			int32 CostA = 0, CostB = 0;
			FName BaseA, BaseB;
			bool bUpA, bUpB;
			int32 LvlA, LvlB;
			FCNF_CardDataRow::ParseCardID(A, BaseA, bUpA, LvlA);
			FCNF_CardDataRow::ParseCardID(B, BaseB, bUpB, LvlB);

			if (CachedCardDataTable)
			{
				if (const FCNF_CardDataRow* RowA = CachedCardDataTable->FindRow<FCNF_CardDataRow>(BaseA, TEXT("Sort")))
				{
					CostA = RowA->EnergyCost;
				}
				if (const FCNF_CardDataRow* RowB = CachedCardDataTable->FindRow<FCNF_CardDataRow>(BaseB, TEXT("Sort")))
				{
					CostB = RowB->EnergyCost;
				}
			}
			return bSortAscending ? (CostA < CostB) : (CostA > CostB);
		});
	}
	else if (CurrentSortMode == ECNF_CardSortMode::Name)
	{
		CurrentlyDisplayedCardIDs.Sort([this](const FName& A, const FName& B) {
			return bSortAscending ? (A.ToString() < B.ToString()) : (A.ToString() > B.ToString());
		});
	}
	else if (!bSortAscending)
	{
		Algo::Reverse(CurrentlyDisplayedCardIDs);
	}

	PopulateCardGrid(CurrentlyDisplayedCardIDs, CachedCardDataTable);
}

void UCNF_CardListPopupUI::OnCardWidgetClickedInGrid(UCNF_CardWidget* ClickedCard)
{
	if (!ClickedCard)
	{
		return;
	}

	FName TargetBaseID;
	bool bUpgraded = false;
	int32 Level = 0;
	FCNF_CardDataRow::ParseCardID(ClickedCard->CardID, TargetBaseID, bUpgraded, Level);

	// 강화 상태일 때 "Strike+" ID 대신 기본 "Strike" ID도 배열에서 매칭 탐색하도록 보장
	int32 FoundIdx = CurrentlyDisplayedCardIDs.IndexOfByKey(ClickedCard->CardID);
	if (FoundIdx == INDEX_NONE)
	{
		FoundIdx = CurrentlyDisplayedCardIDs.IndexOfByKey(TargetBaseID);
	}

	if (FoundIdx != INDEX_NONE)
	{
		OpenDetailInspectView(FoundIdx);
	}
}

void UCNF_CardListPopupUI::OpenDetailInspectView(int32 Index)
{
	if (!CurrentlyDisplayedCardIDs.IsValidIndex(Index))
	{
		return;
	}

	FocusedCardIndex = Index;
	const FName TargetCardID = CurrentlyDisplayedCardIDs[Index];

	if (Overlay_CardDetailInspect)
	{
		Overlay_CardDetailInspect->SetVisibility(ESlateVisibility::Visible);
	}

	if (CheckBox_DetailViewUpgrade && CheckBox_DetailViewUpgrade->IsChecked() != bViewUpgraded)
	{
		CheckBox_DetailViewUpgrade->SetIsChecked(bViewUpgraded);
	}

	// ⭐️ 첫 번째 카드(Index 0)이면 이전(Btn_NavPrev) 화살표 숨김, 마지막 카드이면 다음(Btn_NavNext) 화살표 숨김
	// (Collapsed 대신 Hidden을 사용하여 레이아웃 공간을 유지하므로 중앙 카드가 흔들리거나 쏠리지 않습니다!)
	const int32 TotalCards = CurrentlyDisplayedCardIDs.Num();
	if (Btn_NavPrev)
	{
		const bool bHasPrev = (Index > 0);
		Btn_NavPrev->SetVisibility(bHasPrev ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
	if (Btn_NavNext)
	{
		const bool bHasNext = (Index < TotalCards - 1);
		Btn_NavNext->SetVisibility(bHasNext ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}

	if (CardWidget_DetailFocus)
	{
		FName EffectiveID = TargetCardID;
		if (bViewUpgraded)
		{
			FName BaseID;
			bool bUpgraded = false;
			int32 Level = 0;
			FCNF_CardDataRow::ParseCardID(TargetCardID, BaseID, bUpgraded, Level);
			if (!bUpgraded)
			{
				EffectiveID = FName(*FString::Printf(TEXT("%s+"), *BaseID.ToString()));
			}
		}

		CardWidget_DetailFocus->CardID = EffectiveID;
		CardWidget_DetailFocus->SetUpgradePreviewMode(bViewUpgraded);
		CardWidget_DetailFocus->UpdateCardUI(CachedCardDataTable);
		CardWidget_DetailFocus->ResetDragVisualState();
		// ⭐️ 슬더스 스타일로 중앙 카드를 크고 또렷하게 1.4배 확대 렌더링
		CardWidget_DetailFocus->SetRenderScale(FVector2D(1.4f, 1.4f));
		CardWidget_DetailFocus->SetVisibility(ESlateVisibility::Visible);
	}

	UE_LOG(LogCNF, Log, TEXT("[CardListPopupUI] 카드 상세보기 인스펙트 열기: Index=%d/%d, CardID=%s (강화모드=%s)"),
		Index + 1, TotalCards, *TargetCardID.ToString(), bViewUpgraded ? TEXT("True") : TEXT("False"));
}

void UCNF_CardListPopupUI::OnNavPrevClicked()
{
	if (CurrentlyDisplayedCardIDs.IsEmpty() || FocusedCardIndex <= 0) return;
	OpenDetailInspectView(FocusedCardIndex - 1);
}

void UCNF_CardListPopupUI::OnNavNextClicked()
{
	if (CurrentlyDisplayedCardIDs.IsEmpty() || FocusedCardIndex >= CurrentlyDisplayedCardIDs.Num() - 1) return;
	OpenDetailInspectView(FocusedCardIndex + 1);
}

void UCNF_CardListPopupUI::OnCloseDetailInspectClicked()
{
	if (Overlay_CardDetailInspect)
	{
		Overlay_CardDetailInspect->SetVisibility(ESlateVisibility::Collapsed);
	}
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
				}
			}
			if (!ScrollBox_CardList)
			{
				if (UScrollBox* SB = Cast<UScrollBox>(W))
				{
					ScrollBox_CardList = SB;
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
		}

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
				}
			}
		}
	}

	if (WrapBox_CardList)
	{
		for (UWidget* Child : WrapBox_CardList->GetAllChildren())
		{
			if (UCNF_CardWidget* CardWidget = Cast<UCNF_CardWidget>(Child))
			{
				CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_CardListPopupUI::OnCardWidgetClickedInGrid);
			}
		}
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
	}

	if (!CardDataTable)
	{
		CardDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_CardData")));
	}

	if (!CardWidgetClass || !CardDataTable)
	{
		return;
	}

	if (!WrapBox_CardList && !ScrollBox_CardList)
	{
		return;
	}

	if (ScrollBox_CardList && WrapBox_CardList)
	{
		// ⭐️ 슬더스 정통 5열 카드 그리드 강제 지정: 1250px 너비에서 한 줄당 5개씩 줄바꿈! (UE5 권장 Setter 사용)
		WrapBox_CardList->SetWrapSize(1250.0f);
		WrapBox_CardList->SetExplicitWrapSize(true);

		if (WrapBox_CardList->GetParent() != ScrollBox_CardList)
		{
			WrapBox_CardList->RemoveFromParent();
			if (UScrollBoxSlot* ScrollSlot = Cast<UScrollBoxSlot>(ScrollBox_CardList->AddChild(WrapBox_CardList)))
			{
				ScrollSlot->SetHorizontalAlignment(HAlign_Center);
				ScrollSlot->SetVerticalAlignment(VAlign_Fill);
			}
		}
	}

	for (int32 i = 0; i < CardIDs.Num(); ++i)
	{
		UCNF_CardWidget* CardWidget = CreateWidget<UCNF_CardWidget>(this, CardWidgetClass);
		if (!CardWidget)
		{
			continue;
		}

		FName DisplayCardID = CardIDs[i];
		if (bViewUpgraded)
		{
			FName BaseID;
			bool bUpgraded = false;
			int32 Level = 0;
			FCNF_CardDataRow::ParseCardID(CardIDs[i], BaseID, bUpgraded, Level);
			if (!bUpgraded)
			{
				DisplayCardID = FName(*FString::Printf(TEXT("%s+"), *BaseID.ToString()));
			}
		}

		CardWidget->CardID = DisplayCardID;
		CardWidget->HandIndex = i;
		CardWidget->SetUpgradePreviewMode(bViewUpgraded);
		CardWidget->UpdateCardUI(CardDataTable);
		CardWidget->ResetDragVisualState();
		CardWidget->SetRenderScale(FVector2D(1.f, 1.f));
		CardWidget->SetRenderTranslation(FVector2D::ZeroVector);
		CardWidget->SetRenderTransformAngle(0.f);
		CardWidget->SetRenderOpacity(1.f);
		CardWidget->SetVisibility(ESlateVisibility::Visible);

		// ⭐️ 카드 클릭 시 상세보기 인스펙트 모달로 연결 (Screenshot 2 연동)
		CardWidget->OnCardWidgetClicked.AddUniqueDynamic(this, &UCNF_CardListPopupUI::OnCardWidgetClickedInGrid);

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
}
