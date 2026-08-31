// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Lobby/CNF_Codex.h"
#include "CodeNeonForge.h"
#include "UI/CNF_CardWidget.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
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
}

void UCNF_Codex::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_TabCards)
	{
		Btn_TabCards->OnClicked.RemoveDynamic(this, &UCNF_Codex::OnTabCardsClicked);
		Btn_TabCards->OnClicked.AddUniqueDynamic(this, &UCNF_Codex::OnTabCardsClicked);
	}
	if (Btn_TabRelics)
	{
		Btn_TabRelics->OnClicked.RemoveDynamic(this, &UCNF_Codex::OnTabRelicsClicked);
		Btn_TabRelics->OnClicked.AddUniqueDynamic(this, &UCNF_Codex::OnTabRelicsClicked);
	}
	if (Btn_TabMonsters)
	{
		Btn_TabMonsters->OnClicked.RemoveDynamic(this, &UCNF_Codex::OnTabMonstersClicked);
		Btn_TabMonsters->OnClicked.AddUniqueDynamic(this, &UCNF_Codex::OnTabMonstersClicked);
	}
	if (Btn_TabPotions)
	{
		Btn_TabPotions->OnClicked.RemoveDynamic(this, &UCNF_Codex::OnTabPotionsClicked);
		Btn_TabPotions->OnClicked.AddUniqueDynamic(this, &UCNF_Codex::OnTabPotionsClicked);
	}
	if (Btn_Close)
	{
		Btn_Close->OnClicked.RemoveDynamic(this, &UCNF_Codex::OnCloseClicked);
		Btn_Close->OnClicked.AddUniqueDynamic(this, &UCNF_Codex::OnCloseClicked);
	}
	if (SearchTextBox)
	{
		SearchTextBox->OnTextChanged.RemoveDynamic(this, &UCNF_Codex::OnSearchTextChanged);
		SearchTextBox->OnTextChanged.AddUniqueDynamic(this, &UCNF_Codex::OnSearchTextChanged);
	}

	CurrentTab = ECodexTab::Cards;
	CurrentFilterText.Empty();
	PopulateCards();
}

void UCNF_Codex::OnTabCardsClicked()
{
	CurrentTab = ECodexTab::Cards;
	PopulateCards(CurrentFilterText);
}

void UCNF_Codex::OnTabRelicsClicked()
{
	CurrentTab = ECodexTab::Relics;
	PopulateRelics(CurrentFilterText);
}

void UCNF_Codex::OnTabMonstersClicked()
{
	CurrentTab = ECodexTab::Monsters;
	PopulateMonsters(CurrentFilterText);
}

void UCNF_Codex::OnTabPotionsClicked()
{
	CurrentTab = ECodexTab::Potions;
	PopulatePotions(CurrentFilterText);
}

void UCNF_Codex::OnCloseClicked()
{
	ClosePopup();
}

void UCNF_Codex::OnSearchTextChanged(const FText& Text)
{
	CurrentFilterText = Text.ToString();
	RefreshCurrentTab();
}

void UCNF_Codex::RefreshCurrentTab()
{
	switch (CurrentTab)
	{
	case ECodexTab::Cards:
		PopulateCards(CurrentFilterText);
		break;
	case ECodexTab::Relics:
		PopulateRelics(CurrentFilterText);
		break;
	case ECodexTab::Monsters:
		PopulateMonsters(CurrentFilterText);
		break;
	case ECodexTab::Potions:
		PopulatePotions(CurrentFilterText);
		break;
	}
}

