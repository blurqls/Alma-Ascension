#include "UI/Lobby/CNF_Codex.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "CodeNeonForge.h"
#include "UI/CNF_CardWidget.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Components/CheckBox.h"
#include "Components/Image.h"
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

	static ConstructorHelpers::FClassFinder<UCNF_CardWidget> CardWidgetFinder(TEXT("/Game/UI/WBP_CardWidget"));
	if (CardWidgetFinder.Succeeded())
	{
		CardWidgetClass = CardWidgetFinder.Class;
	}
	else
	{
		static ConstructorHelpers::FClassFinder<UCNF_CardWidget> FallbackFinder(TEXT("/Game/UI/Dungeon/WBP_CardWidget"));
		if (FallbackFinder.Succeeded())
		{
			CardWidgetClass = FallbackFinder.Class;
		}
	}
}

void UCNF_Codex::ClosePopup()
{
	// 📖 서브 도감 뷰(카드/성유물/포션/몬스터)에서 ESC 입력 시 도감 전체를 닫지 않고 메인 허브로 먼저 복귀
	if (CurrentViewMode != ECodexViewMode::Hub)
	{
		SwitchViewMode(ECodexViewMode::Hub);
		return;
	}

	Super::ClosePopup();
}

void UCNF_Codex::NativeConstruct()
{
	Super::NativeConstruct();

	// ─── 1. 메인 허브 4대 카테고리 버튼 바인딩 ───
	if (Btn_CategoryCards)
	{
		Btn_CategoryCards->OnClicked.RemoveAll(this);
		Btn_CategoryCards->OnClicked.AddDynamic(this, &UCNF_Codex::OnCategoryCardsClicked);
	}
	if (Btn_CategoryRelics)
	{
		Btn_CategoryRelics->OnClicked.RemoveAll(this);
		Btn_CategoryRelics->OnClicked.AddDynamic(this, &UCNF_Codex::OnCategoryRelicsClicked);
	}
	if (Btn_CategoryPotions)
	{
		Btn_CategoryPotions->OnClicked.RemoveAll(this);
		Btn_CategoryPotions->OnClicked.AddDynamic(this, &UCNF_Codex::OnCategoryPotionsClicked);
	}
	if (Btn_CategoryMonsters)
	{
		Btn_CategoryMonsters->OnClicked.RemoveAll(this);
		Btn_CategoryMonsters->OnClicked.AddDynamic(this, &UCNF_Codex::OnCategoryMonstersClicked);
	}

	if (Btn_BackToHub)
	{
		Btn_BackToHub->OnClicked.RemoveAll(this);
		Btn_BackToHub->OnClicked.AddDynamic(this, &UCNF_Codex::OnBackToHubClicked);
	}

	// ─── 2. 캐릭터 통계 & 런 히스토리 (준비 중 안내 및 비활성화) ───
	if (Btn_CharacterStats)
	{
		Btn_CharacterStats->SetIsEnabled(false);
		Btn_CharacterStats->SetToolTipText(CNFLOC("UI.Codex.StatsComingSoon", "캐릭터 통계 기능은 준비 중입니다."));
	}
	if (Btn_RunHistory)
	{
		Btn_RunHistory->SetIsEnabled(false);
		Btn_RunHistory->SetToolTipText(CNFLOC("UI.Codex.HistoryComingSoon", "런 히스토리 기능은 준비 중입니다."));
	}

	// ─── 3. 상단 헤더 서브 탭 버튼 바인딩 ───
	if (Btn_TabCards)
	{
		Btn_TabCards->OnClicked.RemoveAll(this);
		Btn_TabCards->OnClicked.AddDynamic(this, &UCNF_Codex::OnTabCardsClicked);
	}
	if (Btn_TabRelics)
	{
		Btn_TabRelics->OnClicked.RemoveAll(this);
		Btn_TabRelics->OnClicked.AddDynamic(this, &UCNF_Codex::OnTabRelicsClicked);
	}
	if (Btn_TabMonsters)
	{
		Btn_TabMonsters->OnClicked.RemoveAll(this);
		Btn_TabMonsters->OnClicked.AddDynamic(this, &UCNF_Codex::OnTabMonstersClicked);
	}
	if (Btn_TabPotions)
	{
		Btn_TabPotions->OnClicked.RemoveAll(this);
		Btn_TabPotions->OnClicked.AddDynamic(this, &UCNF_Codex::OnTabPotionsClicked);
	}
	if (Btn_Close)
	{
		Btn_Close->OnClicked.RemoveAll(this);
		Btn_Close->OnClicked.AddDynamic(this, &UCNF_Codex::OnCloseClicked);
	}
	if (SearchTextBox)
	{
		SearchTextBox->OnTextChanged.RemoveAll(this);
		SearchTextBox->OnTextChanged.AddDynamic(this, &UCNF_Codex::OnSearchTextChanged);
	}
	if (CheckBox_ViewUpgrade)
	{
		CheckBox_ViewUpgrade->OnCheckStateChanged.RemoveAll(this);
		CheckBox_ViewUpgrade->OnCheckStateChanged.AddDynamic(this, &UCNF_Codex::OnUpgradeCheckStateChanged);
	}

	CurrentFilterText.Empty();
	SwitchViewMode(ECodexViewMode::Hub);
}

