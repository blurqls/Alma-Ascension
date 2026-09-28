// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardRemovalModal.h"
#include "Subsystem/CNF_LocSubsystem.h"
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
#include "Components/Image.h"
#include "Components/BackgroundBlur.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Input/Reply.h"
#include "CodeNeonForge.h"

UCNF_CardRemovalModal::UCNF_CardRemovalModal(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UDataTable> CardDTFinder(TEXT("/Game/Data/DT_CardData"));
	if (CardDTFinder.Succeeded())
	{
		CardDataTable = CardDTFinder.Object;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> CardWidgetFinder(TEXT("/Game/UI/WBP_CardWidget"));
	if (CardWidgetFinder.Succeeded())
	{
		CardWidgetClass = CardWidgetFinder.Class;
	}
}

void UCNF_CardRemovalModal::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::Visible);

	// ─── 배경 딤 & 반투명 검은색 오버레이 설정 ───
	if (Image_DimBackground)
	{
		Image_DimBackground->SetColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f)); // 🖤 검은색 85% 디밍
	}
	if (BackgroundBlur_Dim)
	{
		BackgroundBlur_Dim->SetBlurStrength(0.0f); // 🖤 강제 블러 해제
	}

	if (!CardDataTable)
	{
		if (UCNF_GameInstance* GI = GetCNFGameInstance())
		{
			CardDataTable = GI->GetCardDataTable();
		}
	}
	if (!CardWidgetClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CardRemovalModal] CardWidgetClass가 null입니다. WBP_CardRemovalModal에서 지정해주세요."));
	}

	if (Btn_ConfirmRemoval)
	{
		Btn_ConfirmRemoval->OnClicked.AddUniqueDynamic(this, &UCNF_CardRemovalModal::OnConfirmButtonClicked);
	}
	if (Btn_BackToGrid)
	{
		Btn_BackToGrid->OnClicked.AddUniqueDynamic(this, &UCNF_CardRemovalModal::OnBackToGridButtonClicked);
	}
	if (Btn_Cancel)
	{
		Btn_Cancel->SetVisibility(bAllowCancel ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		Btn_Cancel->OnClicked.AddUniqueDynamic(this, &UCNF_CardRemovalModal::OnCancelButtonClicked);
	}

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Collapsed); // 기본 2단계 숨김
	}

	if (Text_ModalTitle)
	{
		Text_ModalTitle->SetText(CNFLOC("UI.RemovalModal.SelectCard", "제거할 카드를 선택하세요."));
	}

	RefreshDeckList();
}

void UCNF_CardRemovalModal::NativeDestruct()
{
	for (TObjectPtr<UCNF_CardWidget>& CardWidget : SpawnedCardWidgets)
	{
		if (CardWidget)
		{
			CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_CardRemovalModal::HandleCardWidgetClicked);
		}
	}
	SpawnedCardWidgets.Reset();

	if (Btn_ConfirmRemoval)
	{
		Btn_ConfirmRemoval->OnClicked.RemoveDynamic(this, &UCNF_CardRemovalModal::OnConfirmButtonClicked);
	}
	if (Btn_BackToGrid)
	{
		Btn_BackToGrid->OnClicked.RemoveDynamic(this, &UCNF_CardRemovalModal::OnBackToGridButtonClicked);
	}
	if (Btn_Cancel)
	{
		Btn_Cancel->OnClicked.RemoveDynamic(this, &UCNF_CardRemovalModal::OnCancelButtonClicked);
	}

	Super::NativeDestruct();
}