void UCNF_Codex::PopulateCards(const FString& FilterText)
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

	UWrapBox* GridWrap = NewObject<UWrapBox>(this);
	GridWrap->SetInnerSlotPadding(FVector2D(16.f, 16.f));
	GridWrap->SetWrapSize(1400.f);
	GridWrap->SetExplicitWrapSize(true);
	ScrollBox_Content->AddChild(GridWrap);

	static const FString ContextString(TEXT("Codex_Cards"));
	TArray<FName> RowNames = CardDataTable->GetRowNames();

	int32 LoadedCount = 0;
	for (const FName& RowName : RowNames)
	{
		const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(RowName, ContextString);
		if (!Row)
		{
			continue;
		}

		if (!FilterText.IsEmpty())
		{
			const FString CardNameStr = Row->CardName.ToString();
			const FString DescStr = Row->Description.ToString();
			if (!CardNameStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
				!DescStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
				!RowName.ToString().Contains(FilterText, ESearchCase::IgnoreCase))
			{
				continue;
			}
		}

		if (!CardWidgetClass)
		{
			CardWidgetClass = StaticLoadClass(UCNF_CardWidget::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_CardWidget.WBP_CardWidget_C"));
			if (!CardWidgetClass)
			{
				CardWidgetClass = StaticLoadClass(UCNF_CardWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_CardWidget.WBP_CardWidget_C"));
				if (!CardWidgetClass)
				{
					CardWidgetClass = UCNF_CardWidget::StaticClass();
				}
			}
		}

		if (CardWidgetClass)
		{
			if (UCNF_CardWidget* CardWidget = CreateWidget<UCNF_CardWidget>(this, CardWidgetClass))
			{
				CardWidget->CardID = RowName;
				CardWidget->UpdateCardUI(CardDataTable);

				UWrapBoxSlot* WrapSlot = GridWrap->AddChildToWrapBox(CardWidget);
				if (WrapSlot)
				{
					WrapSlot->SetPadding(FMargin(10.f));
				}
				++LoadedCount;
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[Codex] 카드 도감 %d장 로딩 및 그리드 배치 완료"), LoadedCount);
}

void UCNF_Codex::PopulateRelics(const FString& FilterText)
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

	UWrapBox* GridWrap = NewObject<UWrapBox>(this);
	GridWrap->SetInnerSlotPadding(FVector2D(16.f, 16.f));
	GridWrap->SetWrapSize(1400.f);
	GridWrap->SetExplicitWrapSize(true);
	ScrollBox_Content->AddChild(GridWrap);

	static const FString ContextString(TEXT("Codex_Relics"));
	TArray<FName> RowNames = RelicDataTable->GetRowNames();

	int32 LoadedCount = 0;
	for (const FName& RowName : RowNames)
	{
		const FCNF_RelicDataRow* Row = RelicDataTable->FindRow<FCNF_RelicDataRow>(RowName, ContextString);
		if (!Row)
		{
			continue;
		}

		if (!FilterText.IsEmpty())
		{
			const FString NameStr = Row->RelicName.ToString();
			const FString DescStr = Row->Description.ToString();
			if (!NameStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
				!DescStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
				!RowName.ToString().Contains(FilterText, ESearchCase::IgnoreCase))
			{
				continue;
			}
		}

		// 카드 스타일의 성유물 슬롯 생성
		USizeBox* CardSizeBox = NewObject<USizeBox>(this);
		CardSizeBox->SetWidthOverride(320.f);
		CardSizeBox->SetHeightOverride(160.f);

		UBorder* ItemBorder = NewObject<UBorder>(this);
		ItemBorder->SetBrushColor(FLinearColor(0.05f, 0.08f, 0.16f, 0.95f)); // 사이버 딥 블루
		ItemBorder->SetPadding(FMargin(14.f));
		CardSizeBox->AddChild(ItemBorder);

		UVerticalBox* VBox = NewObject<UVerticalBox>(this);
		ItemBorder->AddChild(VBox);

		// 성유물 이름
		UTextBlock* TitleText = NewObject<UTextBlock>(this);
		TitleText->SetText(Row->RelicName.IsEmpty() ? FText::FromName(RowName) : Row->RelicName);
		FSlateFontInfo TitleFont = TitleText->GetFont();
		TitleFont.Size = 16;
		TitleText->SetFont(TitleFont);
		TitleText->SetColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.9f, 1.0f, 1.0f))); // 네온 시안
		VBox->AddChild(TitleText);

		// 설명
		UTextBlock* DescText = NewObject<UTextBlock>(this);
		DescText->SetText(Row->Description);
		DescText->SetAutoWrapText(true);
		FSlateFontInfo DescFont = DescText->GetFont();
		DescFont.Size = 12;
		DescText->SetFont(DescFont);
		DescText->SetColorAndOpacity(FSlateColor(FLinearColor(0.8f, 0.85f, 0.9f, 1.0f)));
		VBox->AddChild(DescText);

		// 보너스 스탯 정보
		FString StatBonusStr;
		if (Row->BonusMana > 0.f) StatBonusStr += FString::Printf(TEXT("마나 +%.0f  "), Row->BonusMana);
		if (Row->BonusBlock > 0.f) StatBonusStr += FString::Printf(TEXT("방어도 +%.0f  "), Row->BonusBlock);
		if (Row->BonusStrength > 0.f) StatBonusStr += FString::Printf(TEXT("힘 +%.0f  "), Row->BonusStrength);
		if (Row->CardTriggerInterval > 0) StatBonusStr += FString::Printf(TEXT("%d회 공격시 x%.1f 피해  "), Row->CardTriggerInterval, Row->AttackDamageMultiplier);
		if (Row->EndBattleHealAmount > 0.f) StatBonusStr += FString::Printf(TEXT("전투후 +%.0f HP 회복"), Row->EndBattleHealAmount);

		if (!StatBonusStr.IsEmpty())
		{
			UTextBlock* StatText = NewObject<UTextBlock>(this);
			StatText->SetText(FText::FromString(StatBonusStr));
			FSlateFontInfo StatFont = StatText->GetFont();
			StatFont.Size = 11;
			StatText->SetFont(StatFont);
			StatText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.2f, 0.6f, 1.0f))); // 네온 핑크
			VBox->AddChild(StatText);
		}

		UWrapBoxSlot* WrapSlot = GridWrap->AddChildToWrapBox(CardSizeBox);
		if (WrapSlot)
		{
			WrapSlot->SetPadding(FMargin(8.f));
		}
		++LoadedCount;
	}

	UE_LOG(LogCNF, Log, TEXT("[Codex] 성유물 도감 %d개 로딩 완료"), LoadedCount);
}

