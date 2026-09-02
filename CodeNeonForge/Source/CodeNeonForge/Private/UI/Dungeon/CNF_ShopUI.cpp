#include "UI/Dungeon/CNF_ShopUI.h"
#include "UI/Dungeon/CNF_ShopItemWidget.h"
#include "UI/Dungeon/CNF_CardRemovalModal.h"
#include "UI/CNF_CardWidget.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Component/CNF_PotionComponent.h"
#include "GameFramework/PlayerController.h"
#include "Data/CNF_CardDataRow.h"
#include "Data/CNF_RelicDataRow.h"
#include "Data/CNF_PotionDataRow.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "UI/Dungeon/CNF_DungeonStatusBar.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/OverlaySlot.h"
#include "CodeNeonForge.h"

UCNF_ShopUI::UCNF_ShopUI(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FClassFinder<UUserWidget> ShopItemFinder(TEXT("/Game/UI/Dungeon/WBP_ShopItem"));
	if (ShopItemFinder.Succeeded())
	{
		ShopItemWidgetClass = ShopItemFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> CardWidgetFinder(TEXT("/Game/UI/WBP_CardWidget"));
	if (CardWidgetFinder.Succeeded())
	{
		CardWidgetClass = CardWidgetFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> RemovalFinder(TEXT("/Game/UI/Dungeon/WBP_CardRemovalModal"));
	if (RemovalFinder.Succeeded())
	{
		CardRemovalModalClass = RemovalFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_DungeonStatusBar> StatusBarFinder(TEXT("/Game/UI/Dungeon/WBP_DungeonStatusBar"));
	if (StatusBarFinder.Succeeded())
	{
		DungeonStatusBarClass = StatusBarFinder.Class;
	}

	static ConstructorHelpers::FObjectFinder<UDataTable> CardDTFinder(TEXT("/Game/Data/DT_CardData"));
	if (CardDTFinder.Succeeded())
	{
		CardDataTable = CardDTFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UDataTable> RelicDTFinder(TEXT("/Game/Data/DT_RelicData"));
	if (RelicDTFinder.Succeeded())
	{
		RelicDataTable = RelicDTFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UDataTable> PotionDTFinder(TEXT("/Game/Data/DT_PotionData"));
	if (PotionDTFinder.Succeeded())
	{
		PotionDataTable = PotionDTFinder.Object;
	}
}

void UCNF_ShopUI::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::Visible);

	if (!ShopItemWidgetClass)
	{
		ShopItemWidgetClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_ShopItem.WBP_ShopItem_C"));
	}
	if (!CardWidgetClass)
	{
		CardWidgetClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_CardWidget.WBP_CardWidget_C"));
		if (!CardWidgetClass)
		{
			CardWidgetClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_Card.WBP_Card_C"));
		}
	}
	if (!CardRemovalModalClass)
	{
		CardRemovalModalClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_CardRemovalModal.WBP_CardRemovalModal_C"));
	}
	if (!CardDataTable)
	{
		CardDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_CardData")));
	}
	if (!RelicDataTable)
	{
		RelicDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_RelicData")));
	}
	if (!PotionDataTable)
	{
		PotionDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_PotionData")));
	}

	if (Btn_Close)
	{
		Btn_Close->OnClicked.RemoveDynamic(this, &UCNF_ShopUI::OnCloseClicked);
		Btn_Close->OnClicked.AddUniqueDynamic(this, &UCNF_ShopUI::OnCloseClicked);
	}
	if (Btn_CardRemoval)
	{
		Btn_CardRemoval->OnClicked.RemoveDynamic(this, &UCNF_ShopUI::OnCardRemovalClicked);
		Btn_CardRemoval->OnClicked.AddUniqueDynamic(this, &UCNF_ShopUI::OnCardRemovalClicked);
	}

	if (Text_CardRemovalCost)
	{
		if (UCNF_GameInstance* GI = GetCNFGameInstance())
		{
			Text_CardRemovalCost->SetText(FText::AsNumber(GI->GetCurrentCardRemovalCost()));
		}
		else
		{
			Text_CardRemovalCost->SetText(FText::AsNumber(CardRemovalCost));
		}
	}

	RefreshGoldUI();
	GenerateShopStock();
}

void UCNF_ShopUI::RefreshGoldUI()
{
	if (Text_PlayerGold)
	{
		if (UCNF_GameInstance* GI = GetCNFGameInstance())
		{
			Text_PlayerGold->SetText(FText::AsNumber(GI->PlayerGold));
		}
	}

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
			WBP_DungeonStatusBar = WidgetTree->ConstructWidget<UCNF_DungeonStatusBar>(DungeonStatusBarClass, FName("DynamicShopDungeonStatusBar"));
			if (WBP_DungeonStatusBar)
			{
				WBP_DungeonStatusBar->AddToViewport(100);
			}
		}
	}

	if (WBP_DungeonStatusBar)
	{
		WBP_DungeonStatusBar->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		WBP_DungeonStatusBar->RefreshGoldAndFloorText();

		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(WBP_DungeonStatusBar->Slot))
		{
			CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f));
			CanvasSlot->SetOffsets(FMargin(0.0f, 0.0f, 0.0f, 80.0f));
			CanvasSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		}
		else if (UOverlaySlot* OverlaySlot = Cast<UOverlaySlot>(WBP_DungeonStatusBar->Slot))
		{
			OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
			OverlaySlot->SetVerticalAlignment(VAlign_Top);
		}
	}

	// ⭐️ 상단 바(Height 80px)와 상점 메인 레이아웃 겹침 방지 (구형 타이틀/골드 텍스트 정리 및 탑 여백 85px 강제 보정)
	if (WidgetTree)
	{
		TArray<UWidget*> AllWidgets;
		WidgetTree->GetAllWidgets(AllWidgets);
		for (UWidget* W : AllWidgets)
		{
			if (W && W != WBP_DungeonStatusBar)
			{
				const FString NameLower = W->GetName().ToLower();
				if (NameLower.Contains(TEXT("title")) || NameLower.Contains(TEXT("header")) || NameLower.Contains(TEXT("yellowline")))
				{
					W->SetVisibility(ESlateVisibility::Collapsed);
				}
				else if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(W->Slot))
				{
					if (NameLower.Contains(TEXT("main")) || NameLower.Contains(TEXT("content")) || NameLower.Contains(TEXT("panel")))
					{
						FMargin Offsets = CanvasSlot->GetOffsets();
						if (Offsets.Top < 80.0f)
						{
							Offsets.Top = 85.0f;
							CanvasSlot->SetOffsets(Offsets);
						}
					}
				}
			}
		}
	}
}

