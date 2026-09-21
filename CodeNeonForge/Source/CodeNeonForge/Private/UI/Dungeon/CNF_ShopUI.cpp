#include "UI/Dungeon/CNF_ShopUI.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "UI/Dungeon/CNF_ShopItemWidget.h"
#include "UI/Dungeon/CNF_CardRemovalModal.h"
#include "UI/CNF_CardWidget.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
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
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "UI/Dungeon/CNF_DungeonStatusBar.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CanvasPanel.h"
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
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] ShopItemWidgetClass가 null입니다. WBP_ShopUI에서 지정해주세요."));
	}
	if (!CardWidgetClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] CardWidgetClass가 null입니다. WBP_ShopUI에서 지정해주세요."));
	}
	if (!CardRemovalModalClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] CardRemovalModalClass가 null입니다. WBP_ShopUI에서 지정해주세요."));
	}

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		if (!CardDataTable)   CardDataTable = GI->GetCardDataTable();
		if (!RelicDataTable)  RelicDataTable = GI->GetRelicDataTable();
		if (!PotionDataTable) PotionDataTable = GI->GetPotionDataTable();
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
			Text_CardRemovalCost->SetText(FText::AsNumber(75));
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
				UCanvasPanel* RootCanvas = Cast<UCanvasPanel>(GetRootWidget());
				if (!RootCanvas && WidgetTree)
				{
					RootCanvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
				}

				if (RootCanvas)
				{
					RootCanvas->AddChild(WBP_DungeonStatusBar);
				}
				else
				{
					WBP_DungeonStatusBar->AddToViewport(ZOrder_ShopStatusBar);
				}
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
			CanvasSlot->SetZOrder(ZOrder_ShopStatusBar);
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

	UCNF_GameInstance* GI = GetCNFGameInstance();
	const bool bHasCachedStock = GI && (GI->CachedShopStock.CachedFloor == GI->CurrentBabelFloor) && (GI->CachedShopStock.Cards.Num() > 0);

	// 1. 캐시된 재고가 없거나 다른 층인 경우 새로 무작위 재고 생성 및 GameInstance에 보관
	if (GI && !bHasCachedStock)
	{
		GI->CachedShopStock.CachedFloor = GI->CurrentBabelFloor;
		GI->CachedShopStock.bCardRemovalPurchased = false;
		GI->CachedShopStock.Cards.Empty();
		GI->CachedShopStock.Relics.Empty();
		GI->CachedShopStock.Potions.Empty();

		// (1) 카드 무작위 추출
		if (CardDataTable)
		{
			TArray<FName> RowNames = CardDataTable->GetRowNames();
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

			for (int32 i = RowNames.Num() - 1; i > 0; --i)
			{
				const int32 j = FMath::RandRange(0, i);
				RowNames.Swap(i, j);
			}

			const int32 SpawnCount = FMath::Min(CardStockCount, RowNames.Num());
			for (int32 i = 0; i < SpawnCount; ++i)
			{
				const FName CardID = RowNames[i];
				if (const FCNF_CardDataRow* CardRow = CardDataTable->FindRow<FCNF_CardDataRow>(CardID, TEXT("ShopCardStock")))
				{
					FCNF_CachedShopItem Item;
					Item.ItemID = CardID;
					Item.Price = CalculateCardPrice(CardRow->CardRarity);
					Item.bSoldOut = false;
					GI->CachedShopStock.Cards.Add(Item);
				}
			}
		}

		// (2) 성유물 무작위 추출
		if (RelicDataTable)
		{
			TArray<FName> RelicRowNames = RelicDataTable->GetRowNames();
			TArray<FName> FilteredRelicNames;
			for (const FName& RName : RelicRowNames)
			{
				if (!GI->AcquiredRelicIDs.Contains(RName))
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
				if (const FCNF_RelicDataRow* RelicRow = RelicDataTable->FindRow<FCNF_RelicDataRow>(RelicID, TEXT("ShopRelicStock")))
				{
					FCNF_CachedShopItem Item;
					Item.ItemID = RelicID;
					Item.Price = CalculateRelicPrice(RelicRow->bIsRecipeExclusive);
					Item.bSoldOut = false;
					GI->CachedShopStock.Relics.Add(Item);
				}
			}
		}

		// (3) 물약 무작위 추출
		if (PotionDataTable)
		{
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
				if (const FCNF_PotionDataRow* PotionRow = PotionDataTable->FindRow<FCNF_PotionDataRow>(PotionID, TEXT("ShopPotionStock")))
				{
					FCNF_CachedShopItem Item;
					Item.ItemID = PotionID;
					Item.Price = FMath::RandRange(40, 60);
					Item.bSoldOut = false;
					GI->CachedShopStock.Potions.Add(Item);
				}
			}
		}

		UE_LOG(LogCNF, Log, TEXT("[ShopUI] %d층 상점 신규 재고 생성 완료 (카드 %d개, 유물 %d개, 물약 %d개)"),
			GI->CurrentBabelFloor, GI->CachedShopStock.Cards.Num(), GI->CachedShopStock.Relics.Num(), GI->CachedShopStock.Potions.Num());
	}
	else
	{
		UE_LOG(LogCNF, Log, TEXT("[ShopUI] %d층 캐시된 상점 재고 복원 (무한 리롤 방지 적용)"), GI ? GI->CurrentBabelFloor : 0);
	}

	// ─── 1. 판매 카드 UI 생성 ───────────────────────
	if (CardContainer && CardDataTable)
	{
		for (FCNF_ShopCardEntry& Entry : ActiveCardEntries)
		{
			if (Entry.CardWidget.IsValid())
			{
				Entry.CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_ShopUI::HandleShopCardClicked);
			}
			if (Entry.BuyButton.IsValid())
			{
				if (Entry.CardWidget.IsValid())
				{
					Entry.BuyButton->OnClicked.RemoveDynamic(Entry.CardWidget.Get(), &UCNF_CardWidget::TriggerCardClicked);
				}
				Entry.BuyButton->OnClicked.RemoveDynamic(this, &UCNF_ShopUI::OnShopCardButtonClicked);
			}
		}
		CardContainer->ClearChildren();
		CardContainer->SetClipping(EWidgetClipping::Inherit);
		ActiveCardEntries.Empty();

		const TArray<FCNF_CachedShopItem>& CardsToSpawn = GI ? GI->CachedShopStock.Cards : TArray<FCNF_CachedShopItem>();
		for (int32 i = 0; i < CardsToSpawn.Num(); ++i)
		{
			const FCNF_CachedShopItem& CachedItem = CardsToSpawn[i];
			const FCNF_CardDataRow* CardRow = CardDataTable->FindRow<FCNF_CardDataRow>(CachedItem.ItemID, TEXT("ShopCardStock"));
			if (!CardRow) continue;

			// 각 카드를 카드 본체 + 하단 가격 버튼으로 구성된 슬롯 생성
			UVerticalBox* SlotBox = NewObject<UVerticalBox>(this);
			if (!SlotBox) continue;
			SlotBox->SetClipping(EWidgetClipping::Inherit);

			UCNF_CardWidget* CardWidget = nullptr;
			if (CardWidgetClass)
			{
				CardWidget = CreateWidget<UCNF_CardWidget>(this, CardWidgetClass);
				if (CardWidget)
				{
					CardWidget->CardID = CachedItem.ItemID;
					CardWidget->HandIndex = i;
					CardWidget->UpdateCardUI(CardDataTable);
					CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_ShopUI::HandleShopCardClicked);
					CardWidget->OnCardWidgetClicked.AddUniqueDynamic(this, &UCNF_ShopUI::HandleShopCardClicked);

					if (CachedItem.bSoldOut)
					{
						CardWidget->SetRenderOpacity(0.35f);
						CardWidget->SetIsEnabled(false);
					}

					// 🎨 도감 그리드와 동일한 SizeBox + ScaleBox 컨테이너: 카드 원본 비율을 완벽히 유지하며 축소 배치하여 하단 가격 버튼과 함께 배치 시 잘림 방지
					const float EffectiveScale = FMath::Clamp(CardScaleInShop, 0.4f, 1.5f);
					const float CardWidth = 210.0f * EffectiveScale;
					const float CardHeight = 300.0f * EffectiveScale;

					USizeBox* CardContainerBox = NewObject<USizeBox>(this);
					CardContainerBox->SetWidthOverride(CardWidth);
					CardContainerBox->SetHeightOverride(CardHeight);
					CardContainerBox->SetClipping(EWidgetClipping::Inherit);

					UScaleBox* ScaleBox = NewObject<UScaleBox>(this);
					ScaleBox->SetStretch(EStretch::ScaleToFit);
					ScaleBox->SetStretchDirection(EStretchDirection::Both);
					ScaleBox->SetClipping(EWidgetClipping::Inherit);
					ScaleBox->AddChild(CardWidget);

					CardContainerBox->AddChild(ScaleBox);

					if (UVerticalBoxSlot* VSlot = SlotBox->AddChildToVerticalBox(CardContainerBox))
					{
						VSlot->SetHorizontalAlignment(HAlign_Center);
						VSlot->SetVerticalAlignment(VAlign_Center);
						VSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
					}
				}
			}

			// 가격 및 구매 버튼
			UButton* BuyBtn = NewObject<UButton>(this);
			UTextBlock* PriceText = NewObject<UTextBlock>(this);
			if (BuyBtn && PriceText)
			{
				if (CachedItem.bSoldOut)
				{
					PriceText->SetText(CNFLOC("UI.Shop.SoldOut", "품절 (SOLD)"));
					PriceText->SetColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f, 0.8f)));
					BuyBtn->SetIsEnabled(false);
				}
				else
				{
					PriceText->SetText(FText::Format(NSLOCTEXT("Shop", "PriceFmt", "{0} G"), FText::AsNumber(CachedItem.Price)));
					PriceText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.1f, 1.0f)));
					if (CardWidget)
					{
						BuyBtn->OnClicked.RemoveDynamic(CardWidget, &UCNF_CardWidget::TriggerCardClicked);
						BuyBtn->OnClicked.AddUniqueDynamic(CardWidget, &UCNF_CardWidget::TriggerCardClicked);
					}
					else
					{
						BuyBtn->OnClicked.RemoveDynamic(this, &UCNF_ShopUI::OnShopCardButtonClicked);
						BuyBtn->OnClicked.AddUniqueDynamic(this, &UCNF_ShopUI::OnShopCardButtonClicked);
					}
				}

				FSlateFontInfo FontInfo = PriceText->GetFont();
				FontInfo.Size = 13;
				PriceText->SetFont(FontInfo);

				BuyBtn->AddChild(PriceText);

				if (UVerticalBoxSlot* VSlot = SlotBox->AddChildToVerticalBox(BuyBtn))
				{
					VSlot->SetHorizontalAlignment(HAlign_Center);
					VSlot->SetVerticalAlignment(VAlign_Center);
					VSlot->SetPadding(FMargin(4.f, 2.f, 4.f, 2.f));
				}
			}

			FCNF_ShopCardEntry Entry;
			Entry.CardID = CachedItem.ItemID;
			Entry.Price = CachedItem.Price;
			Entry.CardWidget = CardWidget;
			Entry.BuyButton = BuyBtn;
			Entry.PriceText = PriceText;
			Entry.bSoldOut = CachedItem.bSoldOut;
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
		}
	}

	// ─── 2. 판매 성유물 UI 생성 ───────────────────────────────────────────
	if (RelicContainer && RelicDataTable && ShopItemWidgetClass)
	{
		RelicContainer->ClearChildren();
		const TArray<FCNF_CachedShopItem>& RelicsToSpawn = GI ? GI->CachedShopStock.Relics : TArray<FCNF_CachedShopItem>();

		for (const FCNF_CachedShopItem& CachedRelic : RelicsToSpawn)
		{
			const FCNF_RelicDataRow* RelicRow = RelicDataTable->FindRow<FCNF_RelicDataRow>(CachedRelic.ItemID, TEXT("ShopRelicStock"));
			if (!RelicRow) continue;

			if (UCNF_ShopItemWidget* ItemWidget = CreateWidget<UCNF_ShopItemWidget>(this, ShopItemWidgetClass))
			{
				UTexture2D* Icon = RelicRow->RelicIcon.LoadSynchronous();
				ItemWidget->SetupRelicItem(CachedRelic.ItemID, CachedRelic.Price, Icon, RelicRow->RelicName, RelicRow->Description, this);
				if (CachedRelic.bSoldOut)
				{
					ItemWidget->SetSoldOut(true);
				}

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
			}
		}
	}

	// ─── 3. 판매 물약 UI 생성 ───────────────────────────────────────────
	if (PotionContainer && PotionDataTable && ShopItemWidgetClass)
	{
		PotionContainer->ClearChildren();
		const TArray<FCNF_CachedShopItem>& PotionsToSpawn = GI ? GI->CachedShopStock.Potions : TArray<FCNF_CachedShopItem>();

		for (const FCNF_CachedShopItem& CachedPotion : PotionsToSpawn)
		{
			const FCNF_PotionDataRow* PotionRow = PotionDataTable->FindRow<FCNF_PotionDataRow>(CachedPotion.ItemID, TEXT("ShopPotionStock"));
			if (!PotionRow) continue;

			if (UCNF_ShopItemWidget* ItemWidget = CreateWidget<UCNF_ShopItemWidget>(this, ShopItemWidgetClass))
			{
				UTexture2D* Icon = PotionRow->PotionIcon.LoadSynchronous();

				FText PotionDesc;
				switch (PotionRow->EffectType)
				{
				case ECNF_PotionEffectType::Heal:
					PotionDesc = FText::Format(CNFLOC("UI.Shop.PotionHeal", "체력 {0} 회복"), FText::AsNumber(FMath::RoundToInt(PotionRow->Value)));
					break;
				case ECNF_PotionEffectType::Energy:
					PotionDesc = FText::Format(CNFLOC("UI.Shop.PotionEnergy", "마나 +{0}"), FText::AsNumber(FMath::RoundToInt(PotionRow->Value)));
					break;
				case ECNF_PotionEffectType::Block:
					PotionDesc = FText::Format(CNFLOC("UI.Shop.PotionBlock", "방어도 +{0}"), FText::AsNumber(FMath::RoundToInt(PotionRow->Value)));
					break;
				case ECNF_PotionEffectType::DebuffWeak:
					PotionDesc = FText::Format(CNFLOC("UI.Shop.PotionWeak", "약화 {0}턴 부여"), FText::AsNumber(FMath::RoundToInt(PotionRow->Value)));
					break;
				case ECNF_PotionEffectType::BombDamage:
					PotionDesc = FText::Format(CNFLOC("UI.Shop.PotionBomb", "대미지 {0} 입힘"), FText::AsNumber(FMath::RoundToInt(PotionRow->Value)));
					break;
				default:
					PotionDesc = CNFLOC("UI.Shop.PotionDefault", "특수 효과 물약");
					break;
				}

				ItemWidget->SetupPotionItem(CachedPotion.ItemID, CachedPotion.Price, Icon, PotionRow->PotionName, PotionDesc, this);
				if (CachedPotion.bSoldOut)
				{
					ItemWidget->SetSoldOut(true);
				}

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
			}
		}
	}

	// ─── 4. 카드 제거 서비스 상태 복원 ───────────────────────────────────
	if (GI && GI->CachedShopStock.bCardRemovalPurchased)
	{
		if (Btn_CardRemoval)
		{
			Btn_CardRemoval->SetIsEnabled(false);
		}
		if (Text_CardRemovalCost)
		{
			Text_CardRemovalCost->SetText(CNFLOC("UI.Shop.RemovalDone", "제거 완료"));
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

	for (int32 i = 0; i < ActiveCardEntries.Num(); ++i)
	{
		FCNF_ShopCardEntry& Entry = ActiveCardEntries[i];
		if (Entry.CardWidget.Get() == ClickedCard)
		{
			if (Entry.bSoldOut)
			{
				return;
			}

			if (Entry.BuyButton.IsValid())
			{
				Entry.BuyButton->SetIsEnabled(false);
			}

			const ECNF_ShopPurchaseResult Result = TryPurchaseCard(Entry.CardID, Entry.Price);
			if (Result == ECNF_ShopPurchaseResult::Success)
			{
				Entry.bSoldOut = true;
				if (UWorld* World = GetWorld())
				{
					World->GetTimerManager().ClearTimer(Entry.FeedbackTimerHandle);
				}

				ClickedCard->SetRenderOpacity(0.35f);
				ClickedCard->SetIsEnabled(false);

				if (Entry.PriceText.IsValid())
				{
					Entry.PriceText->SetText(CNFLOC("UI.Shop.SoldOut", "품절 (SOLD)"));
					Entry.PriceText->SetColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f, 0.8f)));
				}
				if (Entry.BuyButton.IsValid())
				{
					Entry.BuyButton->SetIsEnabled(false);
				}
			}
			else
			{
				if (Entry.PriceText.IsValid())
				{
					if (Result == ECNF_ShopPurchaseResult::NotEnoughGold)
					{
						Entry.PriceText->SetText(CNFLOC("UI.Shop.NotEnoughGold", "골드 부족!"));
					}
					else
					{
						Entry.PriceText->SetText(CNFLOC("UI.Shop.PurchaseFailed", "구매 불가"));
					}
					Entry.PriceText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.2f, 0.2f, 1.0f)));
				}

				if (UWorld* World = GetWorld())
				{
					World->GetTimerManager().ClearTimer(Entry.FeedbackTimerHandle);
					const int32 EntryIdx = i;
					TWeakObjectPtr<UCNF_ShopUI> WeakThis(this);
					World->GetTimerManager().SetTimer(Entry.FeedbackTimerHandle, [WeakThis, EntryIdx]()
					{
						if (WeakThis.IsValid() && WeakThis->ActiveCardEntries.IsValidIndex(EntryIdx))
						{
							FCNF_ShopCardEntry& E = WeakThis->ActiveCardEntries[EntryIdx];
							if (!E.bSoldOut)
							{
								if (E.PriceText.IsValid())
								{
									E.PriceText->SetText(FText::Format(NSLOCTEXT("Shop", "PriceFormat", "{0} G"), FText::AsNumber(E.Price)));
									E.PriceText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.1f, 1.0f)));
								}
								if (E.BuyButton.IsValid())
								{
									E.BuyButton->SetIsEnabled(true);
								}
							}
						}
					}, 1.2f, false);
				}
				else if (Entry.BuyButton.IsValid())
				{
					Entry.BuyButton->SetIsEnabled(true);
				}
			}
			break;
		}
	}
}

