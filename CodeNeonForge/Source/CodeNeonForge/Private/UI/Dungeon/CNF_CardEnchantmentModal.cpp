// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardEnchantmentModal.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/NamedSlot.h"
#include "Components/Image.h"
#include "Components/BackgroundBlur.h"
#include "Blueprint/WidgetTree.h"
#include "UI/CNF_CardWidget.h"
#include "Core/CNF_GameInstance.h"
#include "Component/CNF_DeckComponent.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Input/Reply.h"
#include "CodeNeonForge.h"

UCNF_CardEnchantmentModal::UCNF_CardEnchantmentModal(const FObjectInitializer& ObjectInitializer)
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
	else
	{
		static ConstructorHelpers::FClassFinder<UUserWidget> CardFinderOld(TEXT("/Game/UI/WBP_Card"));
		if (CardFinderOld.Succeeded())
		{
			CardWidgetClass = CardFinderOld.Class;
		}
	}
}

void UCNF_CardEnchantmentModal::NativeConstruct()
{
	Super::NativeConstruct();

	bIsProcessing = false;

	if (Image_DimBackground)
	{
		Image_DimBackground->SetColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
	}

	if (!CardDataTable)
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetWorld() ? GetWorld()->GetGameInstance() : nullptr))
		{
			CardDataTable = GI->GetCardDataTable();
		}
	}

	if (!CardWidgetClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CardEnchantmentModal] CardWidgetClass가 null입니다. WBP_CardEnchantmentModal에서 지정해주세요."));
	}

	if (Text_ModalTitle && FixedEnchantment == ECNF_CardEnchantment::None)
	{
		Text_ModalTitle->SetText(CNFLOC("UI.EnchantModal.SelectCard", "마법 부여할 카드를 선택하세요."));
	}

	if (Btn_Cancel)
	{
		Btn_Cancel->OnClicked.RemoveDynamic(this, &UCNF_CardEnchantmentModal::HandleCancelButtonClicked);
		Btn_Cancel->OnClicked.AddUniqueDynamic(this, &UCNF_CardEnchantmentModal::HandleCancelButtonClicked);
	}

	if (Btn_BackToGrid)
	{
		Btn_BackToGrid->OnClicked.RemoveDynamic(this, &UCNF_CardEnchantmentModal::CancelCardSelection);
		Btn_BackToGrid->OnClicked.AddUniqueDynamic(this, &UCNF_CardEnchantmentModal::CancelCardSelection);
	}

	if (Btn_ConfirmEnchant)
	{
		Btn_ConfirmEnchant->OnClicked.RemoveDynamic(this, &UCNF_CardEnchantmentModal::ConfirmEnchantment);
		Btn_ConfirmEnchant->OnClicked.AddUniqueDynamic(this, &UCNF_CardEnchantmentModal::ConfirmEnchantment);
	}

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}

	RefreshDeckList();
}

void UCNF_CardEnchantmentModal::NativeDestruct()
{
	// 🛡️ 모달이 확인/취소 없이 비정상 파괴되는 경우 EventManager 등의 소프트락을 방지하기 위해 취소 신호 브로드캐스트
	if (!bIsProcessing)
	{
		bIsProcessing = true;
		OnCardEnchanted.Broadcast(INDEX_NONE, NAME_None, ECNF_CardEnchantment::None);
	}

	for (auto& CardWidget : SpawnedCardWidgets)
	{
		if (CardWidget)
		{
			CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_CardEnchantmentModal::HandleCardWidgetClicked);
		}
	}
	SpawnedCardWidgets.Reset();

	if (Btn_Cancel)
	{
		Btn_Cancel->OnClicked.RemoveDynamic(this, &UCNF_CardEnchantmentModal::HandleCancelButtonClicked);
	}
	if (Btn_BackToGrid)
	{
		Btn_BackToGrid->OnClicked.RemoveDynamic(this, &UCNF_CardEnchantmentModal::CancelCardSelection);
	}
	if (Btn_ConfirmEnchant)
	{
		Btn_ConfirmEnchant->OnClicked.RemoveDynamic(this, &UCNF_CardEnchantmentModal::ConfirmEnchantment);
	}

	Super::NativeDestruct();
}

FReply UCNF_CardEnchantmentModal::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (ConfirmOverlay && ConfirmOverlay->GetVisibility() == ESlateVisibility::Visible)
		{
			CancelCardSelection();
			return FReply::Handled();
		}

		// 1단계(덱 목록) 상태에서 Escape는 취소 버튼과 동일하게 취급한다.
		HandleCancelButtonClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCNF_CardEnchantmentModal::SetFixedEnchantment(ECNF_CardEnchantment InFixedEnc)
{
	FixedEnchantment = InFixedEnc;
	SelectedEnchantment = InFixedEnc;

	if (FixedEnchantment != ECNF_CardEnchantment::None && Text_ModalTitle)
	{
		const FText EncText = FCNF_CardDataRow::GetEnchantmentText(FixedEnchantment);
		Text_ModalTitle->SetText(FText::Format(CNFLOC("UI.EnchantModal.SelectCardFmt", "{0} 마법을 부여할 카드를 선택하세요."), EncText));
	}

	if (IsConstructed())
	{
		RefreshDeckList();
	}
}