void UCNF_ShopUI::GenerateShopStock()
{
	// 컨테이너가 널인 경우 WidgetTree에서 자동 탐색
	if (WidgetTree)
	{
		TArray<UWidget*> AllWidgets;
		WidgetTree->GetAllWidgets(AllWidgets);
		for (UWidget* W : AllWidgets)
		{
			if (UPanelWidget* Panel = Cast<UPanelWidget>(W))
			{
				const FString NameLower = Panel->GetName().ToLower();
				if (!CardContainer && (NameLower.Contains(TEXT("card")) || NameLower.Contains(TEXT("deck"))))
				{
					CardContainer = Panel;
					UE_LOG(LogCNF, Log, TEXT("[ShopUI] CardContainer 자동 탐색 바인딩 완료: %s"), *Panel->GetName());
				}
				else if (!RelicContainer && NameLower.Contains(TEXT("relic")))
				{
					RelicContainer = Panel;
					UE_LOG(LogCNF, Log, TEXT("[ShopUI] RelicContainer 자동 탐색 바인딩 완료: %s"), *Panel->GetName());
				}
				else if (!PotionContainer && NameLower.Contains(TEXT("potion")))
				{
					PotionContainer = Panel;
					UE_LOG(LogCNF, Log, TEXT("[ShopUI] PotionContainer 자동 탐색 바인딩 완료: %s"), *Panel->GetName());
				}
			}
		}
	}

	if (!ShopItemWidgetClass)
	{
		ShopItemWidgetClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_ShopItem.WBP_ShopItem_C"));
	}

	if (!CardWidgetClass)
	{
		CardWidgetClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_CardWidget.WBP_CardWidget_C"));
		if (!CardWidgetClass)
		{
			CardWidgetClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_Card.WBP_Card_C"));
		}
	}

	// ─── 1. 판매 카드 무작위 추출 및 WBP_CardWidget 기반 생성 ───────────────────────
	if (CardContainer && CardDataTable)
	{
		CardContainer->ClearChildren();
		ActiveCardEntries.Empty();

		TArray<FName> RowNames = CardDataTable->GetRowNames();

		// Basic 등급 및 상태이상/저주 카드는 상점 판매 목록에서 제외
		RowNames.RemoveAll([this](const FName& RowName) {
			if (const FCNF_CardDataRow* CardRow = CardDataTable->FindRow<FCNF_CardDataRow>(RowName, TEXT("ShopCardFilter")))
			{
				if (CardRow->CardRarity == ECNF_CardRarity::Basic ||
					CardRow->CardType == ECNF_CardType::Status ||
					CardRow->CardType == ECNF_CardType::Curse)
				{
					return true;
				}
			}
			return false;
		});

		// Fisher-Yates 셔플
		for (int32 i = RowNames.Num() - 1; i > 0; --i)
		{
			const int32 j = FMath::RandRange(0, i);
			RowNames.Swap(i, j);
		}

		const int32 SpawnCount = FMath::Min(CardStockCount, RowNames.Num());
		for (int32 i = 0; i < SpawnCount; ++i)
		{
			const FName CardID = RowNames[i];
			const FCNF_CardDataRow* CardRow = CardDataTable->FindRow<FCNF_CardDataRow>(CardID, TEXT("ShopCardStock"));
			if (!CardRow) continue;

			const int32 Price = CalculateCardPrice(CardRow->CardRarity);

			// 각 카드를 카드 본체 + 하단 가격 버튼으로 구성된 슬롯 생성
			UVerticalBox* SlotBox = NewObject<UVerticalBox>(this);
			if (!SlotBox) continue;

			UCNF_CardWidget* CardWidget = nullptr;
			if (CardWidgetClass)
			{
				CardWidget = CreateWidget<UCNF_CardWidget>(this, CardWidgetClass);
				if (CardWidget)
				{
					CardWidget->CardID = CardID;
					CardWidget->HandIndex = i;
					CardWidget->UpdateCardUI(CardDataTable);
					CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_ShopUI::HandleShopCardClicked);
					CardWidget->OnCardWidgetClicked.AddUniqueDynamic(this, &UCNF_ShopUI::HandleShopCardClicked);

					if (UVerticalBoxSlot* VSlot = SlotBox->AddChildToVerticalBox(CardWidget))
					{
						VSlot->SetHorizontalAlignment(HAlign_Center);
						VSlot->SetVerticalAlignment(VAlign_Center);
						VSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
					}
				}
			}

			// 가격 및 구매 버튼
			UButton* BuyBtn = NewObject<UButton>(this);
			UTextBlock* PriceText = NewObject<UTextBlock>(this);
			if (BuyBtn && PriceText)
			{
				PriceText->SetText(FText::Format(NSLOCTEXT("Shop", "PriceFmt", "💰 {0} G"), FText::AsNumber(Price)));
				PriceText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.1f, 1.0f)));

				FSlateFontInfo FontInfo = PriceText->GetFont();
				FontInfo.Size = 13;
				PriceText->SetFont(FontInfo);

				BuyBtn->AddChild(PriceText);
				BuyBtn->OnClicked.RemoveDynamic(this, &UCNF_ShopUI::OnShopCardButtonClicked);
				BuyBtn->OnClicked.AddUniqueDynamic(this, &UCNF_ShopUI::OnShopCardButtonClicked);

				if (UVerticalBoxSlot* VSlot = SlotBox->AddChildToVerticalBox(BuyBtn))
				{
					VSlot->SetHorizontalAlignment(HAlign_Center);
					VSlot->SetVerticalAlignment(VAlign_Center);
					VSlot->SetPadding(FMargin(4.f, 2.f, 4.f, 2.f));
				}
			}

			FCNF_ShopCardEntry Entry;
			Entry.CardID = CardID;
			Entry.Price = Price;
			Entry.CardWidget = CardWidget;
			Entry.BuyButton = BuyBtn;
			Entry.PriceText = PriceText;
			Entry.bSoldOut = false;
			ActiveCardEntries.Add(Entry);

			if (UPanelSlot* ChildSlot = CardContainer->AddChild(SlotBox))
			{
				if (UHorizontalBoxSlot* HSlot = Cast<UHorizontalBoxSlot>(ChildSlot))
				{
					FSlateChildSize SizeRule(ESlateSizeRule::Fill);
					SizeRule.Value = 1.0f;
					HSlot->SetSize(SizeRule);
					HSlot->SetPadding(FMargin(8.f, 2.f, 8.f, 2.f));
					HSlot->SetHorizontalAlignment(HAlign_Center);
					HSlot->SetVerticalAlignment(VAlign_Center);
				}
			}

			UE_LOG(LogCNF, Log, TEXT("[ShopUI] 카드 상품 등록 (WBP_CardWidget): %s (%d G)"), *CardID.ToString(), Price);
		}
	}

	// ─── 2. 판매 성유물 무작위 추출 및 생성 ───────────────────────────────────────────
	if (RelicContainer && RelicDataTable && ShopItemWidgetClass)
	{
		RelicContainer->ClearChildren();
		TArray<FName> RelicRowNames = RelicDataTable->GetRowNames();
		UCNF_GameInstance* GI = GetCNFGameInstance();

		TArray<FName> FilteredRelicNames;
		for (const FName& RName : RelicRowNames)
		{
			if (!GI || !GI->AcquiredRelicIDs.Contains(RName))
			{
				FilteredRelicNames.Add(RName);
			}
		}

		for (int32 i = FilteredRelicNames.Num() - 1; i > 0; --i)
		{
			const int32 j = FMath::RandRange(0, i);
			FilteredRelicNames.Swap(i, j);
		}

		const int32 SpawnCount = FMath::Min(RelicStockCount, FilteredRelicNames.Num());
		for (int32 i = 0; i < SpawnCount; ++i)
		{
			const FName RelicID = FilteredRelicNames[i];
			const FCNF_RelicDataRow* RelicRow = RelicDataTable->FindRow<FCNF_RelicDataRow>(RelicID, TEXT("ShopRelicStock"));
			if (!RelicRow) continue;

			if (UCNF_ShopItemWidget* ItemWidget = CreateWidget<UCNF_ShopItemWidget>(this, ShopItemWidgetClass))
			{
				const int32 Price = CalculateRelicPrice(RelicRow->bIsRecipeExclusive);
				UTexture2D* Icon = RelicRow->RelicIcon.LoadSynchronous();
				ItemWidget->SetupRelicItem(RelicID, Price, Icon, RelicRow->RelicName, RelicRow->Description, this);

				if (UPanelSlot* ChildSlot = RelicContainer->AddChild(ItemWidget))
				{
					if (UHorizontalBoxSlot* HSlot = Cast<UHorizontalBoxSlot>(ChildSlot))
					{
						FSlateChildSize SizeRule(ESlateSizeRule::Fill);
						SizeRule.Value = 1.0f;
						HSlot->SetSize(SizeRule);
						HSlot->SetPadding(FMargin(12.f, 4.f, 12.f, 4.f));
						HSlot->SetHorizontalAlignment(HAlign_Center);
						HSlot->SetVerticalAlignment(VAlign_Center);
					}
				}
				UE_LOG(LogCNF, Log, TEXT("[ShopUI] 성유물 상품 등록: %s (%d G)"), *RelicID.ToString(), Price);
			}
		}
	}

	// ─── 3. 판매 물약 무작위 추출 및 생성 ───────────────────────────────────────────
	if (PotionContainer && PotionDataTable && ShopItemWidgetClass)
	{
		PotionContainer->ClearChildren();
		TArray<FName> PotionRowNames = PotionDataTable->GetRowNames();

		for (int32 i = PotionRowNames.Num() - 1; i > 0; --i)
		{
			const int32 j = FMath::RandRange(0, i);
			PotionRowNames.Swap(i, j);
		}

		const int32 PotionStockCount = 3;
		const int32 SpawnCount = FMath::Min(PotionStockCount, PotionRowNames.Num());
		for (int32 i = 0; i < SpawnCount; ++i)
		{
			const FName PotionID = PotionRowNames[i];
			const FCNF_PotionDataRow* PotionRow = PotionDataTable->FindRow<FCNF_PotionDataRow>(PotionID, TEXT("ShopPotionStock"));
			if (!PotionRow) continue;

			if (UCNF_ShopItemWidget* ItemWidget = CreateWidget<UCNF_ShopItemWidget>(this, ShopItemWidgetClass))
			{
				const int32 Price = FMath::RandRange(40, 60);
				UTexture2D* Icon = PotionRow->PotionIcon.LoadSynchronous();

				FText PotionDesc;
				switch (PotionRow->EffectType)
				{
				case ECNF_PotionEffectType::Heal:
					PotionDesc = FText::Format(NSLOCTEXT("Shop", "PotionHeal", "체력 {0} 회복"), FText::AsNumber(FMath::RoundToInt(PotionRow->Value)));
					break;
				case ECNF_PotionEffectType::Energy:
					PotionDesc = FText::Format(NSLOCTEXT("Shop", "PotionEnergy", "마나 +{0}"), FText::AsNumber(FMath::RoundToInt(PotionRow->Value)));
					break;
				case ECNF_PotionEffectType::Block:
					PotionDesc = FText::Format(NSLOCTEXT("Shop", "PotionBlock", "방어도 +{0}"), FText::AsNumber(FMath::RoundToInt(PotionRow->Value)));
					break;
				case ECNF_PotionEffectType::DebuffWeak:
					PotionDesc = FText::Format(NSLOCTEXT("Shop", "PotionWeak", "약화 {0}턴 부여"), FText::AsNumber(FMath::RoundToInt(PotionRow->Value)));
					break;
				case ECNF_PotionEffectType::BombDamage:
					PotionDesc = FText::Format(NSLOCTEXT("Shop", "PotionBomb", "대미지 {0} 입힘"), FText::AsNumber(FMath::RoundToInt(PotionRow->Value)));
					break;
				default:
					PotionDesc = NSLOCTEXT("Shop", "PotionDefault", "특수 효과 물약");
					break;
				}

				ItemWidget->SetupPotionItem(PotionID, Price, Icon, PotionRow->PotionName, PotionDesc, this);

				if (UPanelSlot* ChildSlot = PotionContainer->AddChild(ItemWidget))
				{
					if (UHorizontalBoxSlot* HSlot = Cast<UHorizontalBoxSlot>(ChildSlot))
					{
						FSlateChildSize SizeRule(ESlateSizeRule::Fill);
						SizeRule.Value = 1.0f;
						HSlot->SetSize(SizeRule);
						HSlot->SetPadding(FMargin(12.f, 4.f, 12.f, 4.f));
						HSlot->SetHorizontalAlignment(HAlign_Center);
						HSlot->SetVerticalAlignment(VAlign_Center);
					}
				}
				UE_LOG(LogCNF, Log, TEXT("[ShopUI] 물약 상품 등록: %s (%d G)"), *PotionID.ToString(), Price);
			}
		}
	}
}

