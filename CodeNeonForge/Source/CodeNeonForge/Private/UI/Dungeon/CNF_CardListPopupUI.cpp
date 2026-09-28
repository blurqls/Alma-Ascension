// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardListPopupUI.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/WrapBox.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/CheckBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/WrapBoxSlot.h"
#include "Blueprint/WidgetTree.h"
#include "UI/CNF_CardWidget.h"
#include "Data/CNF_CardDataRow.h"
#include "UI/Dungeon/CNF_DungeonWidget.h"
#include "Core/CNF_GameInstance.h"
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

	static ConstructorHelpers::FObjectFinder<UDataTable> CardDTFinder(TEXT("/Game/Data/DT_CardData"));
	if (CardDTFinder.Succeeded())
	{
		CachedCardDataTable = CardDTFinder.Object;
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

	if (BackgroundDim)
	{
		// 슬레이 더 스파이어 정통 덱 뷰처럼 3D 전투 배경/오브/캐릭터가 팝업 뒤로 어지럽게 비치지 않도록
		// 배경 딤(Dim)을 94% 불투명도의 짙은 다크 톤으로 설정
		BackgroundDim->SetColorAndOpacity(FLinearColor(0.015f, 0.015f, 0.025f, 0.94f));
	}

	// 팝업 오픈 중에는 전투 손패 카드 및 전투 HUD를 숨겨 하단 잘림/겹침 현상 원천 차단
	if (UCNF_DungeonWidget* DW = UCNF_DungeonWidget::GetActiveInstance())
	{
		DW->SetCombatHUDVisibility(false);
	}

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
		Text_FooterDesc->SetText(CNFLOC("UI.CardList.FooterDesc", "여기에 있는 모든 카드와 함께 전투를 시작합니다."));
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
			UCNF_CardWidget* CardWidget = Cast<UCNF_CardWidget>(Child);
			if (!CardWidget)
			{
				if (UPanelWidget* Panel = Cast<UPanelWidget>(Child))
				{
					if (Panel->GetChildrenCount() > 0)
					{
						if (UPanelWidget* InnerPanel = Cast<UPanelWidget>(Panel->GetChildAt(0)))
						{
							if (InnerPanel->GetChildrenCount() > 0)
							{
								CardWidget = Cast<UCNF_CardWidget>(InnerPanel->GetChildAt(0));
							}
						}
						else
						{
							CardWidget = Cast<UCNF_CardWidget>(Panel->GetChildAt(0));
						}
					}
				}
			}
			if (CardWidget)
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

	// 팝업 닫힘 시 전투 손패 및 전투 HUD 가시성 복원
	if (UCNF_DungeonWidget* DW = UCNF_DungeonWidget::GetActiveInstance())
	{
		DW->SetCombatHUDVisibility(true);
	}

	Super::NativeDestruct();
}

void UCNF_CardListPopupUI::ClosePopup()
{
	// ⭐️ 상세 카드 확대 검사(Detail Inspect) 오버레이가 열려있을 때 ESC나 닫기를 누르면
	// 팝업 전체를 닫지 않고 상세 검사창만 닫아 덱 리스트 화면을 유지 (슬더스 표준 UX)
	if (Overlay_CardDetailInspect && Overlay_CardDetailInspect->GetVisibility() == ESlateVisibility::Visible)
	{
		OnCloseDetailInspectClicked();
		return;
	}

	// 팝업 닫힘 시 전투 손패 및 전투 HUD 가시성 복원
	if (UCNF_DungeonWidget* DW = UCNF_DungeonWidget::GetActiveInstance())
	{
		DW->SetCombatHUDVisibility(true);
	}

	Super::ClosePopup();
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
	FString FooterDescStr;
	switch (InMode)
	{
	case ECNF_CardListViewMode::MasterDeck:
		TitleStr = CNFLOC("UI.CardList.MasterDeckTitle", "전체 마스터 덱").ToString();
		FooterDescStr = CNFLOC("UI.CardList.MasterDeckDesc", "여기에 있는 모든 카드와 함께 전투를 시작합니다.").ToString();
		break;
	case ECNF_CardListViewMode::DrawPile:
		TitleStr = CNFLOC("UI.CardList.DrawPileTitle", "뽑을 카드 더미").ToString();
		FooterDescStr = CNFLOC("UI.CardList.DrawPileDesc", "턴 시작 시 또는 카드 효과로 여기서 카드를 뽑습니다.").ToString();
		break;
	case ECNF_CardListViewMode::DiscardPile:
		TitleStr = CNFLOC("UI.CardList.DiscardPileTitle", "버린 카드 더미").ToString();
		FooterDescStr = CNFLOC("UI.CardList.DiscardPileDesc", "카드를 사용하거나 턴이 끝나면 이곳으로 이동합니다.").ToString();
		break;
	case ECNF_CardListViewMode::ExhaustPile:
		TitleStr = CNFLOC("UI.CardList.ExhaustPileTitle", "소멸 카드 목록").ToString();
		FooterDescStr = CNFLOC("UI.CardList.ExhaustPileDesc", "이번 전투 동안 완전히 제외된 카드 목록입니다.").ToString();
		break;
	}

	if (Text_Title)
	{
		Text_Title->SetText(FText::FromString(TitleStr));
	}

	if (Text_CardCount)
	{
		Text_CardCount->SetText(FText::Format(CNFLOC("UI.CardList.CountFmt", "({0}장)"), FText::AsNumber(InCardIDs.Num())));
	}

	if (Text_FooterDesc)
	{
		Text_FooterDesc->SetText(FText::FromString(FooterDescStr));
	}

	SortAndRefreshGrid();
}

