// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Lobby/CNF_Codex.h"
#include "CodeNeonForge.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Data/CNF_CardDataRow.h"
#include "Data/CNF_RelicDataRow.h"
#include "Data/CNF_MonsterDataRow.h"
#include "Data/CNF_PotionDataRow.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"

UCNF_Codex::UCNF_Codex(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UDataTable> CardDTFinder(TEXT("/Game/Data/DT_CardData"));
	if (CardDTFinder.Succeeded()) CardDataTable = CardDTFinder.Object;

	static ConstructorHelpers::FObjectFinder<UDataTable> RelicDTFinder(TEXT("/Game/Data/DT_RelicData"));
	if (RelicDTFinder.Succeeded()) RelicDataTable = RelicDTFinder.Object;

	static ConstructorHelpers::FObjectFinder<UDataTable> MonsterDTFinder(TEXT("/Game/Data/DT_MonsterData"));
	if (MonsterDTFinder.Succeeded()) MonsterDataTable = MonsterDTFinder.Object;

	static ConstructorHelpers::FObjectFinder<UDataTable> PotionDTFinder(TEXT("/Game/Data/DT_PotionData"));
	if (PotionDTFinder.Succeeded()) PotionDataTable = PotionDTFinder.Object;

	static ConstructorHelpers::FClassFinder<UUserWidget> ItemFinder(TEXT("/Game/UI/WBP_CodexItem"));
	if (ItemFinder.Succeeded()) CodexItemWidgetClass = ItemFinder.Class;
}

void UCNF_Codex::NativeConstruct()
{
	Super::NativeConstruct();

	// 탭 버튼 클릭 이벤트 바인딩
	if (Btn_TabCards)
	{
		Btn_TabCards->OnClicked.AddDynamic(this, &UCNF_Codex::OnTabCardsClicked);
	}
	if (Btn_TabRelics)
	{
		Btn_TabRelics->OnClicked.AddDynamic(this, &UCNF_Codex::OnTabRelicsClicked);
	}
	if (Btn_TabMonsters)
	{
		Btn_TabMonsters->OnClicked.AddDynamic(this, &UCNF_Codex::OnTabMonstersClicked);
	}
	if (Btn_TabPotions)
	{
		Btn_TabPotions->OnClicked.AddDynamic(this, &UCNF_Codex::OnTabPotionsClicked);
	}
	if (Btn_Close)
	{
		Btn_Close->OnClicked.AddDynamic(this, &UCNF_Codex::OnCloseClicked);
	}
	if (SearchTextBox)
	{
		SearchTextBox->OnTextChanged.AddDynamic(this, &UCNF_Codex::OnSearchTextChanged);
	}

	// 기본 탭: 카드 도람 채우기
	PopulateCards();
}

void UCNF_Codex::OnTabCardsClicked()
{
	PopulateCards();
}

void UCNF_Codex::OnTabRelicsClicked()
{
	PopulateRelics();
}

void UCNF_Codex::OnTabMonstersClicked()
{
	PopulateMonsters();
}

void UCNF_Codex::OnTabPotionsClicked()
{
	PopulatePotions();
}

void UCNF_Codex::OnCloseClicked()
{
	ClosePopup();
}

void UCNF_Codex::OnSearchTextChanged(const FText& Text)
{
	// 검색어 변경에 따른 필터링 (기본 구현)
	UE_LOG(LogCNF, Log, TEXT("[Codex] 검색어 변경: %s"), *Text.ToString());
}

void UCNF_Codex::PopulateCards()
{
	if (Text_CategoryTitle)
	{
		Text_CategoryTitle->SetText(FText::FromString(TEXT("카드 도감")));
	}
	if (!ScrollBox_Content)
	{
		return;
	}

	ScrollBox_Content->ClearChildren();

	if (!CardDataTable)
	{
		UE_LOG(LogCNF, Warning, TEXT("[Codex] CardDataTable 이 비어있음"));
		return;
	}

	static const FString ContextString(TEXT("Codex_Cards"));
	TArray<FCNF_CardDataRow*> Rows;
	CardDataTable->GetAllRows<FCNF_CardDataRow>(ContextString, Rows);

	for (const FCNF_CardDataRow* Row : Rows)
	{
		if (!Row)
		{
			continue;
		}

		if (CodexItemWidgetClass)
		{
			UUserWidget* ItemWidget = CreateWidget<UUserWidget>(this, CodexItemWidgetClass);
			if (ItemWidget)
			{
				ScrollBox_Content->AddChild(ItemWidget);
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[Codex] 카드 도감 %d개 로딩 완료"), Rows.Num());
}

void UCNF_Codex::PopulateRelics()
{
	if (Text_CategoryTitle)
	{
		Text_CategoryTitle->SetText(FText::FromString(TEXT("성유물 도감")));
	}
	if (!ScrollBox_Content)
	{
		return;
	}

	ScrollBox_Content->ClearChildren();

	if (!RelicDataTable)
	{
		UE_LOG(LogCNF, Warning, TEXT("[Codex] RelicDataTable 이 비어있음"));
		return;
	}

	static const FString ContextString(TEXT("Codex_Relics"));
	TArray<FCNF_RelicDataRow*> Rows;
	RelicDataTable->GetAllRows<FCNF_RelicDataRow>(ContextString, Rows);

	UE_LOG(LogCNF, Log, TEXT("[Codex] 성유물 도감 %d개 로딩 완료"), Rows.Num());
}

void UCNF_Codex::PopulateMonsters()
{
	if (Text_CategoryTitle)
	{
		Text_CategoryTitle->SetText(FText::FromString(TEXT("몬스터 도감")));
	}
	if (!ScrollBox_Content)
	{
		return;
	}

	ScrollBox_Content->ClearChildren();

	if (!MonsterDataTable)
	{
		UE_LOG(LogCNF, Warning, TEXT("[Codex] MonsterDataTable 이 비어있음"));
		return;
	}

	static const FString ContextString(TEXT("Codex_Monsters"));
	TArray<FCNF_MonsterDataRow*> Rows;
	MonsterDataTable->GetAllRows<FCNF_MonsterDataRow>(ContextString, Rows);

	UE_LOG(LogCNF, Log, TEXT("[Codex] 몬스터 도감 %d개 로딩 완료"), Rows.Num());
}

void UCNF_Codex::PopulatePotions()
{
	if (Text_CategoryTitle)
	{
		Text_CategoryTitle->SetText(FText::FromString(TEXT("물약 도감")));
	}
	if (!ScrollBox_Content)
	{
		return;
	}

	ScrollBox_Content->ClearChildren();

	if (!PotionDataTable)
	{
		UE_LOG(LogCNF, Warning, TEXT("[Codex] PotionDataTable 이 비어있음"));
		return;
	}

	static const FString ContextString(TEXT("Codex_Potions"));
	TArray<FCNF_PotionDataRow*> Rows;
	PotionDataTable->GetAllRows<FCNF_PotionDataRow>(ContextString, Rows);

	UE_LOG(LogCNF, Log, TEXT("[Codex] 물약 도감 %d개 로딩 완료"), Rows.Num());
}