void UCNF_ShopUI::OnShopCardButtonClicked()
{
	for (FCNF_ShopCardEntry& Entry : ActiveCardEntries)
	{
		if (Entry.BuyButton.IsValid() && Entry.BuyButton->IsHovered())
		{
			HandleShopCardClicked(Entry.CardWidget.Get());
			break;
		}
	}
}

void UCNF_ShopUI::HandleShopCardClicked(UCNF_CardWidget* ClickedCard)
{
	if (!ClickedCard)
	{
		return;
	}

	for (FCNF_ShopCardEntry& Entry : ActiveCardEntries)
	{
		if (Entry.CardWidget.Get() == ClickedCard)
		{
			if (Entry.bSoldOut)
			{
				return;
			}

			if (TryPurchaseCard(Entry.CardID, Entry.Price))
			{
				Entry.bSoldOut = true;
				ClickedCard->SetRenderOpacity(0.35f);
				ClickedCard->SetIsEnabled(false);

				if (Entry.PriceText.IsValid())
				{
					Entry.PriceText->SetText(NSLOCTEXT("Shop", "SoldOut", "품절 (SOLD)"));
					Entry.PriceText->SetColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f, 0.8f)));
				}
				if (Entry.BuyButton.IsValid())
				{
					Entry.BuyButton->SetIsEnabled(false);
				}
			}
			break;
		}
	}
}