void UCNF_Codex::NativeDestruct()
{
	if (Btn_CategoryCards)    Btn_CategoryCards->OnClicked.RemoveAll(this);
	if (Btn_CategoryRelics)   Btn_CategoryRelics->OnClicked.RemoveAll(this);
	if (Btn_CategoryPotions)  Btn_CategoryPotions->OnClicked.RemoveAll(this);
	if (Btn_CategoryMonsters) Btn_CategoryMonsters->OnClicked.RemoveAll(this);
	if (Btn_BackToHub)        Btn_BackToHub->OnClicked.RemoveAll(this);
	if (Btn_TabCards)         Btn_TabCards->OnClicked.RemoveAll(this);
	if (Btn_TabRelics)        Btn_TabRelics->OnClicked.RemoveAll(this);
	if (Btn_TabMonsters)      Btn_TabMonsters->OnClicked.RemoveAll(this);
	if (Btn_TabPotions)       Btn_TabPotions->OnClicked.RemoveAll(this);
	if (Btn_Close)            Btn_Close->OnClicked.RemoveAll(this);
	if (SearchTextBox)        SearchTextBox->OnTextChanged.RemoveAll(this);
	if (CheckBox_ViewUpgrade) CheckBox_ViewUpgrade->OnCheckStateChanged.RemoveAll(this);

	Super::NativeDestruct();
}

