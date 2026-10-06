// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardRewardDraft.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Core/CNF_GameInstance.h"
#include "UI/CNF_CardWidget.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SlateWrapperTypes.h"
#include "Blueprint/WidgetTree.h"
#include "GameFramework/PlayerController.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Subsystem/CNF_UISFXSubsystem.h"
#include "CodeNeonForge.h"

UCNF_CardRewardDraft::UCNF_CardRewardDraft(const FObjectInitializer& ObjectInitializer)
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

void UCNF_CardRewardDraft::NativeConstruct()
{
	Super::NativeConstruct();

	SetIsEnabled(true);
	SetVisibility(ESlateVisibility::Visible);
	bIsProcessingSelection = false;

	if (!CardDraftContainer && WidgetTree)
	{
		WidgetTree->ForEachWidget([this](UWidget* ChildWidget) {
			if (!CardDraftContainer)
			{
				if (UHorizontalBox* HBox = Cast<UHorizontalBox>(ChildWidget))
				{
					CardDraftContainer = HBox;
				}
				else if (UPanelWidget* Panel = Cast<UPanelWidget>(ChildWidget))
				{
					// 루트 캔버스 제외
					if (Panel != WidgetTree->RootWidget)
					{
						CardDraftContainer = Panel;
					}
				}
			}
		});
	}

	if (!CardDataTable)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			CardDataTable = GI->GetCardDataTable();
		}
	}
	if (!CardWidgetClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CardRewardDraft] CardWidgetClass가 null입니다. WBP_CardRewardDraft에서 지정해주세요."));
	}

	if (Btn_Skip)
	{
		Btn_Skip->SetIsEnabled(true);
		Btn_Skip->OnClicked.RemoveDynamic(this, &UCNF_CardRewardDraft::OnSkipButtonClicked);
		Btn_Skip->OnClicked.AddUniqueDynamic(this, &UCNF_CardRewardDraft::OnSkipButtonClicked);
	}

	if (Text_Title)
	{
		Text_Title->SetText(CNFLOC("UI.CardReward.Title", "카드 보상을 선택하세요"));
	}
}

void UCNF_CardRewardDraft::NativeDestruct()
{
	bIsProcessingSelection = false;

	for (TObjectPtr<UCNF_CardWidget>& CardWidget : SpawnedCardWidgets)
	{
		if (CardWidget)
		{
			CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_CardRewardDraft::HandleCardWidgetClicked);
		}
	}
	SpawnedCardWidgets.Reset();

	if (Btn_Skip)
	{
		Btn_Skip->OnClicked.RemoveDynamic(this, &UCNF_CardRewardDraft::OnSkipButtonClicked);
	}

	Super::NativeDestruct();
}

void UCNF_CardRewardDraft::OnLanguageRefreshed_Implementation()
{
	if (Text_Title)
	{
		Text_Title->SetText(CNFLOC("UI.CardReward.Title", "카드 보상을 선택하세요"));
	}

	// 스폰된 카드 위젯들의 이름/설명을 DataTable 에서 현재 언어로 다시 읽어 갱신
	for (const TObjectPtr<UCNF_CardWidget>& CardWidget : SpawnedCardWidgets)
	{
		if (CardWidget)
		{
			CardWidget->UpdateCardUI(CardDataTable);
		}
	}
}

