// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardUpgradeModal.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
#include "Component/CNF_DeckComponent.h"
#include "UI/CNF_CardWidget.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/NamedSlot.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet/GameplayStatics.h"
#include "Input/Reply.h"
#include "CodeNeonForge.h"

void UCNF_CardUpgradeModal::ClosePopup()
{
	if (!bUpgraded)
	{
		bUpgraded = true; // 🛡️ ESC + 취소 버튼 동시 입력 시 2중 취소 브로드캐스트 방어
		OnUpgradeCancelled.Broadcast();
	}
	Super::ClosePopup();
}

void UCNF_CardUpgradeModal::NativeConstruct()
{
	Super::NativeConstruct();

	bUpgraded = false; // 모달 재오픈 시 강화 가능 상태로 리셋

	if (Btn_ConfirmUpgrade)
	{
		Btn_ConfirmUpgrade->OnClicked.RemoveDynamic(this, &UCNF_CardUpgradeModal::OnConfirmButtonClicked);
		Btn_ConfirmUpgrade->OnClicked.AddUniqueDynamic(this, &UCNF_CardUpgradeModal::OnConfirmButtonClicked);
	}
	if (Btn_BackToGrid)
	{
		Btn_BackToGrid->OnClicked.RemoveDynamic(this, &UCNF_CardUpgradeModal::OnBackToGridButtonClicked);
		Btn_BackToGrid->OnClicked.AddUniqueDynamic(this, &UCNF_CardUpgradeModal::OnBackToGridButtonClicked);
	}
	if (Btn_Cancel)
	{
		Btn_Cancel->OnClicked.RemoveDynamic(this, &UCNF_CardUpgradeModal::OnCancelButtonClicked);
		Btn_Cancel->OnClicked.AddUniqueDynamic(this, &UCNF_CardUpgradeModal::OnCancelButtonClicked);
	}

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Collapsed); // 기본 2단계 숨김
	}

	RefreshDeckList();
}

void UCNF_CardUpgradeModal::NativeDestruct()
{
	for (auto& CardWidget : SpawnedCardWidgets)
	{
		if (CardWidget)
		{
			CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_CardUpgradeModal::HandleCardWidgetClicked);
		}
	}
	SpawnedCardWidgets.Reset();

	if (Btn_ConfirmUpgrade)
	{
		Btn_ConfirmUpgrade->OnClicked.RemoveDynamic(this, &UCNF_CardUpgradeModal::OnConfirmButtonClicked);
	}
	if (Btn_BackToGrid)
	{
		Btn_BackToGrid->OnClicked.RemoveDynamic(this, &UCNF_CardUpgradeModal::OnBackToGridButtonClicked);
	}
	if (Btn_Cancel)
	{
		Btn_Cancel->OnClicked.RemoveDynamic(this, &UCNF_CardUpgradeModal::OnCancelButtonClicked);
	}

	Super::NativeDestruct();
}