ECNF_ShopPurchaseResult UCNF_ShopUI::TryPurchaseCard(FName CardID, int32 Price)
{
	if (bIsProcessingPurchase)
	{
		return ECNF_ShopPurchaseResult::Failed;
	}
	TGuardValue<bool> PurchaseGuard(bIsProcessingPurchase, true);

	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return ECNF_ShopPurchaseResult::Failed;
	}

	for (const FCNF_CachedShopItem& CachedCard : GI->CachedShopStock.Cards)
	{
		if (CachedCard.ItemID == CardID && CachedCard.bSoldOut)
		{
			UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 카드 구매 실패: 이미 품절된 상품 (%s)"), *CardID.ToString());
			return ECNF_ShopPurchaseResult::Failed;
		}
	}

	if (GI->PlayerGold < Price)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 카드 구매 실패: 골드 부족 (소지=%dG, 가격=%dG)"), GI->PlayerGold, Price);
		return ECNF_ShopPurchaseResult::NotEnoughGold;
	}

	GI->PlayerGold -= Price;
	GI->AddCardToDeck(CardID);

	for (FCNF_CachedShopItem& CachedCard : GI->CachedShopStock.Cards)
	{
		if (CachedCard.ItemID == CardID && !CachedCard.bSoldOut)
		{
			CachedCard.bSoldOut = true;
			break;
		}
	}

	if (APlayerController* PC = GetOwningPlayer())
	{
		if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
		{
			if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
			{
				DeckComp->AddCardToDeck(CardID);
			}
		}

		if (ACNF_PlayerController* CNFPC = Cast<ACNF_PlayerController>(PC))
		{
			// 🛡️ 리슨 서버 방장(Host)은 로컬 실행이 이미 서버 상태를 직접 변경하므로 RPC 호출을 스킵하여 2중 차감 방지
			if (!CNFPC->HasAuthority())
			{
				CNFPC->Server_PurchaseShopCard(CardID, Price);
			}
		}
	}

	RefreshGoldUI();
	GI->SaveSession();

	UE_LOG(LogCNF, Log, TEXT("[ShopUI] 카드 구매 성공: %s (남은 골드: %dG)"), *CardID.ToString(), GI->PlayerGold);
	return ECNF_ShopPurchaseResult::Success;
}

