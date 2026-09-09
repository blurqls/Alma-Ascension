// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardRemovalModal.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "UI/CNF_CardWidget.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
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
		CardDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_CardData")));
	}
	if (!CardWidgetClass)
	{
		CardWidgetClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_CardWidget.WBP_CardWidget_C"));
		if (!CardWidgetClass)
		{
			CardWidgetClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_Card.WBP_Card_C"));
		}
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
		Btn_Cancel->OnClicked.AddUniqueDynamic(this, &UCNF_CardRemovalModal::OnCancelButtonClicked);
	}

	if (ConfirmOverlay)
	{
		ConfirmOverlay->SetVisibility(ESlateVisibility::Collapsed); // 기본 2단계 숨김
	}

	if (Text_ModalTitle)
	{
		Text_ModalTitle->SetText(FText::FromString(TEXT("제거할 카드를 선택하세요.")));
	}

	RefreshDeckList();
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

		// 1단계 상태라면 모달 팝업 자체를 닫음
		ClosePopup();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCNF_CardRemovalModal::RefreshDeckList()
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
				
				if (WrapBox_DeckCards)
				{
					if (UWrapBoxSlot* WrapSlot = Cast<UWrapBoxSlot>(WrapBox_DeckCards->AddChildToWrapBox(CardWidget)))
					{
						WrapSlot->SetPadding(FMargin(12.f, 15.f));
						WrapSlot->SetHorizontalAlignment(HAlign_Center);
						WrapSlot->SetVerticalAlignment(VAlign_Center);
					}
				}
				else if (ScrollBox_DeckCards)
				{
					ScrollBox_DeckCards->AddChild(CardWidget);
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
	UE_LOG(LogCNF, Log, TEXT("[CardRemovalModal] 마스터 덱 총 %d장 전시 완료 (전시된 자식 수=%d)"),
		MasterDeck.Num(), DisplayedChildCount);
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
		NamedSlot_SelectedCard->SetContent(CardWidget);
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

	if (Btn_ConfirmRemoval)
	{
		Btn_ConfirmRemoval->SetIsEnabled(false);
	}

	const int32 TargetIndex = SelectedDeckIndex;
	SelectedDeckIndex = INDEX_NONE;

	const FName RemovedID = GI->MasterDeckCardIDs[TargetIndex];

	// 1. 마스터 덱에서 영구 삭제
	GI->MasterDeckCardIDs.RemoveAt(TargetIndex);

	// 2. 현재 살아있는 플레이어의 DeckComponent 에서도 실시간 제거
	APlayerController* PC = GetOwningPlayer();
	ACNF_CharacterBase* PlayerChar = PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
	if (PlayerChar)
	{
		if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
		{
			if (DeckComp->MasterDeck.IsValidIndex(TargetIndex) && DeckComp->MasterDeck[TargetIndex] == RemovedID)
			{
				DeckComp->MasterDeck.RemoveAt(TargetIndex);
			}
			else
			{
				DeckComp->MasterDeck.RemoveSingle(RemovedID);
			}
			DeckComp->Deck.RemoveSingle(RemovedID);
			DeckComp->Hand.RemoveSingle(RemovedID);
			DeckComp->DiscardPile.RemoveSingle(RemovedID);
			DeckComp->ExhaustPile.RemoveSingle(RemovedID);

			UE_LOG(LogCNF, Log, TEXT("[CardRemovalModal] 현재 플레이어 DeckComponent 에서도 카드 제거 반영: %s"),
				*RemovedID.ToString());
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[CardRemovalModal] 카드 영구 제거 확정: %s (남은 덱=%d장)"),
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
	ClosePopup();
}

UCNF_GameInstance* UCNF_CardRemovalModal::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}