void UCNF_CardEnchantmentModal::RefreshDeckList()
{
	if (!CardDataTable)
	{
		CardDataTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_CardData.DT_CardData"));
	}

	if (WidgetTree)
	{
		if (!ScrollBox_DeckCards)
		{
			ScrollBox_DeckCards = Cast<UScrollBox>(WidgetTree->FindWidget(FName("ScrollBox_DeckCards")));
		}
		if (!WrapBox_DeckCards)
		{
			WrapBox_DeckCards = Cast<UWrapBox>(WidgetTree->FindWidget(FName("WrapBox_DeckCards")));
		}

		if (!WrapBox_DeckCards && ScrollBox_DeckCards)
		{
			WrapBox_DeckCards = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass(), FName("DynamicEnchantWrapBox"));
			if (WrapBox_DeckCards)
			{
				if (UScrollBoxSlot* ScrollSlot = Cast<UScrollBoxSlot>(ScrollBox_DeckCards->AddChild(WrapBox_DeckCards)))
				{
					ScrollSlot->SetHorizontalAlignment(HAlign_Fill);
					ScrollSlot->SetVerticalAlignment(VAlign_Fill);
				}
			}
		}
	}

	for (auto& CardWidget : SpawnedCardWidgets)
	{
		if (CardWidget)
		{
			CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_CardEnchantmentModal::HandleCardWidgetClicked);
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
	bIsProcessing = false;

	if (Btn_ConfirmEnchant)
	{
		Btn_ConfirmEnchant->SetIsEnabled(true);
	}
	if (Btn_Cancel)
	{
		Btn_Cancel->SetIsEnabled(true);
	}

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}

	UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance());
	if (!GI) return;

	if (!CardWidgetClass) return;

	const TArray<FName>& MasterDeck = GI->MasterDeckCardIDs;

	for (int32 i = 0; i < MasterDeck.Num(); ++i)
	{
		const FName CardID = MasterDeck[i];
		if (CardID.IsNone()) continue;

		// ⭐️ 1. 이미 마법 부여(인챈트)가 완료된 카드는 부여 대상 목록에서 제외
		const ECNF_CardEnchantment ExistingEnc = FCNF_CardDataRow::ParseEnchantmentFromCardID(CardID);
		if (ExistingEnc != ECNF_CardEnchantment::None)
		{
			continue;
		}

		// ⭐️ 2. 인챈트 속성 카드 유형 호환성 검증 (공격 전용: Sharp, Venom, Tempest, OrmaEmber, Vitality / 방어 전용: Reflex, Binding)
		if (CardDataTable)
		{
			FName BaseCardID;
			bool bIsUpgraded = false;
			int32 UpgradeLevel = 0;
			ECNF_CardEnchantment DummyEnc = ECNF_CardEnchantment::None;
			FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded, UpgradeLevel, DummyEnc);

			if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("EnchantmentModalCheck")))
			{
				if (Row->Enchantment != ECNF_CardEnchantment::None)
				{
					continue; // 데이터 테이블 원본 행에 기본 인챈트가 부여되어 있는 카드도 제외
				}

				if (FixedEnchantment != ECNF_CardEnchantment::None && !FCNF_CardDataRow::IsEnchantmentCompatibleWithCard(FixedEnchantment, Row->CardType))
				{
					continue; // 호환되지 않는 카드는 모달 선택 그리드에서 비표시
				}
			}
		}

		UUserWidget* CreatedWidget = CreateWidget<UUserWidget>(this, CardWidgetClass);
		if (UCNF_CardWidget* CardWidget = Cast<UCNF_CardWidget>(CreatedWidget))
		{
			CardWidget->CardID = CardID;
			CardWidget->HandIndex = i;
			CardWidget->UpdateCardUI(CardDataTable);

			// 1단계 카드를 클릭하면 2단계 마법 부여 선택으로 진입하도록 바인딩
			CardWidget->OnCardWidgetClicked.AddUniqueDynamic(this, &UCNF_CardEnchantmentModal::HandleCardWidgetClicked);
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
	}
}

void UCNF_CardEnchantmentModal::OnLanguageRefreshed_Implementation()
{
	// 2단계 오버레이가 열려 있고 선택된 카드가 있으면 프리뷰만 다시 그리고,
	// 그렇지 않으면 1단계 덱 목록 전체를 다시 그린다.
	if (ConfirmOverlay && ConfirmOverlay->GetVisibility() == ESlateVisibility::Visible && !SelectedCardID.IsNone())
	{
		UpdatePreviewCards();
	}
	else
	{
		RefreshDeckList();
	}
}

void UCNF_CardEnchantmentModal::HandleCardWidgetClicked(UCNF_CardWidget* ClickedCard)
{
	if (!ClickedCard) return;
	SelectCardForEnchantment(ClickedCard->HandIndex, ClickedCard->CardID);
}