FReply UCNF_CardUpgradeModal::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		// 2단계 (확인 오버레이)가 열려 있는 상태라면 1단계(덱 목록)로 먼저 되돌아감
		if (ConfirmOverlay && ConfirmOverlay->IsVisible())
		{
			CancelCardSelection();
			return FReply::Handled();
		}

		// 1단계 상태라면 모달 팝업 자체를 닫음
		ClosePopup();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCNF_CardUpgradeModal::RefreshDeckList()
{
	if (!WrapBox_DeckCards && WidgetTree)
	{
		TArray<UWidget*> AllWidgets;
		WidgetTree->GetAllWidgets(AllWidgets);
		for (UWidget* W : AllWidgets)
		{
			if (UWrapBox* WB = Cast<UWrapBox>(W))
			{
				WrapBox_DeckCards = WB;
				break;
			}
		}

		if (!WrapBox_DeckCards && ScrollBox_DeckCards)
		{
			WrapBox_DeckCards = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass(), FName("DynamicUpgradeWrapBox"));
			if (WrapBox_DeckCards)
			{
				if (UScrollBoxSlot* ScrollSlot = Cast<UScrollBoxSlot>(ScrollBox_DeckCards->AddChild(WrapBox_DeckCards)))
				{
					ScrollSlot->SetHorizontalAlignment(HAlign_Fill);
					ScrollSlot->SetVerticalAlignment(VAlign_Fill);
				}
				UE_LOG(LogCNF, Log, TEXT("[CardUpgradeModal] 동적 WrapBox 생성 및 ScrollBox 추가 완료"));
			}
		}
	}

	for (auto& CardWidget : SpawnedCardWidgets)
	{
		if (CardWidget)
		{
			CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_CardUpgradeModal::HandleCardWidgetClicked);
		}
	}
	SpawnedCardWidgets.Reset();

	if (WrapBox_DeckCards)
	{
		WrapBox_DeckCards->ClearChildren();
		WrapBox_DeckCards->SetVisibility(ESlateVisibility::Visible);
	}
	else if (ScrollBox_DeckCards)
	{
		ScrollBox_DeckCards->ClearChildren();
	}

	SelectedDeckIndex = INDEX_NONE;
	SelectedCardID = NAME_None;
	UpgradedCardID = NAME_None;

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}

	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return;
	}

	const TArray<FName>& MasterDeck = GI->MasterDeckCardIDs;
	int32 UpgradeableCardCount = 0;

	for (int32 i = 0; i < MasterDeck.Num(); ++i)
	{
		const FName CardID = MasterDeck[i];
		if (CardID.IsNone())
		{
			continue;
		}

		// ⭐️ 이미 강화된 카드(_Plus 또는 +)는 기본적으로 제외하나, 무한 강화(bAllowInfiniteUpgrade) 카드는 허용
		FName BaseCardID;
		bool bIsUpgraded = false;
		int32 UpgradeLevel = 0;
		FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded, UpgradeLevel);

		if (bIsUpgraded)
		{
			bool bCanInfinite = false;
			if (CardDataTable)
			{
				if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("ModalUpgradeCheck")))
				{
					bCanInfinite = Row->bAllowInfiniteUpgrade;
				}
			}
			if (!bCanInfinite)
			{
				continue;
			}
		}

		if (CardWidgetClass)
		{
			UUserWidget* CreatedWidget = CreateWidget<UUserWidget>(this, CardWidgetClass);
			if (UCNF_CardWidget* CardWidget = Cast<UCNF_CardWidget>(CreatedWidget))
			{
				CardWidget->CardID = CardID;
				CardWidget->HandIndex = i; // 덱 슬롯 번호
				CardWidget->UpdateCardUI(CardDataTable);
				CardWidget->OnCardWidgetClicked.AddUniqueDynamic(this, &UCNF_CardUpgradeModal::HandleCardWidgetClicked);
				SpawnedCardWidgets.Add(CardWidget);
				
				// 🎨 도감 그리드와 동일한 SizeBox + ScaleBox 컨테이너: 카드 원본 비율을 완벽히 유지하며 축소 배치하여 테두리/하단 잘림 방지
				const float EffectiveScale = FMath::Clamp(CardScaleInDeckView, 0.4f, 1.5f);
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

				if (WrapBox_DeckCards)
				{
					if (UWrapBoxSlot* WrapSlot = Cast<UWrapBoxSlot>(WrapBox_DeckCards->AddChildToWrapBox(CardContainer)))
					{
						WrapSlot->SetPadding(CardSlotPadding);
						WrapSlot->SetHorizontalAlignment(HAlign_Center);
						WrapSlot->SetVerticalAlignment(VAlign_Center);
					}
				}
				else if (ScrollBox_DeckCards)
				{
					ScrollBox_DeckCards->AddChild(CardContainer);
				}

				++UpgradeableCardCount;
			}
			else if (CreatedWidget)
			{
				if (WrapBox_DeckCards)
				{
					WrapBox_DeckCards->AddChild(CreatedWidget);
				}
				else if (ScrollBox_DeckCards)
				{
					ScrollBox_DeckCards->AddChild(CreatedWidget);
				}
				++UpgradeableCardCount;
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[CardUpgradeModal] 미강화 카드 %d / %d장 전시 완료 (Scale=%.2f)"),
		UpgradeableCardCount, MasterDeck.Num(), CardScaleInDeckView);
}