ECNF_ShopPurchaseResult UCNF_ShopUI::TryPurchaseRelic(FName RelicID, int32 Price)
{
	if (bIsProcessingPurchase)
	{
		return ECNF_ShopPurchaseResult::Failed;
	}
	TGuardValue<bool> PurchaseGuard(bIsProcessingPurchase, true);

	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return ECNF_ShopPurchaseResult::Failed;
	}

	for (const FCNF_CachedShopItem& CachedRelic : GI->CachedShopStock.Relics)
	{
		if (CachedRelic.ItemID == RelicID && CachedRelic.bSoldOut)
		{
			UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 성유물 구매 실패: 이미 품절된 상품 (%s)"), *RelicID.ToString());
			return ECNF_ShopPurchaseResult::Failed;
		}
	}

	if (GI->PlayerGold < Price)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 성유물 구매 실패: 골드 부족 (소지=%dG, 가격=%dG)"), GI->PlayerGold, Price);
		return ECNF_ShopPurchaseResult::NotEnoughGold;
	}

	GI->PlayerGold -= Price;
	GI->AcquiredRelicIDs.AddUnique(RelicID);

	for (FCNF_CachedShopItem& CachedRelic : GI->CachedShopStock.Relics)
	{
		if (CachedRelic.ItemID == RelicID && !CachedRelic.bSoldOut)
		{
			CachedRelic.bSoldOut = true;
			break;
		}
	}

	if (APlayerController* PC = GetOwningPlayer())
	{
		if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
		{
			if (UCNF_RelicComponent* RelicComp = PlayerChar->FindComponentByClass<UCNF_RelicComponent>())
			{
				FCNF_RelicItem Item;
				Item.RelicID = RelicID;
				RelicComp->Relics.Add(Item);
				RelicComp->ProcessOnAcquireEffects(Item);
				RelicComp->OnRelicObtained.Broadcast(Item);
				RelicComp->OnRelicsChanged.Broadcast();
			}
		}

		if (ACNF_PlayerController* CNFPC = Cast<ACNF_PlayerController>(PC))
		{
			// 🛡️ 리슨 서버 방장(Host)은 로컬 실행이 이미 서버 상태를 직접 변경하므로 RPC 호출을 스킵하여 2중 차감 방지
			if (!CNFPC->HasAuthority())
			{
				CNFPC->Server_PurchaseShopRelic(RelicID, Price);
			}
		}
	}

	RefreshGoldUI();
	GI->SaveSession();

	UE_LOG(LogCNF, Log, TEXT("[ShopUI] 성유물 구매 성공: %s (남은 골드: %dG)"), *RelicID.ToString(), GI->PlayerGold);
	return ECNF_ShopPurchaseResult::Success;
}