bool UCNF_ShopUI::TryPurchaseCard(FName CardID, int32 Price)
{
	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return false;
	}

	if (GI->PlayerGold < Price)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 카드 구매 실패: 골드 부족 (소지=%dG, 가격=%dG)"), GI->PlayerGold, Price);
		return false;
	}

	GI->PlayerGold -= Price;
	GI->AddCardToDeck(CardID);

	if (APlayerController* PC = GetOwningPlayer())
	{
		if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
		{
			if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
			{
				DeckComp->AddCardToDeck(CardID);
			}
		}
	}

	RefreshGoldUI();

	UE_LOG(LogCNF, Log, TEXT("[ShopUI] 카드 구매 성공: %s (남은 골드: %dG)"), *CardID.ToString(), GI->PlayerGold);
	return true;
}

bool UCNF_ShopUI::TryPurchaseRelic(FName RelicID, int32 Price)
{
	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return false;
	}

	if (GI->PlayerGold < Price)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 성유물 구매 실패: 골드 부족 (소지=%dG, 가격=%dG)"), GI->PlayerGold, Price);
		return false;
	}

	GI->PlayerGold -= Price;
	GI->AcquiredRelicIDs.AddUnique(RelicID);

	if (APlayerController* PC = GetOwningPlayer())
	{
		if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
		{
			if (UCNF_RelicComponent* RelicComp = PlayerChar->FindComponentByClass<UCNF_RelicComponent>())
			{
				FCNF_RelicItem Item;
				Item.RelicID = RelicID;
				RelicComp->Relics.Add(Item);
			}
		}
	}

	RefreshGoldUI();

	UE_LOG(LogCNF, Log, TEXT("[ShopUI] 성유물 구매 성공: %s (남은 골드: %dG)"), *RelicID.ToString(), GI->PlayerGold);
	return true;
}