void UCNF_CardListPopupUI::OnLanguageRefreshed_Implementation()
{
	SetupCardListView(CachedMode, CachedCardIDs, CachedCardDataTable.Get());

	if (Overlay_CardDetailInspect && Overlay_CardDetailInspect->IsVisible())
	{
		OpenDetailInspectView(FocusedCardIndex);
	}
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
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			CachedCardDataTable = GI->GetCardDataTable();
		}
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

	// ⭐️ 중복 카드가 여러 장 있을 때 항상 첫 번째 카드로 튀는 버그 방지:
	// 위젯 생성 시 할당된 고유 그리드 인덱스(HandIndex)를 우선 직접 참조
	if (CurrentlyDisplayedCardIDs.IsValidIndex(ClickedCard->HandIndex))
	{
		OpenDetailInspectView(ClickedCard->HandIndex);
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
			UCNF_CardWidget* CardWidget = Cast<UCNF_CardWidget>(Child);
			if (!CardWidget)
			{
				if (UPanelWidget* Panel = Cast<UPanelWidget>(Child))
				{
					if (Panel->GetChildrenCount() > 0)
					{
						if (UPanelWidget* InnerPanel = Cast<UPanelWidget>(Panel->GetChildAt(0)))
						{
							if (InnerPanel->GetChildrenCount() > 0)
							{
								CardWidget = Cast<UCNF_CardWidget>(InnerPanel->GetChildAt(0));
							}
						}
						else
						{
							CardWidget = Cast<UCNF_CardWidget>(Panel->GetChildAt(0));
						}
					}
				}
			}
			if (CardWidget)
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
		if (CachedCardDataTable)
		{
			CardDataTable = CachedCardDataTable.Get();
		}
		else if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			CardDataTable = GI->GetCardDataTable();
		}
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
		WrapBox_CardList->SetClipping(EWidgetClipping::Inherit);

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

		// 🎨 도감 그리드와 동일한 SizeBox + ScaleBox 컨테이너: 카드 원본 비율을 완벽히 유지하며 축소 배치하여 테두리/하단 잘림 방지
		const float EffectiveScale = FMath::Clamp(CardScaleInGrid, 0.4f, 1.5f);
		const float BaseCardWidth = 210.0f;
		const float BaseCardHeight = 300.0f;
		const float CardSlotWidth = BaseCardWidth * EffectiveScale;
		const float CardSlotHeight = BaseCardHeight * EffectiveScale;

		USizeBox* CardContainer = NewObject<USizeBox>(this);
		CardContainer->SetWidthOverride(CardSlotWidth);
		CardContainer->SetHeightOverride(CardSlotHeight);
		CardContainer->SetClipping(EWidgetClipping::Inherit);

		UScaleBox* ScaleBox = NewObject<UScaleBox>(this);
		ScaleBox->SetStretch(EStretch::ScaleToFit);
		ScaleBox->SetStretchDirection(EStretchDirection::Both);
		ScaleBox->SetClipping(EWidgetClipping::Inherit);
		ScaleBox->AddChild(CardWidget);

		CardContainer->AddChild(ScaleBox);

		if (WrapBox_CardList)
		{
			if (UWrapBoxSlot* WrapSlot = Cast<UWrapBoxSlot>(WrapBox_CardList->AddChildToWrapBox(CardContainer)))
			{
				WrapSlot->SetPadding(CardSlotPadding);
				WrapSlot->SetHorizontalAlignment(HAlign_Center);
				WrapSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		else if (ScrollBox_CardList)
		{
			ScrollBox_CardList->AddChild(CardContainer);
		}
	}
}