void UCNF_Codex::SwitchViewMode(ECodexViewMode NewMode)
{
	const bool bModeChanged = (CurrentViewMode != NewMode);
	CurrentViewMode = NewMode;

	if (Panel_CodexHubView && Panel_CodexSubView)
	{
		if (NewMode == ECodexViewMode::Hub)
		{
			Panel_CodexHubView->SetVisibility(ESlateVisibility::Visible);
			Panel_CodexSubView->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Panel_CodexHubView->SetVisibility(ESlateVisibility::Collapsed);
			Panel_CodexSubView->SetVisibility(ESlateVisibility::Visible);
		}
	}

	if (bModeChanged)
	{
		CurrentFilterText.Empty();
		if (SearchTextBox)
		{
			bIsResettingFilter = true;
			SearchTextBox->SetText(FText::GetEmpty());
			bIsResettingFilter = false;
		}
		if (ScrollBox_Content)
		{
			ScrollBox_Content->ClearChildren();
			ScrollBox_Content->ScrollToStart();
		}
	}

	if (CheckBox_ViewUpgrade)
	{
		CheckBox_ViewUpgrade->SetVisibility(NewMode == ECodexViewMode::Cards ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	RefreshCurrentView();
}

void UCNF_Codex::OnCategoryCardsClicked()    { SwitchViewMode(ECodexViewMode::Cards); }
void UCNF_Codex::OnCategoryRelicsClicked()   { SwitchViewMode(ECodexViewMode::Relics); }
void UCNF_Codex::OnCategoryPotionsClicked()  { SwitchViewMode(ECodexViewMode::Potions); }
void UCNF_Codex::OnCategoryMonstersClicked() { SwitchViewMode(ECodexViewMode::Monsters); }

void UCNF_Codex::OnBackToHubClicked()
{
	if (CurrentViewMode == ECodexViewMode::Hub)
	{
		// 🏠 도감 메인 허브 뷰에서 뒤로가기 클릭 시 도감 팝업 전체를 닫고 메인 로비로 복귀!
		Super::ClosePopup();
	}
	else
	{
		// 📖 서브 도감 뷰에서 뒤로가기 클릭 시 도감 메인 허브 뷰로 스위칭!
		SwitchViewMode(ECodexViewMode::Hub);
	}
}

void UCNF_Codex::OnTabCardsClicked()         { SwitchViewMode(ECodexViewMode::Cards); }
void UCNF_Codex::OnTabRelicsClicked()        { SwitchViewMode(ECodexViewMode::Relics); }
void UCNF_Codex::OnTabPotionsClicked()       { SwitchViewMode(ECodexViewMode::Potions); }
void UCNF_Codex::OnTabMonstersClicked()      { SwitchViewMode(ECodexViewMode::Monsters); }

void UCNF_Codex::OnCloseClicked()             { Super::ClosePopup(); }

void UCNF_Codex::OnSearchTextChanged(const FText& Text)
{
	if (bIsResettingFilter)
	{
		return;
	}
	CurrentFilterText = Text.ToString();
	RefreshCurrentView();
}

namespace
{
	UCNF_CardWidget* GetCardWidgetFromGridChild(UWidget* ChildWidget)
	{
		if (!ChildWidget)
		{
			return nullptr;
		}
		if (UCNF_CardWidget* Direct = Cast<UCNF_CardWidget>(ChildWidget))
		{
			return Direct;
		}
		if (UPanelWidget* Panel = Cast<UPanelWidget>(ChildWidget))
		{
			while (Panel && Panel->GetChildrenCount() > 0)
			{
				UWidget* Inner = Panel->GetChildAt(0);
				if (UCNF_CardWidget* Found = Cast<UCNF_CardWidget>(Inner))
				{
					return Found;
				}
				Panel = Cast<UPanelWidget>(Inner);
			}
		}
		return nullptr;
	}
}

void UCNF_Codex::OnUpgradeCheckStateChanged(bool bIsChecked)
{
	// 🚀 슬레이트 위젯을 전면 파괴 후 재배치하지 않고, 이미 존재하는 카드 위젯의 텍스트만 인플레이스(In-Place)로 갱신하여 1px 떨림/진동 100% 제거!
	if (CurrentViewMode == ECodexViewMode::Cards && ScrollBox_Content && ScrollBox_Content->GetChildrenCount() > 0)
	{
		if (UWrapBox* GridWrap = Cast<UWrapBox>(ScrollBox_Content->GetChildAt(0)))
		{
			const int32 ChildNum = GridWrap->GetChildrenCount();
			if (ChildNum > 0 && GetCardWidgetFromGridChild(GridWrap->GetChildAt(0)) != nullptr)
			{
				for (int32 i = 0; i < ChildNum; ++i)
				{
					if (UCNF_CardWidget* CardWidget = GetCardWidgetFromGridChild(GridWrap->GetChildAt(i)))
					{
						FName BaseID;
						bool bIsUpgraded = false;
						FCNF_CardDataRow::ParseCardID(CardWidget->CardID, BaseID, bIsUpgraded);

						if (bIsChecked)
						{
							FString UpgradedCardIDStr = BaseID.ToString();
							if (!UpgradedCardIDStr.EndsWith(TEXT("+")))
							{
								UpgradedCardIDStr += TEXT("+");
							}
							CardWidget->CardID = FName(*UpgradedCardIDStr);
							CardWidget->SetUpgradePreviewMode(true);
						}
						else
						{
							CardWidget->CardID = BaseID;
							CardWidget->SetUpgradePreviewMode(false);
						}

						if (CardDataTable)
						{
							CardWidget->UpdateCardUI(CardDataTable);
						}
					}
				}
				return;
			}
		}
	}

	RefreshCurrentView();
}

void UCNF_Codex::OnLanguageRefreshed_Implementation()
{
	// PopulateCards 등은 기존 자식 위젯이 있으면 가시성만 토글하는 인플레이스 경로를 타므로,
	// 언어 전환 시에는 콘텐츠를 먼저 비운 뒤 현재 뷰 모드/필터 상태 그대로 완전히 다시 그린다.
	if (ScrollBox_Content)
	{
		ScrollBox_Content->ClearChildren();
	}
	RefreshCurrentView();
}

void UCNF_Codex::RefreshCurrentView()
{
	switch (CurrentViewMode)
	{
	case ECodexViewMode::Cards:    PopulateCards(CurrentFilterText); break;
	case ECodexViewMode::Relics:   PopulateRelics(CurrentFilterText); break;
	case ECodexViewMode::Potions:  PopulatePotions(CurrentFilterText); break;
	case ECodexViewMode::Monsters: PopulateMonsters(CurrentFilterText); break;
	default: break;
	}
}

void UCNF_Codex::PopulateCards(const FString& FilterText)
{
	if (Text_CategoryTitle)
	{
		Text_CategoryTitle->SetText(CNFLOC("UI.Codex.CardTitle", "카드 도감"));
	}
	if (!ScrollBox_Content || !CardDataTable)
	{
		return;
	}

	// 🚀 이미 카드 위젯들이 구축되어 있다면, 위젯 파괴/재생성 없이 가시성(Visibility)만 인플레이스 조절하여 검색 시 글자 떨림/진동 100% 제거!
	if (ScrollBox_Content->GetChildrenCount() > 0)
	{
		if (UWrapBox* GridWrap = Cast<UWrapBox>(ScrollBox_Content->GetChildAt(0)))
		{
			const int32 ChildNum = GridWrap->GetChildrenCount();
			if (ChildNum > 0 && GetCardWidgetFromGridChild(GridWrap->GetChildAt(0)) != nullptr)
			{
				static const FString ContextString(TEXT("Codex_Cards_Filter"));
				for (int32 i = 0; i < ChildNum; ++i)
				{
					UWidget* ChildSlotWidget = GridWrap->GetChildAt(i);
					if (UCNF_CardWidget* CardWidget = GetCardWidgetFromGridChild(ChildSlotWidget))
					{
						FName BaseID;
						bool bIsUpgraded = false;
						FCNF_CardDataRow::ParseCardID(CardWidget->CardID, BaseID, bIsUpgraded);

						bool bMatchesFilter = true;
						if (!FilterText.IsEmpty())
						{
							if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(BaseID, ContextString))
							{
								const FString EffectiveNameStr = Row->GetEffectiveCardName(bIsUpgraded).ToString();
								const FString CardNameStr = Row->CardName.ToString();
								const FString DescStr = Row->Description.ToString();
								const FString IDStr = BaseID.ToString();

								if (!EffectiveNameStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
									!CardNameStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
									!DescStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
									!IDStr.Contains(FilterText, ESearchCase::IgnoreCase))
								{
									bMatchesFilter = false;
								}
							}
						}

						ChildSlotWidget->SetVisibility(bMatchesFilter ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
					}
				}
				return;
			}
		}
	}

	ScrollBox_Content->ClearChildren();

	if (!CardDataTable)
	{
		UE_LOG(LogCNF, Warning, TEXT("[Codex] CardDataTable 이 비어있음"));
		return;
	}

	const float EffectiveScale = FMath::Clamp(CardScaleInCodex, 0.4f, 1.5f);
	const float BaseCardWidth = 210.0f;
	const float BaseCardHeight = 300.0f;
	const float CardSlotWidth = BaseCardWidth * EffectiveScale;
	const float CardSlotHeight = BaseCardHeight * EffectiveScale;

	UWrapBox* GridWrap = NewObject<UWrapBox>(this);
	GridWrap->SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
	GridWrap->SetInnerSlotPadding(CardGridInnerPadding);

	float EffectiveWrapSize = CardGridWrapSize;
	if (CardsPerRow > 0)
	{
		const float SingleItemTotalWidth = CardSlotWidth + CardSlotPadding.Left + CardSlotPadding.Right + CardGridInnerPadding.X;
		EffectiveWrapSize = (SingleItemTotalWidth * CardsPerRow) + 10.0f;
	}
	GridWrap->SetWrapSize(EffectiveWrapSize);
	GridWrap->SetExplicitWrapSize(true);
	ScrollBox_Content->AddChild(GridWrap);

	static const FString ContextString(TEXT("Codex_Cards"));
	TArray<FName> RowNames = CardDataTable->GetRowNames();

	const bool bViewUpgrade = CheckBox_ViewUpgrade && CheckBox_ViewUpgrade->IsChecked();

	if (!CardWidgetClass)
	{
		CardWidgetClass = StaticLoadClass(UCNF_CardWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_CardWidget.WBP_CardWidget_C"));
		if (!CardWidgetClass)
		{
			CardWidgetClass = StaticLoadClass(UCNF_CardWidget::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_CardWidget.WBP_CardWidget_C"));
		}
		if (!CardWidgetClass)
		{
			UE_LOG(LogCNF, Warning, TEXT("[Codex] CardWidgetClass is null! Check BP_Codex."));
			CardWidgetClass = UCNF_CardWidget::StaticClass();
		}
	}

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
			const FString EffectiveNameStr = Row->GetEffectiveCardName(bViewUpgrade).ToString();
			const FString CardNameStr = Row->CardName.ToString();
			const FString DescStr = Row->Description.ToString();
			const FString RowNameStr = RowName.ToString();

			if (!EffectiveNameStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
				!CardNameStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
				!DescStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
				!RowNameStr.Contains(FilterText, ESearchCase::IgnoreCase))
			{
				continue;
			}
		}

		if (UCNF_CardWidget* CardWidget = CreateWidget<UCNF_CardWidget>(this, CardWidgetClass))
		{
				if (bViewUpgrade)
				{
					FString UpgradedCardIDStr = RowName.ToString();
					if (!UpgradedCardIDStr.EndsWith(TEXT("+")))
					{
						UpgradedCardIDStr += TEXT("+");
					}
					CardWidget->CardID = FName(*UpgradedCardIDStr);
					CardWidget->SetUpgradePreviewMode(true);
				}
				else
				{
					CardWidget->CardID = RowName;
					CardWidget->SetUpgradePreviewMode(false);
				}

				CardWidget->UpdateCardUI(CardDataTable);

				// 🎨 도감 그리드 전용 SizeBox + ScaleBox 컨테이너: 카드 원본 비율을 완벽히 유지하며 축소 배치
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

				UWrapBoxSlot* WrapSlot = GridWrap->AddChildToWrapBox(CardContainer);
				if (WrapSlot)
				{
					WrapSlot->SetPadding(CardSlotPadding);
				}
				++LoadedCount;
			}
	}

	UE_LOG(LogCNF, Log, TEXT("[Codex] 카드 도감 %d장 로딩 및 그리드 배치 완료 (Scale: %.2f)"), LoadedCount, EffectiveScale);
}

void UCNF_Codex::PopulateRelics(const FString& FilterText)
{
	if (Text_CategoryTitle)
	{
		Text_CategoryTitle->SetText(CNFLOC("UI.Codex.RelicTitle", "유물 모음집"));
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
	TArray<FName> RowNames = RelicDataTable->GetRowNames();

	// 유물 카테고리 정의 (시작, 일반, 고급, 희귀, 보스)
	struct FRelicCategoryGroup
	{
		FString GroupTitle;
		FString GroupDescription;
		TArray<const FCNF_RelicDataRow*> Relics;
	};

	TMap<FString, FRelicCategoryGroup> Categories;
	Categories.Add(TEXT("Starting"), { TEXT("시작"), TEXT("각 캐릭터가 도전 시작 시 가지고 시작하는 유물들입니다."), {} });
	Categories.Add(TEXT("Common"),   { TEXT("일반"), TEXT("흔하게 발견되는 약한 유물들입니다."), {} });
	Categories.Add(TEXT("Uncommon"), { TEXT("고급"), TEXT("일반 유물보다 드물게 나타나는 강력한 유물들입니다."), {} });
	Categories.Add(TEXT("Rare"),     { TEXT("희귀"), TEXT("매우 희귀하게 발견되는 유물들입니다."), {} });
	Categories.Add(TEXT("Boss"),     { TEXT("보스"), TEXT("보스 처치 후 선택할 수 있는 강력한 유물들입니다."), {} });

	for (const FName& RowName : RowNames)
	{
		const FCNF_RelicDataRow* Row = RelicDataTable->FindRow<FCNF_RelicDataRow>(RowName, ContextString);
		if (!Row) continue;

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

		FString CatKey = TEXT("Common");
		if (RowName.ToString().Contains(TEXT("Starter")) || RowName.ToString().Contains(TEXT("Blood")) || RowName.ToString().Contains(TEXT("Snake")))
		{
			CatKey = TEXT("Starting");
		}
		else if (RowName.ToString().Contains(TEXT("Boss")))
		{
			CatKey = TEXT("Boss");
		}
		else if (Row->BonusMana > 0.f || Row->BonusStrength > 1.f)
		{
			CatKey = TEXT("Rare");
		}

		Categories[CatKey].Relics.Add(Row);
	}

	for (auto& Pair : Categories)
	{
		const FRelicCategoryGroup& Group = Pair.Value;
		if (Group.Relics.IsEmpty() && !FilterText.IsEmpty()) continue;

		UVerticalBox* SectionBox = NewObject<UVerticalBox>(this);

		// 유물 그리드 배치 (순수 콤팩트 누끼 아이콘 좌측 정렬 배치)
		UWrapBox* GridWrap = NewObject<UWrapBox>(this);
		GridWrap->SetHorizontalAlignment(EHorizontalAlignment::HAlign_Left);
		GridWrap->SetInnerSlotPadding(FVector2D(12.f, 12.f));
		GridWrap->SetWrapSize(1650.f);
		GridWrap->SetExplicitWrapSize(true);

		for (const FCNF_RelicDataRow* Row : Group.Relics)
		{
			// 🏆 슬레이 더 스파이어 정통 스타일: 사각형 배경 없는 순수 콤팩트 64x64 누끼 아이콘
			USizeBox* IconSizeBox = NewObject<USizeBox>(this);
			IconSizeBox->SetWidthOverride(64.f);
			IconSizeBox->SetHeightOverride(64.f);

			UImage* IconImg = NewObject<UImage>(this);
			if (!Row->RelicIcon.IsNull())
			{
				if (UTexture2D* IconTex = Row->RelicIcon.LoadSynchronous())
				{
					IconImg->SetBrushFromTexture(IconTex, true);
				}
			}
			IconSizeBox->AddChild(IconImg);

			// 💡 마우스 호버 시 유물 공식 이름 및 효능 설명 툴팁(ToolTip) 실시간 표출!
			const FString RelicNameStr = Row->RelicName.IsEmpty() ? Row->RelicID.ToString() : Row->RelicName.ToString();
			const FString ToolTipStr = FString::Printf(TEXT("🏆 [%s]\n%s"), *RelicNameStr, *Row->Description.ToString());
			IconSizeBox->SetToolTipText(FText::FromString(ToolTipStr));

			UWrapBoxSlot* WrapSlot = GridWrap->AddChildToWrapBox(IconSizeBox);
			if (WrapSlot)
			{
				WrapSlot->SetPadding(FMargin(8.f));
			}
		}

		SectionBox->AddChildToVerticalBox(GridWrap);
		ScrollBox_Content->AddChild(SectionBox);
	}
}

void UCNF_Codex::PopulateMonsters(const FString& FilterText)
{
	if (Text_CategoryTitle)
	{
		Text_CategoryTitle->SetText(CNFLOC("UI.Codex.MonsterTitle", "몬스터 도감"));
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
	GridWrap->SetHorizontalAlignment(EHorizontalAlignment::HAlign_Left);
	GridWrap->SetInnerSlotPadding(FVector2D(16.f, 16.f));
	GridWrap->SetWrapSize(1650.f);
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
		// 몬스터 타입 라벨은 한글 원문이 Text 섹션에 이미 번역돼 있으므로 원문키로 오버레이 조회
		TypeText->SetText(UCNF_LocSubsystem::TranslateBySource(FText::FromString(TypeStr)));
		FSlateFontInfo TypeFont = TypeText->GetFont();
		TypeFont.Size = 13;
		TypeText->SetFont(TypeFont);
		TypeText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.8f, 0.2f, 1.0f))); // 골드
		VBox->AddChild(TypeText);

		UTextBlock* HPText = NewObject<UTextBlock>(this);
		HPText->SetText(FText::Format(CNFLOC("UI.Codex.HPFormat", "최대 체력: {0} HP"), FText::AsNumber(FMath::RoundToInt(Row->MaxHealth))));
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
		Text_CategoryTitle->SetText(CNFLOC("UI.Codex.PotionTitle", "포션 연구실"));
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
	TArray<FName> RowNames = PotionDataTable->GetRowNames();

	struct FPotionCategoryGroup
	{
		FString GroupTitle;
		FString GroupDescription;
		TArray<const FCNF_PotionDataRow*> Potions;
	};

	TMap<ECNF_PotionRarity, FPotionCategoryGroup> Categories;
	Categories.Add(ECNF_PotionRarity::Common,   { TEXT("일반"), TEXT("첨탑에서 가장 자주 발견되는 포션들입니다."), {} });
	Categories.Add(ECNF_PotionRarity::Uncommon, { TEXT("고급"), TEXT("일반 포션보다 드물게 나타나는 강력한 포션들입니다."), {} });
	Categories.Add(ECNF_PotionRarity::Rare,     { TEXT("희귀"), TEXT("아주 드물게 만나볼 수 있는 희귀하고 강력한 포션들입니다."), {} });

	for (const FName& RowName : RowNames)
	{
		const FCNF_PotionDataRow* Row = PotionDataTable->FindRow<FCNF_PotionDataRow>(RowName, ContextString);
		if (!Row) continue;

		if (!FilterText.IsEmpty())
		{
			const FString NameStr = Row->PotionName.ToString();
			if (!NameStr.Contains(FilterText, ESearchCase::IgnoreCase) &&
				!RowName.ToString().Contains(FilterText, ESearchCase::IgnoreCase))
			{
				continue;
			}
		}

		if (Categories.Contains(Row->Rarity))
		{
			Categories[Row->Rarity].Potions.Add(Row);
		}
		else
		{
			Categories[ECNF_PotionRarity::Common].Potions.Add(Row);
		}
	}

	for (auto& Pair : Categories)
	{
		const FPotionCategoryGroup& Group = Pair.Value;
		if (Group.Potions.IsEmpty() && !FilterText.IsEmpty()) continue;

		UVerticalBox* SectionBox = NewObject<UVerticalBox>(this);

		// 포션 그리드 배치 (순수 콤팩트 누끼 아이콘 좌측 정렬 배치)

		UWrapBox* GridWrap = NewObject<UWrapBox>(this);
		GridWrap->SetHorizontalAlignment(EHorizontalAlignment::HAlign_Left);
		GridWrap->SetInnerSlotPadding(FVector2D(12.f, 12.f));
		GridWrap->SetWrapSize(1650.f);
		GridWrap->SetExplicitWrapSize(true);

		for (const FCNF_PotionDataRow* Row : Group.Potions)
		{
			// 🧪 슬레이 더 스파이어 정통 스타일: 사각형 배경 없는 순수 콤팩트 64x64 누끼 아이콘
			USizeBox* IconSizeBox = NewObject<USizeBox>(this);
			IconSizeBox->SetWidthOverride(64.f);
			IconSizeBox->SetHeightOverride(64.f);

			UImage* IconImg = NewObject<UImage>(this);
			if (!Row->PotionIcon.IsNull())
			{
				if (UTexture2D* IconTex = Row->PotionIcon.LoadSynchronous())
				{
					IconImg->SetBrushFromTexture(IconTex, true);
				}
			}
			IconSizeBox->AddChild(IconImg);

			// 💡 마우스 호버 시 포션 공식 이름 및 효과 설명 툴팁(ToolTip) 실시간 표출!
			const FString PotionNameStr = Row->PotionName.IsEmpty() ? Row->PotionID.ToString() : Row->PotionName.ToString();
			const FText EffectValue = FText::AsNumber(FMath::RoundToInt(Row->Value));
			FText EffectText;
			switch (Row->EffectType)
			{
			case ECNF_PotionEffectType::Heal:       EffectText = FText::Format(CNFLOC("UI.Codex.PotionEffect.Heal", "체력 +{0} HP 즉시 회복"), EffectValue); break;
			case ECNF_PotionEffectType::Energy:     EffectText = FText::Format(CNFLOC("UI.Codex.PotionEffect.Energy", "에너지(마나) +{0} 완충"), EffectValue); break;
			case ECNF_PotionEffectType::Block:      EffectText = FText::Format(CNFLOC("UI.Codex.PotionEffect.Block", "방어도 +{0} 획득"), EffectValue); break;
			case ECNF_PotionEffectType::DebuffWeak: EffectText = FText::Format(CNFLOC("UI.Codex.PotionEffect.Weak", "적 전체에 약화 {0}턴 부여"), EffectValue); break;
			case ECNF_PotionEffectType::Poison:     EffectText = FText::Format(CNFLOC("UI.Codex.PotionEffect.Poison", "적 전체에 중독 {0} 부여"), EffectValue); break;
			case ECNF_PotionEffectType::BombDamage: EffectText = FText::Format(CNFLOC("UI.Codex.PotionEffect.Bomb", "적 전체에 폭탄 피해 {0}"), EffectValue); break;
			case ECNF_PotionEffectType::Resurrect:  EffectText = FText::Format(CNFLOC("UI.Codex.PotionEffect.Resurrect", "치명상 시 체력 {0}%로 부활"), EffectValue); break;
			}

			const FString ToolTipStr = FString::Printf(TEXT("🧪 [%s]\n%s"), *PotionNameStr, *EffectText.ToString());
			IconSizeBox->SetToolTipText(FText::FromString(ToolTipStr));

			UWrapBoxSlot* WrapSlot = GridWrap->AddChildToWrapBox(IconSizeBox);
			if (WrapSlot)
			{
				WrapSlot->SetPadding(FMargin(8.f));
			}
		}

		SectionBox->AddChildToVerticalBox(GridWrap);
		ScrollBox_Content->AddChild(SectionBox);
	}
}
