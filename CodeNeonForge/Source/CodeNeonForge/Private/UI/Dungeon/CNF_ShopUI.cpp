// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_ShopUI.h"
#include "UI/Dungeon/CNF_CardRemovalModal.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "GameFramework/PlayerController.h"
#include "Data/CNF_CardDataRow.h"
#include "Data/CNF_RelicDataRow.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

UCNF_ShopUI::UCNF_ShopUI(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FClassFinder<UUserWidget> ShopItemFinder(TEXT("/Game/UI/WBP_ShopItem"));
	if (ShopItemFinder.Succeeded())
	{
		ShopItemWidgetClass = ShopItemFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> RemovalFinder(TEXT("/Game/UI/WBP_CardRemovalModal"));
	if (RemovalFinder.Succeeded())
	{
		CardRemovalModalClass = RemovalFinder.Class;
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

	if (Btn_Close)
	{
		Btn_Close->OnClicked.AddDynamic(this, &UCNF_ShopUI::OnCloseClicked);
	}
	if (Btn_CardRemoval)
	{
		Btn_CardRemoval->OnClicked.AddDynamic(this, &UCNF_ShopUI::OnCardRemovalClicked);
	}

	if (Text_CardRemovalCost)
	{
		Text_CardRemovalCost->SetText(FText::AsNumber(CardRemovalCost));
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
}

void UCNF_ShopUI::GenerateShopStock()
{
	// ─── 1. 판매 카드 무작위 추출 및 컨테이너 준비 ──────────────────────────────
	if (CardContainer && CardDataTable)
	{
		CardContainer->ClearChildren();
		TArray<FName> RowNames = CardDataTable->GetRowNames();

		// Fisher-Yates 셔플
		for (int32 i = RowNames.Num() - 1; i > 0; --i)
		{
			const int32 j = FMath::RandRange(0, i);
			RowNames.Swap(i, j);
		}

		UE_LOG(LogCNF, Log, TEXT("[ShopUI] 상점 판매 카드 풀 %d장 로딩 완료"), FMath::Min(CardStockCount, RowNames.Num()));
	}

	// ─── 2. 판매 성유물 무작위 추출 ───────────────────────────────────────────────
	if (RelicContainer && RelicDataTable)
	{
		RelicContainer->ClearChildren();
		static const FString ContextString(TEXT("Shop_Relics"));
		TArray<FCNF_RelicDataRow*> RelicRows;
		RelicDataTable->GetAllRows<FCNF_RelicDataRow>(ContextString, RelicRows);

		UE_LOG(LogCNF, Log, TEXT("[ShopUI] 상점 판매 성유물 풀 %d개 로딩 완료"), FMath::Min(RelicStockCount, RelicRows.Num()));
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
	ClosePopup();
}

void UCNF_ShopUI::OnCardRemovalClicked()
{
	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return;
	}

	if (GI->PlayerGold < CardRemovalCost)
	{
		UE_LOG(LogCNF, Warning, TEXT("[ShopUI] 카드 제거 실패: 골드 부족 (소지=%dG, 비용=%dG)"), GI->PlayerGold, CardRemovalCost);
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

	GI->PlayerGold = FMath::Max(0, GI->PlayerGold - CardRemovalCost);
	RefreshGoldUI();

	if (Btn_CardRemoval)
	{
		Btn_CardRemoval->SetIsEnabled(false);
	}
	if (Text_CardRemovalCost)
	{
		Text_CardRemovalCost->SetText(FText::FromString(TEXT("제거 완료")));
	}

	UE_LOG(LogCNF, Log, TEXT("[ShopUI] 카드 제거 서비스 완료: %s 영구 제거 (비용: -%dG, 남은 골드: %dG)"),
		*RemovedCardID.ToString(), CardRemovalCost, GI->PlayerGold);
}

UCNF_GameInstance* UCNF_ShopUI::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}