FReply UCNF_CardRemovalModal::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		// 2단계 (확인 오버레이)가 열려 있는 상태라면 1단계(덱 목록)로 먼저 되돌아감
		if (ConfirmOverlay && ConfirmOverlay->IsVisible())
		{
			CancelCardSelection();
			return FReply::Handled();
		}

		if (!bAllowCancel)
		{
			// 강제 제거/희생 이벤트에서는 ESC로 취소할 수 없음
			return FReply::Handled();
		}

		// 1단계 상태라면 모달 팝업 자체를 닫음
		ClosePopup();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCNF_CardRemovalModal::RefreshDeckList()
{
	for (TObjectPtr<UCNF_CardWidget>& CardWidget : SpawnedCardWidgets)
	{
		if (CardWidget)
		{
			CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_CardRemovalModal::HandleCardWidgetClicked);
		}
	}
	SpawnedCardWidgets.Reset();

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
			WrapBox_DeckCards = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass(), FName("DynamicRemovalWrapBox"));
			if (WrapBox_DeckCards)
			{
				if (UScrollBoxSlot* ScrollSlot = Cast<UScrollBoxSlot>(ScrollBox_DeckCards->AddChild(WrapBox_DeckCards)))
				{
					ScrollSlot->SetHorizontalAlignment(HAlign_Fill);
					ScrollSlot->SetVerticalAlignment(VAlign_Fill);
				}
				UE_LOG(LogCNF, Log, TEXT("[CardRemovalModal] 동적 WrapBox 생성 및 ScrollBox 추가 완료"));
			}
		}
	}

	if (WrapBox_DeckCards)
	{
		WrapBox_DeckCards->ClearChildren();
		WrapBox_DeckCards->SetHorizontalAlignment(HAlign_Center);
		WrapBox_DeckCards->SetInnerSlotPadding(FVector2D(16.f, 16.f));
		WrapBox_DeckCards->SetWrapSize(1650.f);
		WrapBox_DeckCards->SetExplicitWrapSize(true);
		WrapBox_DeckCards->SetVisibility(ESlateVisibility::Visible);
		WrapBox_DeckCards->SetClipping(EWidgetClipping::Inherit);
	}
	else if (ScrollBox_DeckCards)
	{
		ScrollBox_DeckCards->ClearChildren();
	}

	SelectedDeckIndex = INDEX_NONE;
	SelectedCardID = NAME_None;

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}

	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CardRemovalModal] GameInstance가 null"));
		return;
	}

	const TArray<FName>& MasterDeck = GI->MasterDeckCardIDs;

	for (int32 i = 0; i < MasterDeck.Num(); ++i)
	{
		const FName CardID = MasterDeck[i];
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
				CardWidget->HandIndex = i; // 덱 슬롯 번호 저장
				CardWidget->UpdateCardUI(CardDataTable);
				CardWidget->OnCardWidgetClicked.AddDynamic(this, &UCNF_CardRemovalModal::HandleCardWidgetClicked);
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
			}
		}
	}

	const int32 DisplayedChildCount = WrapBox_DeckCards ? WrapBox_DeckCards->GetChildrenCount() : (ScrollBox_DeckCards ? ScrollBox_DeckCards->GetChildrenCount() : 0);
	UE_LOG(LogCNF, Log, TEXT("[CardRemovalModal] 마스터 덱 총 %d장 전시 완료 (전시된 자식 수=%d, Scale=%.2f)"),
		MasterDeck.Num(), DisplayedChildCount, CardScaleInDeckView);
}

void UCNF_CardRemovalModal::OnLanguageRefreshed_Implementation()
{
	// 2단계 확인 오버레이가 열려 있고 선택된 카드가 있으면 프리뷰 카드만,
	// 그렇지 않으면 1단계 덱 목록 전체를 다시 그린다.
	if (ConfirmOverlay && ConfirmOverlay->IsVisible() && !SelectedCardID.IsNone())
	{
		UpdatePreviewCard();
	}
	else
	{
		RefreshDeckList();
	}
}

void UCNF_CardRemovalModal::SelectCardForRemoval(int32 DeckIndex, FName InCardID)
{
	SelectedDeckIndex = DeckIndex;
	SelectedCardID = InCardID;

	UE_LOG(LogCNF, Log, TEXT("[CardRemovalModal] 제거 대상 카드 선택됨: %s (인덱스 %d) ➔ 2단계 확인창 진입"),
		*SelectedCardID.ToString(), SelectedDeckIndex);

	UpdatePreviewCard();

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Visible);
	}
}

void UCNF_CardRemovalModal::UpdatePreviewCard()
{
	if (!CardWidgetClass || !NamedSlot_SelectedCard)
	{
		return;
	}

	UUserWidget* PreviewWidget = CreateWidget<UUserWidget>(this, CardWidgetClass);
	if (UCNF_CardWidget* CardWidget = Cast<UCNF_CardWidget>(PreviewWidget))
	{
		CardWidget->CardID = SelectedCardID;
		CardWidget->UpdateCardUI(CardDataTable);

		// 🎨 2단계 확인창 프리뷰 전용 ScaleBox: 슬롯 경계에 맞춰 카드 비율을 완벽히 유지하며 잘림 방지
		UScaleBox* ScaleBox = NewObject<UScaleBox>(this);
		ScaleBox->SetStretch(EStretch::ScaleToFit);
		ScaleBox->SetStretchDirection(EStretchDirection::Both);
		ScaleBox->SetClipping(EWidgetClipping::Inherit);
		ScaleBox->AddChild(CardWidget);

		NamedSlot_SelectedCard->SetContent(ScaleBox);
	}
}