void UCNF_Codex::PopulateMonsters(const FString& FilterText)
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

	UWrapBox* GridWrap = NewObject<UWrapBox>(this);
	GridWrap->SetInnerSlotPadding(FVector2D(16.f, 16.f));
	GridWrap->SetWrapSize(1400.f);
	GridWrap->SetExplicitWrapSize(true);
	ScrollBox_Content->AddChild(GridWrap);

	static const FString ContextString(TEXT("Codex_Monsters"));
	TArray<FName> RowNames = MonsterDataTable->GetRowNames();

	int32 LoadedCount = 0;
	for (const FName& RowName : RowNames)
	{
		const FCNF_MonsterDataRow* Row = MonsterDataTable->FindRow<FCNF_MonsterDataRow>(RowName, ContextString);
		if (!Row)
		{
			continue;
		}

		if (!FilterText.IsEmpty())
		{
			const FString NameStr = Row->MonsterName.ToString();
			if (!NameStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
				!RowName.ToString().Contains(FilterText, ESearchCase::IgnoreCase))
			{
				continue;
			}
		}

		USizeBox* CardSizeBox = NewObject<USizeBox>(this);
		CardSizeBox->SetWidthOverride(320.f);
		CardSizeBox->SetHeightOverride(150.f);

		UBorder* ItemBorder = NewObject<UBorder>(this);
		ItemBorder->SetBrushColor(FLinearColor(0.12f, 0.05f, 0.1f, 0.95f)); // 다크 레드/퍼플
		ItemBorder->SetPadding(FMargin(14.f));
		CardSizeBox->AddChild(ItemBorder);

		UVerticalBox* VBox = NewObject<UVerticalBox>(this);
		ItemBorder->AddChild(VBox);

		// 몬스터 이름
		UTextBlock* TitleText = NewObject<UTextBlock>(this);
		TitleText->SetText(Row->MonsterName.IsEmpty() ? FText::FromName(RowName) : Row->MonsterName);
		FSlateFontInfo TitleFont = TitleText->GetFont();
		TitleFont.Size = 16;
		TitleText->SetFont(TitleFont);
		TitleText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.2f, 0.35f, 1.0f))); // 네온 레드
		VBox->AddChild(TitleText);

		// 몬스터 등급 및 체력
		FString TypeStr;
		switch (Row->MonsterType)
		{
		case ECNF_MonsterType::Minion: TypeStr = TEXT("일반 몬스터 (Minion)"); break;
		case ECNF_MonsterType::Elite:  TypeStr = TEXT("★ 엘리트 몬스터 (Elite)"); break;
		case ECNF_MonsterType::Boss:   TypeStr = TEXT("💀 보스 (Boss)"); break;
		}

		UTextBlock* TypeText = NewObject<UTextBlock>(this);
		TypeText->SetText(FText::FromString(TypeStr));
		FSlateFontInfo TypeFont = TypeText->GetFont();
		TypeFont.Size = 13;
		TypeText->SetFont(TypeFont);
		TypeText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.8f, 0.2f, 1.0f))); // 골드
		VBox->AddChild(TypeText);

		UTextBlock* HPText = NewObject<UTextBlock>(this);
		HPText->SetText(FText::Format(NSLOCTEXT("Codex", "HPFormat", "최대 체력: {0} HP"), FText::AsNumber(FMath::RoundToInt(Row->MaxHealth))));
		FSlateFontInfo HPFont = HPText->GetFont();
		HPFont.Size = 13;
		HPText->SetFont(HPFont);
		HPText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		VBox->AddChild(HPText);

		UWrapBoxSlot* WrapSlot = GridWrap->AddChildToWrapBox(CardSizeBox);
		if (WrapSlot)
		{
			WrapSlot->SetPadding(FMargin(8.f));
		}
		++LoadedCount;
	}

	UE_LOG(LogCNF, Log, TEXT("[Codex] 몬스터 도감 %d개 로딩 완료"), LoadedCount);
}

