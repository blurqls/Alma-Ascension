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

	SetVisibility(ESlateVisibility::Visible);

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

	bIsProcessingSelection = false;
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
				CardWidget->CardID = CardID;
				CardWidget->HandIndex = i;
				CardWidget->UpdateCardUI(CardDataTable);
				CardWidget->OnCardWidgetClicked.AddDynamic(this, &UCNF_CardRewardDraft::HandleCardWidgetClicked);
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

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->AddCardToDeck(ChosenCardID);
		UE_LOG(LogCNF, Log, TEXT("[CardRewardDraft] 보상 카드 마스터 목록에 추가 완료: %s (현재 목록 크기: %d장)"),
			*ChosenCardID.ToString(), GI->MasterDeckCardIDs.Num());
	}

	// GameInstance::MasterDeckCardIDs 는 "다음에 캐릭터가 스폰될 때 주입될 마스터 목록"일 뿐이라
	// (ACNF_CharacterBase::BeginPlay 에서 딱 한 번만 주입됨), 이미 스폰되어 이번 런을 진행 중인
	// 캐릭터의 DeckComponent 에는 자동으로 반영되지 않는다. 지금 뽑고 있는 덱에도 즉시 반영되도록
	// 살아있는 플레이어 캐릭터의 DeckComponent 에 직접 추가한다.
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
		{
			if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
			{
				DeckComp->AddCardToDeck(ChosenCardID);
				UE_LOG(LogCNF, Log, TEXT("[CardRewardDraft] 진행 중인 DeckComponent 에도 즉시 반영: %s"), *ChosenCardID.ToString());
			}
			else
			{
				UE_LOG(LogCNF, Warning, TEXT("[CardRewardDraft] DeckComponent를 찾지 못함 - 이번 런에는 반영 안 됨"));
			}
		}
		else
		{
			UE_LOG(LogCNF, Warning, TEXT("[CardRewardDraft] PC->GetPawn() 캐스트 실패 - 이번 런에는 반영 안 됨"));
		}
	}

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