ECNF_ShopPurchaseResult UCNF_ShopUI::TryPurchasePotion(FName PotionID, int32 Price)
{
	if (bIsProcessingPurchase)
	{
		return ECNF_ShopPurchaseResult::Failed;
	}
	TGuardValue<bool> PurchaseGuard(bIsProcessingPurchase, true);

	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return ECNF_ShopPurchaseResult::Failed;
	}

	for (const FCNF_CachedShopItem& CachedPotion : GI->CachedShopStock.Potions)
	{
		if (CachedPotion.ItemID == PotionID && CachedPotion.bSoldOut)
		{
			UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 물약 구매 실패: 이미 품절된 상품 (%s)"), *PotionID.ToString());
			return ECNF_ShopPurchaseResult::Failed;
		}
	}

	if (GI->PlayerGold < Price)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 물약 구매 실패: 골드 부족 (소지=%dG, 가격=%dG)"), GI->PlayerGold, Price);
		return ECNF_ShopPurchaseResult::NotEnoughGold;
	}

	APlayerController* PC = GetOwningPlayer();
	ACNF_CharacterBase* PlayerChar = PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
	if (!PlayerChar)
	{
		return ECNF_ShopPurchaseResult::Failed;
	}

	UCNF_PotionComponent* PotionComp = PlayerChar->FindComponentByClass<UCNF_PotionComponent>();
	if (!PotionComp)
	{
		return ECNF_ShopPurchaseResult::Failed;
	}

	const bool bEquipped = PotionComp->EquipPotion(PotionID);
	if (!bEquipped)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 물약 구매 실패: 포션 슬롯 가득 참"));
		return ECNF_ShopPurchaseResult::PotionSlotsFull;
	}

	GI->PlayerGold -= Price;

	for (FCNF_CachedShopItem& CachedPotion : GI->CachedShopStock.Potions)
	{
		if (CachedPotion.ItemID == PotionID && !CachedPotion.bSoldOut)
		{
			CachedPotion.bSoldOut = true;
			break;
		}
	}

	if (ACNF_PlayerController* CNFPC = Cast<ACNF_PlayerController>(PC))
	{
		// 🛡️ 리슨 서버 방장(Host)은 로컬 실행이 이미 서버 상태를 직접 변경하므로 RPC 호출을 스킵하여 2중 차감 방지
		if (!CNFPC->HasAuthority())
		{
			CNFPC->Server_PurchaseShopPotion(PotionID, Price);
		}
	}

	RefreshGoldUI();
	GI->SaveSession();

	UE_LOG(LogCNF, Log, TEXT("[ShopUI] 물약 구매 성공: %s (남은 골드: %dG)"), *PotionID.ToString(), GI->PlayerGold);
	return ECNF_ShopPurchaseResult::Success;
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