void UCNF_Codex::PopulatePotions(const FString& FilterText)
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

	UWrapBox* GridWrap = NewObject<UWrapBox>(this);
	GridWrap->SetInnerSlotPadding(FVector2D(16.f, 16.f));
	GridWrap->SetWrapSize(1400.f);
	GridWrap->SetExplicitWrapSize(true);
	ScrollBox_Content->AddChild(GridWrap);

	static const FString ContextString(TEXT("Codex_Potions"));
	TArray<FName> RowNames = PotionDataTable->GetRowNames();

	int32 LoadedCount = 0;
	for (const FName& RowName : RowNames)
	{
		const FCNF_PotionDataRow* Row = PotionDataTable->FindRow<FCNF_PotionDataRow>(RowName, ContextString);
		if (!Row)
		{
			continue;
		}

		if (!FilterText.IsEmpty())
		{
			const FString NameStr = Row->PotionName.ToString();
			if (!NameStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
				!RowName.ToString().Contains(FilterText, ESearchCase::IgnoreCase))
			{
				continue;
			}
		}

		USizeBox* CardSizeBox = NewObject<USizeBox>(this);
		CardSizeBox->SetWidthOverride(320.f);
		CardSizeBox->SetHeightOverride(140.f);

		UBorder* ItemBorder = NewObject<UBorder>(this);
		ItemBorder->SetBrushColor(FLinearColor(0.04f, 0.12f, 0.08f, 0.95f)); // 다크 에메랄드
		ItemBorder->SetPadding(FMargin(14.f));
		CardSizeBox->AddChild(ItemBorder);

		UVerticalBox* VBox = NewObject<UVerticalBox>(this);
		ItemBorder->AddChild(VBox);

		// 물약 이름
		UTextBlock* TitleText = NewObject<UTextBlock>(this);
		TitleText->SetText(Row->PotionName.IsEmpty() ? FText::FromName(RowName) : Row->PotionName);
		FSlateFontInfo TitleFont = TitleText->GetFont();
		TitleFont.Size = 16;
		TitleText->SetFont(TitleFont);
		TitleText->SetColorAndOpacity(FSlateColor(FLinearColor(0.0f, 1.0f, 0.6f, 1.0f))); // 네온 그린
		VBox->AddChild(TitleText);

		// 효과 설명
		FString EffectStr;
		switch (Row->EffectType)
		{
		case ECNF_PotionEffectType::Heal:       EffectStr = FString::Printf(TEXT("체력 +%.0f HP 즉시 회복"), Row->Value); break;
		case ECNF_PotionEffectType::Energy:     EffectStr = FString::Printf(TEXT("에너지(마나) +%.0f 완충"), Row->Value); break;
		case ECNF_PotionEffectType::Block:      EffectStr = FString::Printf(TEXT("방어도 +%.0f 획득"), Row->Value); break;
		case ECNF_PotionEffectType::DebuffWeak: EffectStr = FString::Printf(TEXT("적 전체에 약화 %d턴 부여"), FMath::RoundToInt(Row->Value)); break;
		case ECNF_PotionEffectType::BombDamage: EffectStr = FString::Printf(TEXT("적 전체에 폭탄 피해 %.0f"), Row->Value); break;
		}

		UTextBlock* EffectText = NewObject<UTextBlock>(this);
		EffectText->SetText(FText::FromString(EffectStr));
		FSlateFontInfo EffectFont = EffectText->GetFont();
		EffectFont.Size = 13;
		EffectText->SetFont(EffectFont);
		EffectText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		VBox->AddChild(EffectText);

		// 희귀도
		FString RarityStr;
		switch (Row->Rarity)
		{
		case ECNF_PotionRarity::Common:   RarityStr = TEXT("일반 (Common)"); break;
		case ECNF_PotionRarity::Uncommon: RarityStr = TEXT("고급 (Uncommon)"); break;
		case ECNF_PotionRarity::Rare:     RarityStr = TEXT("희귀 (Rare)"); break;
		}
		UTextBlock* RarityText = NewObject<UTextBlock>(this);
		RarityText->SetText(FText::FromString(RarityStr));
		FSlateFontInfo RarityFont = RarityText->GetFont();
		RarityFont.Size = 11;
		RarityText->SetFont(RarityFont);
		RarityText->SetColorAndOpacity(FSlateColor(FLinearColor(0.6f, 0.7f, 0.8f, 1.0f)));
		VBox->AddChild(RarityText);

		UWrapBoxSlot* WrapSlot = GridWrap->AddChildToWrapBox(CardSizeBox);
		if (WrapSlot)
		{
			WrapSlot->SetPadding(FMargin(8.f));
		}
		++LoadedCount;
	}

	UE_LOG(LogCNF, Log, TEXT("[Codex] 물약 도감 %d개 로딩 완료"), LoadedCount);
}