void UCNF_CardRewardDraft::SetupRewardCards(const TArray<FName>& InCardOptions)
{
	for (TObjectPtr<UCNF_CardWidget>& CardWidget : SpawnedCardWidgets)
	{
		if (CardWidget)
		{
			CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_CardRewardDraft::HandleCardWidgetClicked);
		}
	}
	SpawnedCardWidgets.Reset();

	if (!CardDraftContainer && WidgetTree)
	{
		TArray<UWidget*> AllWidgets;
		WidgetTree->GetAllWidgets(AllWidgets);
		for (UWidget* W : AllWidgets)
		{
			if (UHorizontalBox* HBox = Cast<UHorizontalBox>(W))
			{
				CardDraftContainer = HBox;
				UE_LOG(LogCNF, Log, TEXT("[CardRewardDraft] HorizontalBox 자동 탐색 매칭 성공: %s"), *HBox->GetName());
				break;
			}
		}
	}

	if (!CardDraftContainer)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CardRewardDraft] CardDraftContainer가 null - WBP_CardRewardDraft 디자이너에서 HorizontalBox에 [변수 여부] 및 이름(CardDraftContainer) 확인 필요"));
		return;
	}

	SetIsEnabled(true);
	bIsProcessingSelection = false;
	if (Btn_Skip)
	{
		Btn_Skip->SetIsEnabled(true);
	}
	CardDraftContainer->ClearChildren();

	if (!CardWidgetClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CardRewardDraft] CardWidgetClass 미설정 - 카드 위젯을 생성할 수 없음"));
		return;
	}

	for (int32 i = 0; i < InCardOptions.Num(); ++i)
	{
		const FName CardID = InCardOptions[i];
		if (CardID.IsNone())
		{
			continue;
		}

		if (CardWidgetClass)
		{
			UUserWidget* CreatedWidget = CreateWidget<UUserWidget>(this, CardWidgetClass);
			if (UCNF_CardWidget* CardWidget = Cast<UCNF_CardWidget>(CreatedWidget))
			{
				CardWidget->SetIsEnabled(true);
				CardWidget->SetVisibility(ESlateVisibility::Visible);
				CardWidget->CardID = CardID;
				CardWidget->HandIndex = i;
				CardWidget->UpdateCardUI(CardDataTable);
				CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_CardRewardDraft::HandleCardWidgetClicked);
				CardWidget->OnCardWidgetClicked.AddUniqueDynamic(this, &UCNF_CardRewardDraft::HandleCardWidgetClicked);
				SpawnedCardWidgets.Add(CardWidget);

				if (UPanelSlot* ChildSlot = CardDraftContainer->AddChild(CardWidget))
				{
					if (UHorizontalBoxSlot* HBoxSlot = Cast<UHorizontalBoxSlot>(ChildSlot))
					{
						// 정확한 1:1:1 균등 3등분 분할 (각각 1/3 영역의 정중앙에 카드 배치)
						FSlateChildSize FillSize(ESlateSizeRule::Fill);
						FillSize.Value = 1.0f;
						HBoxSlot->SetSize(FillSize);
						HBoxSlot->SetHorizontalAlignment(HAlign_Center);
						HBoxSlot->SetVerticalAlignment(VAlign_Center);
					}
				}
			}
			else if (CreatedWidget)
			{
				CardDraftContainer->AddChild(CreatedWidget);
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[CardRewardDraft] 보상 카드 %d장 화면 배치 완료"), InCardOptions.Num());
}

void UCNF_CardRewardDraft::SelectCard(FName ChosenCardID)
{
	if (ChosenCardID.IsNone() || bIsProcessingSelection)
	{
		return;
	}
	bIsProcessingSelection = true;
	if (Btn_Skip)
	{
		Btn_Skip->SetIsEnabled(false);
	}
	for (const TObjectPtr<UCNF_CardWidget>& CardWidget : SpawnedCardWidgets)
	{
		if (CardWidget)
		{
			CardWidget->SetIsEnabled(false);
		}
	}
	UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::RewardCardSelect);

	UE_LOG(LogCNF, Log, TEXT("[CardRewardDraft] 보상 카드 선택: %s (서버 확정 RPC로 전달 준비)"), *ChosenCardID.ToString());

	OnCardRewardSelected.Broadcast(ChosenCardID);
	ClosePopup();
}

void UCNF_CardRewardDraft::HandleCardWidgetClicked(UCNF_CardWidget* ClickedCard)
{
	if (ClickedCard)
	{
		SelectCard(ClickedCard->CardID);
	}
}

void UCNF_CardRewardDraft::OnSkipButtonClicked()
{
	if (bIsProcessingSelection)
	{
		return;
	}
	bIsProcessingSelection = true;
	if (Btn_Skip)
	{
		Btn_Skip->SetIsEnabled(false);
	}
	for (const TObjectPtr<UCNF_CardWidget>& CardWidget : SpawnedCardWidgets)
	{
		if (CardWidget)
		{
			CardWidget->SetIsEnabled(false);
		}
	}

	// 🔊 [넘기기 전용 효과음] 카드 보상 건너뛰기 시 취소/닫기 전용 사운드 재생
	UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::ModalClose);

	UE_LOG(LogCNF, Log, TEXT("[CardRewardDraft] 카드 보상 건너뛰기(SKIP)"));
	OnCardRewardSkipped.Broadcast();
	ClosePopup();
}

void UCNF_CardRewardDraft::ClosePopup()
{
	if (!bIsProcessingSelection)
	{
		bIsProcessingSelection = true;
		UE_LOG(LogCNF, Log, TEXT("[CardRewardDraft] ClosePopup: 카드 미선택 상태로 닫힘 감지 ➔ OnCardRewardSkipped 브로드캐스트"));
		OnCardRewardSkipped.Broadcast();
	}

	Super::ClosePopup();
}

UCNF_GameInstance* UCNF_CardRewardDraft::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}