void UCNF_ShopUI::ClosePopup()
{
	if (WBP_DungeonStatusBar && WBP_DungeonStatusBar->GetName().Contains(TEXT("DynamicShopDungeonStatusBar")))
	{
		WBP_DungeonStatusBar->RemoveFromParent();
		WBP_DungeonStatusBar = nullptr;
	}

	if (ActiveRemovalModal)
	{
		ActiveRemovalModal->OnCardRemoved.RemoveDynamic(this, &UCNF_ShopUI::HandleCardRemovalCompleted);
		ActiveRemovalModal->RemoveFromParent();
		ActiveRemovalModal = nullptr;
	}

	OnShopClosed.Broadcast();
	Super::ClosePopup();
}

void UCNF_ShopUI::NativeDestruct()
{
	if (ActiveRemovalModal)
	{
		ActiveRemovalModal->OnCardRemoved.RemoveDynamic(this, &UCNF_ShopUI::HandleCardRemovalCompleted);
		ActiveRemovalModal->RemoveFromParent();
		ActiveRemovalModal = nullptr;
	}

	if (WBP_DungeonStatusBar && WBP_DungeonStatusBar->GetName().Contains(TEXT("DynamicShopDungeonStatusBar")))
	{
		WBP_DungeonStatusBar->RemoveFromParent();
		WBP_DungeonStatusBar = nullptr;
	}

	if (Btn_Close)
	{
		Btn_Close->OnClicked.RemoveDynamic(this, &UCNF_ShopUI::OnCloseClicked);
	}
	if (Btn_CardRemoval)
	{
		Btn_CardRemoval->OnClicked.RemoveDynamic(this, &UCNF_ShopUI::OnCardRemovalClicked);
	}

	if (UWorld* World = GetWorld())
	{
		for (FCNF_ShopCardEntry& Entry : ActiveCardEntries)
		{
			World->GetTimerManager().ClearTimer(Entry.FeedbackTimerHandle);
		}
	}

	for (FCNF_ShopCardEntry& Entry : ActiveCardEntries)
	{
		if (Entry.CardWidget.IsValid())
		{
			Entry.CardWidget->OnCardWidgetClicked.RemoveDynamic(this, &UCNF_ShopUI::HandleShopCardClicked);
		}
		if (Entry.BuyButton.IsValid())
		{
			if (Entry.CardWidget.IsValid())
			{
				Entry.BuyButton->OnClicked.RemoveDynamic(Entry.CardWidget.Get(), &UCNF_CardWidget::TriggerCardClicked);
			}
			Entry.BuyButton->OnClicked.RemoveDynamic(this, &UCNF_ShopUI::OnShopCardButtonClicked);
		}
	}
	ActiveCardEntries.Empty();

	Super::NativeDestruct();
}