void UCNF_CardEnchantmentModal::SelectCardForEnchantment(int32 DeckIndex, FName InCardID)
{
	SelectedDeckIndex = DeckIndex;
	SelectedCardID = InCardID;
	if (FixedEnchantment != ECNF_CardEnchantment::None)
	{
		SelectedEnchantment = FixedEnchantment;
	}

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Visible);
	}
	if (Panel_DeckView)
	{
		Panel_DeckView->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	UpdatePreviewCards();
}

void UCNF_CardEnchantmentModal::UpdatePreviewCards()
{
	if (!CardWidgetClass) return;

	// 원본 카드 프리뷰 (슬롯 경계에 맞춰 잘림 방지)
	if (NamedSlot_OriginalCard)
	{
		UCNF_CardWidget* BeforeW = CreateWidget<UCNF_CardWidget>(this, CardWidgetClass);
		if (BeforeW)
		{
			BeforeW->CardID = SelectedCardID;
			BeforeW->UpdateCardUI(CardDataTable);

			UScaleBox* ScaleBox = NewObject<UScaleBox>(this);
			ScaleBox->SetStretch(EStretch::ScaleToFit);
			ScaleBox->SetStretchDirection(EStretchDirection::Both);
			ScaleBox->SetClipping(EWidgetClipping::Inherit);
			ScaleBox->AddChild(BeforeW);

			NamedSlot_OriginalCard->SetContent(ScaleBox);
		}
	}

	// 마법 부여 적용 예상 카드 프리뷰 (슬롯 경계에 맞춰 잘림 방지)
	if (NamedSlot_EnchantedPreviewCard)
	{
		UCNF_CardWidget* AfterW = CreateWidget<UCNF_CardWidget>(this, CardWidgetClass);
		if (AfterW)
		{
			AfterW->CardID = SelectedCardID;
			AfterW->PreviewEnchantment = SelectedEnchantment;
			AfterW->UpdateCardUI(CardDataTable);

			UScaleBox* ScaleBox = NewObject<UScaleBox>(this);
			ScaleBox->SetStretch(EStretch::ScaleToFit);
			ScaleBox->SetStretchDirection(EStretchDirection::Both);
			ScaleBox->SetClipping(EWidgetClipping::Inherit);
			ScaleBox->AddChild(AfterW);

			NamedSlot_EnchantedPreviewCard->SetContent(ScaleBox);
		}
	}
}

void UCNF_CardEnchantmentModal::CancelCardSelection()
{
	SelectedDeckIndex = INDEX_NONE;
	SelectedCardID = NAME_None;

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UCNF_CardEnchantmentModal::ConfirmEnchantment()
{
	if (bIsProcessing || SelectedCardID.IsNone() || SelectedEnchantment == ECNF_CardEnchantment::None)
	{
		return;
	}
	bIsProcessing = true;

	if (Btn_ConfirmEnchant)
	{
		Btn_ConfirmEnchant->SetIsEnabled(false);
	}
	if (Btn_Cancel)
	{
		Btn_Cancel->SetIsEnabled(false);
	}

	const int32 SavedDeckIndex = SelectedDeckIndex;
	const FName SavedCardID = SelectedCardID;
	const ECNF_CardEnchantment SavedEnchantment = SelectedEnchantment;

	SelectedDeckIndex = INDEX_NONE;
	SelectedCardID = NAME_None;
	SelectedEnchantment = ECNF_CardEnchantment::None;

	UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance());
	if (GI)
	{
		UE_LOG(LogCNF, Log, TEXT("[EnchantmentModal] 카드 %s 에 마법 부여 %d 확정 적용 완료!"), *SavedCardID.ToString(), (int32)SavedEnchantment);
	}

	OnCardEnchanted.Broadcast(SavedDeckIndex, SavedCardID, SavedEnchantment);
	ClosePopup();
}

void UCNF_CardEnchantmentModal::HandleCancelButtonClicked()
{
	// 🛡️ 2단계 확인 오버레이가 열려 있는 상태라면 전체 취소가 아닌 1단계 덱 목록으로 복귀
	if (ConfirmOverlay && (ConfirmOverlay->GetVisibility() == ESlateVisibility::Visible || ConfirmOverlay->IsVisible()))
	{
		CancelCardSelection();
		return;
	}

	if (bIsProcessing)
	{
		return;
	}
	bIsProcessing = true;

	if (Btn_ConfirmEnchant)
	{
		Btn_ConfirmEnchant->SetIsEnabled(false);
	}
	if (Btn_Cancel)
	{
		Btn_Cancel->SetIsEnabled(false);
	}

	UE_LOG(LogCNF, Log, TEXT("[EnchantmentModal] 마법 부여 취소 - 인챈트 미적용으로 진행"));

	OnCardEnchanted.Broadcast(INDEX_NONE, NAME_None, ECNF_CardEnchantment::None);
	ClosePopup();
}