bool UCNF_ShopUI::TryPurchasePotion(FName PotionID, int32 Price)
{
	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return false;
	}

	if (GI->PlayerGold < Price)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 물약 구매 실패: 골드 부족 (소지=%dG, 가격=%dG)"), GI->PlayerGold, Price);
		return false;
	}

	APlayerController* PC = GetOwningPlayer();
	ACNF_CharacterBase* PlayerChar = PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
	if (!PlayerChar)
	{
		return false;
	}

	UCNF_PotionComponent* PotionComp = PlayerChar->FindComponentByClass<UCNF_PotionComponent>();
	if (!PotionComp)
	{
		return false;
	}

	const bool bEquipped = PotionComp->EquipPotion(PotionID);
	if (!bEquipped)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 물약 구매 실패: 포션 슬롯 가득 참"));
		return false;
	}

	GI->PlayerGold -= Price;
	RefreshGoldUI();

	UE_LOG(LogCNF, Log, TEXT("[ShopUI] 물약 구매 성공: %s (남은 골드: %dG)"), *PotionID.ToString(), GI->PlayerGold);
	return true;
}

int32 UCNF_ShopUI::CalculateCardPrice(ECNF_CardRarity Rarity) const
{
	switch (Rarity)
	{
	case ECNF_CardRarity::Basic:
	case ECNF_CardRarity::Common:
		return FMath::RandRange(45, 55);
	case ECNF_CardRarity::Uncommon:
		return FMath::RandRange(68, 82);
	case ECNF_CardRarity::Rare:
		return FMath::RandRange(135, 165);
	default:
		return 50;
	}
}