void UCNF_ShopUI::OnCloseClicked()
{
	ClosePopup();
}

void UCNF_ShopUI::OnCardRemovalClicked()
{
	if (bIsProcessingPurchase)
	{
		return;
	}

	if (ActiveRemovalModal)
	{
		if (ActiveRemovalModal->IsInViewport())
		{
			UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 카드 제거 모달이 이미 열려 있습니다. 중복 호출 무시"));
			return;
		}
		ActiveRemovalModal = nullptr;
	}

	TGuardValue<bool> PurchaseGuard(bIsProcessingPurchase, true);

	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return;
	}

	if (GI->CachedShopStock.bCardRemovalPurchased)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 카드 제거 서비스 이미 이용 완료됨"));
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
			ActiveRemovalModal = RemovalModal;
			RemovalModal->OnCardRemoved.AddDynamic(this, &UCNF_ShopUI::HandleCardRemovalCompleted);
			RemovalModal->AddToViewport(ZOrder_ShopSubModal);
			return;
		}
		else if (CreatedWidget)
		{
			CreatedWidget->AddToViewport(ZOrder_ShopSubModal);
			return;
		}
	}
}

void UCNF_ShopUI::HandleCardRemovalCompleted(FName RemovedCardID)
{
	ActiveRemovalModal = nullptr;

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
	GI->CachedShopStock.bCardRemovalPurchased = true;

	if (ACNF_PlayerController* CNFPC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		// 🛡️ 리슨 서버 방장(Host)은 로컬 실행이 이미 서버 상태를 직접 변경하므로 RPC 호출을 스킵하여 2중 차감 방지
		if (!CNFPC->HasAuthority())
		{
			CNFPC->Server_PurchaseCardRemoval(RemovedCardID, CostPaid);
		}
	}

	RefreshGoldUI();
	GI->SaveSession();

	if (Btn_CardRemoval)
	{
		Btn_CardRemoval->SetIsEnabled(false);
	}
	if (Text_CardRemovalCost)
	{
		Text_CardRemovalCost->SetText(CNFLOC("UI.Shop.RemovalDone", "제거 완료"));
	}

	UE_LOG(LogCNF, Log, TEXT("[ShopUI] 카드 제거 완료: %s 영구 제거 (차감: -%dG, 남은 골드: %dG, 다음 제거 비용: %dG)"),
		*RemovedCardID.ToString(), CostPaid, GI->PlayerGold, GI->GetCurrentCardRemovalCost());
}

UCNF_GameInstance* UCNF_ShopUI::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}