void UCNF_CardUpgradeModal::OnLanguageRefreshed_Implementation()
{
	// 2단계 비교 오버레이가 열려 있고 선택된 카드가 있으면 Before/After 프리뷰만,
	// 그렇지 않으면 1단계 덱 목록 전체를 다시 그린다.
	if (ConfirmOverlay && ConfirmOverlay->IsVisible() && !SelectedCardID.IsNone())
	{
		UpdatePreviewCards();
	}
	else
	{
		RefreshDeckList();
	}
}

void UCNF_CardUpgradeModal::HandleCardWidgetClicked(UCNF_CardWidget* ClickedCardWidget)
{
	if (!ClickedCardWidget)
	{
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[CardUpgradeModal] 카드 클릭 수신: %s (DeckIndex=%d)"),
		*ClickedCardWidget->CardID.ToString(), ClickedCardWidget->HandIndex);
	SelectCardForUpgrade(ClickedCardWidget->HandIndex, ClickedCardWidget->CardID);
}

void UCNF_CardUpgradeModal::SelectCardForUpgrade(int32 DeckIndex, FName InCardID)
{
	SelectedDeckIndex = DeckIndex;
	SelectedCardID = InCardID;

	UpgradedCardID = FCNF_CardDataRow::MakeUpgradedCardID(SelectedCardID);

	UE_LOG(LogCNF, Log, TEXT("[CardUpgradeModal] 카드 선택됨: %s (인덱스 %d) ➔ 다음 강화 ID: %s"),
		*SelectedCardID.ToString(), SelectedDeckIndex, *UpgradedCardID.ToString());

	UpdatePreviewCards();

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Visible);
	}
}

void UCNF_CardUpgradeModal::UpdatePreviewCards()
{
	if (!CardWidgetClass)
	{
		return;
	}

	// 1. Before 카드 생성 및 장착 (슬롯 경계에 맞추어 잘림 방지)
	if (NamedSlot_BeforeCard)
	{
		UUserWidget* BeforeWidget = CreateWidget<UUserWidget>(this, CardWidgetClass);
		if (UCNF_CardWidget* CardWidget = Cast<UCNF_CardWidget>(BeforeWidget))
		{
			CardWidget->CardID = SelectedCardID;
			CardWidget->UpdateCardUI(CardDataTable);

			UScaleBox* ScaleBox = NewObject<UScaleBox>(this);
			ScaleBox->SetStretch(EStretch::ScaleToFit);
			ScaleBox->SetStretchDirection(EStretchDirection::Both);
			ScaleBox->SetClipping(EWidgetClipping::Inherit);
			ScaleBox->AddChild(CardWidget);

			NamedSlot_BeforeCard->SetContent(ScaleBox);
		}
	}

	// 2. After 강화 카드 생성 및 장착 (슬롯 경계에 맞추어 잘림 방지)
	if (NamedSlot_AfterCard)
	{
		UUserWidget* AfterWidget = CreateWidget<UUserWidget>(this, CardWidgetClass);
		if (UCNF_CardWidget* CardWidget = Cast<UCNF_CardWidget>(AfterWidget))
		{
			CardWidget->CardID = UpgradedCardID;
			CardWidget->UpdateCardUI(CardDataTable);

			UScaleBox* ScaleBox = NewObject<UScaleBox>(this);
			ScaleBox->SetStretch(EStretch::ScaleToFit);
			ScaleBox->SetStretchDirection(EStretchDirection::Both);
			ScaleBox->SetClipping(EWidgetClipping::Inherit);
			ScaleBox->AddChild(CardWidget);

			NamedSlot_AfterCard->SetContent(ScaleBox);
		}
	}
}