int32 UCNF_ShopUI::CalculateRelicPrice(bool bIsRare) const
{
	return bIsRare ? FMath::RandRange(250, 300) : FMath::RandRange(140, 160);
}

void UCNF_ShopUI::OnCloseClicked()
{
	OnShopClosed.Broadcast();
	ClosePopup();
}

void UCNF_ShopUI::OnCardRemovalClicked()
{
	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return;
	}

	const int32 CurrentCost = GI->GetCurrentCardRemovalCost();

	if (GI->PlayerGold < CurrentCost)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 카드 제거 실패: 골드 부족 (소지=%dG, 비용=%dG)"), GI->PlayerGold, CurrentCost);
		return;
	}

	if (GI->MasterDeckCardIDs.Num() <= 0)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 카드 제거 실패: 덱에 카드가 없음"));
		return;
	}

	// 카드 제거 모달 UI 팝업
	if (CardRemovalModalClass)
	{
		UUserWidget* CreatedWidget = CreateWidget<UUserWidget>(this, CardRemovalModalClass);
		if (UCNF_CardRemovalModal* RemovalModal = Cast<UCNF_CardRemovalModal>(CreatedWidget))
		{
			RemovalModal->OnCardRemoved.AddDynamic(this, &UCNF_ShopUI::HandleCardRemovalCompleted);
			RemovalModal->AddToViewport(15);
			return;
		}
		else if (CreatedWidget)
		{
			CreatedWidget->AddToViewport(15);
			return;
		}
	}
}

void UCNF_ShopUI::HandleCardRemovalCompleted(FName RemovedCardID)
{
	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return;
	}

	const int32 CostPaid = GI->GetCurrentCardRemovalCost();

	// 1. 소지 골드 차감
	GI->PlayerGold = FMath::Max(0, GI->PlayerGold - CostPaid);

	// 2. 회차 카드 제거 이용 횟수 +1 (다음 제거 시 +25G 누적 인상 적용!)
	GI->CardRemovalCount++;

	RefreshGoldUI();

	if (Btn_CardRemoval)
	{
		Btn_CardRemoval->SetIsEnabled(false);
	}
	if (Text_CardRemovalCost)
	{
		Text_CardRemovalCost->SetText(FText::FromString(TEXT("제거 완료")));
	}

	UE_LOG(LogCNF, Log, TEXT("[ShopUI] 카드 제거 완료: %s 영구 제거 (차감: -%dG, 남은 골드: %dG, 다음 제거 비용: %dG)"),
		*RemovedCardID.ToString(), CostPaid, GI->PlayerGold, GI->GetCurrentCardRemovalCost());
}

UCNF_GameInstance* UCNF_ShopUI::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}