void UCNF_CardRemovalModal::CancelCardSelection()
{
	SelectedDeckIndex = INDEX_NONE;
	SelectedCardID = NAME_None;

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}

	UE_LOG(LogCNF, Log, TEXT("[CardRemovalModal] 다시 고르기 ➔ 1단계 덱 목록 복귀"));
}

void UCNF_CardRemovalModal::ConfirmCardRemoval()
{
	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI || !GI->MasterDeckCardIDs.IsValidIndex(SelectedDeckIndex))
	{
		return;
	}

	// 🛡️ 상점 노드에서 띄워진 경우(비용 지불 서비스인 경우), 기구매 여부 및 골드 잔액을 사전 검증하여 무단/무료 카드 제거 방어
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (ACNF_PlayerController* CNFPC = Cast<ACNF_PlayerController>(PC))
		{
			if (CNFPC->IsPlayerInActiveShopNode())
			{
				if (GI->CachedShopStock.bCardRemovalPurchased)
				{
					UE_LOG(LogCNF, Warning, TEXT("[CardRemovalModal] 상점 카드 제거 서비스가 이미 이용 완료되어 취소"));
					ClosePopup();
					return;
				}

				const int32 RequiredCost = GI->GetCurrentCardRemovalCost();
				if (!GI->CanAffordGold(RequiredCost))
				{
					UE_LOG(LogCNF, Warning, TEXT("[CardRemovalModal] 골드 부족으로 카드 제거 취소 (소지=%dG, 필요=%dG)"),
						GI->PlayerGold, RequiredCost);
					ClosePopup();
					return;
				}
			}
		}
	}

	if (Btn_ConfirmRemoval)
	{
		Btn_ConfirmRemoval->SetIsEnabled(false);
	}

	const int32 TargetIndex = SelectedDeckIndex;
	SelectedDeckIndex = INDEX_NONE;

	const FName RemovedID = GI->MasterDeckCardIDs[TargetIndex];

	// 🛡️ DeckComponent에 단일 위임하여 MasterDeck, Deck, Hand, GI->MasterDeckCardIDs 원자적 동기화
	// (기존에는 GI->MasterDeckCardIDs에서 먼저 RemoveAt한 뒤 RemoveCardFromDeck을 또 호출하여 중복 카드가 2장 삭제되던 결함 수정)
	APlayerController* PC = GetOwningPlayer();
	ACNF_CharacterBase* PlayerChar = PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
	UCNF_DeckComponent* DeckComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_DeckComponent>() : nullptr;
	if (DeckComp)
	{
		DeckComp->RemoveCardFromDeck(TargetIndex);
		UE_LOG(LogCNF, Log, TEXT("[CardRemovalModal] DeckComponent 원자적 카드 제거 완료: %s (인덱스 %d)"),
			*RemovedID.ToString(), TargetIndex);
	}
	else
	{
		GI->MasterDeckCardIDs.RemoveAt(TargetIndex);
		GI->SaveSession();
	}

	UE_LOG(LogCNF, Log, TEXT("[CardRemovalModal] 카드 영구 제거 확정 및 세이브 저장 완료: %s (남은 덱=%d장)"),
		*RemovedID.ToString(), GI->MasterDeckCardIDs.Num());

	OnCardRemoved.Broadcast(RemovedID);
	ClosePopup();
}

void UCNF_CardRemovalModal::HandleCardWidgetClicked(UCNF_CardWidget* ClickedCard)
{
	if (ClickedCard)
	{
		SelectCardForRemoval(ClickedCard->HandIndex, ClickedCard->CardID);
	}
}

void UCNF_CardRemovalModal::OnConfirmButtonClicked()
{
	ConfirmCardRemoval();
}

void UCNF_CardRemovalModal::OnBackToGridButtonClicked()
{
	CancelCardSelection();
}

void UCNF_CardRemovalModal::OnCancelButtonClicked()
{
	// 🛡️ 2단계 확인 오버레이가 열려 있는 상태라면 전체 닫기가 아닌 1단계 덱 목록으로 복귀
	if (ConfirmOverlay && ConfirmOverlay->IsVisible())
	{
		CancelCardSelection();
		return;
	}

	if (!bAllowCancel)
	{
		return;
	}
	ClosePopup();
}

UCNF_GameInstance* UCNF_CardRemovalModal::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}