void UCNF_CardUpgradeModal::CancelCardSelection()
{
	SelectedDeckIndex = INDEX_NONE;
	SelectedCardID = NAME_None;
	UpgradedCardID = NAME_None;

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}

	UE_LOG(LogCNF, Log, TEXT("[CardUpgradeModal] 다시 고르기 ➔ 1단계 덱 목록 복귀"));
}

void UCNF_CardUpgradeModal::ConfirmCardUpgrade()
{
	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI || SelectedDeckIndex == INDEX_NONE || !GI->MasterDeckCardIDs.IsValidIndex(SelectedDeckIndex) || bUpgraded)
	{
		return;
	}
	bUpgraded = true;

	if (Btn_ConfirmUpgrade)
	{
		Btn_ConfirmUpgrade->SetIsEnabled(false);
	}

	const int32 TargetIndex = SelectedDeckIndex;
	SelectedDeckIndex = INDEX_NONE;

	// 🛡️ 캠프파이어 노드일 때만 서버 RPC 호출, 이벤트/기타 모달에서는 로컬 덱 컴포넌트 및 GI 직접 갱신
	APlayerController* OwningPC = GetOwningPlayer();
	ACNF_PlayerController* CNFPC = Cast<ACNF_PlayerController>(OwningPC);
	const bool bIsCampfire = CNFPC && CNFPC->IsPlayerInActiveCampfireNode();

	if (bIsCampfire)
	{
		CNFPC->Server_ExecuteCampfireUpgrade(TargetIndex);
	}

	// 🛡️ 리슨 서버 / 독립 클라이언트 환경 모두에서 로컬 UI 및 덱 데이터가 일치하도록 로컬 덱 및 GI 갱신 보장
	// (단, Server_ExecuteCampfireUpgrade를 호스트가 직접 처리한 경우 2중 중복 강화를 방지하기 위해 권한 체크)
	const bool bShouldUpdateLocally = !bIsCampfire || (CNFPC && !CNFPC->HasAuthority());
	if (bShouldUpdateLocally)
	{
		ACNF_CharacterBase* PlayerChar = OwningPC ? Cast<ACNF_CharacterBase>(OwningPC->GetPawn()) : nullptr;
		UCNF_DeckComponent* DeckComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_DeckComponent>() : nullptr;
		if (DeckComp)
		{
			DeckComp->UpgradeCardInDeck(TargetIndex);
			UE_LOG(LogCNF, Log, TEXT("[CardUpgradeModal] DeckComponent 로컬 카드 강화 완료: %s → %s (인덱스 %d)"),
				*SelectedCardID.ToString(), *UpgradedCardID.ToString(), TargetIndex);
		}
		else if (GI->MasterDeckCardIDs.IsValidIndex(TargetIndex))
		{
			GI->MasterDeckCardIDs[TargetIndex] = UpgradedCardID;
			GI->SaveSession();
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[CardUpgradeModal] 카드 영구 제련 확정 완료: %s → %s (덱 %d번)"),
		*SelectedCardID.ToString(), *UpgradedCardID.ToString(), TargetIndex);

	OnCardUpgraded.Broadcast(UpgradedCardID);
	ClosePopup();
}

void UCNF_CardUpgradeModal::OnConfirmButtonClicked()
{
	ConfirmCardUpgrade();
}

void UCNF_CardUpgradeModal::OnBackToGridButtonClicked()
{
	CancelCardSelection();
}

void UCNF_CardUpgradeModal::OnCancelButtonClicked()
{
	// 🛡️ 2단계 확인 오버레이가 열려 있는 상태라면 전체 닫기가 아닌 1단계 덱 목록으로 복귀
	if (ConfirmOverlay && ConfirmOverlay->IsVisible())
	{
		CancelCardSelection();
		return;
	}

	ClosePopup();
}

UCNF_GameInstance* UCNF_CardUpgradeModal::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}
