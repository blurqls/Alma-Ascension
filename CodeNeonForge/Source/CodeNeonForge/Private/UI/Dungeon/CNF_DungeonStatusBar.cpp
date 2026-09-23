#include "UI/Dungeon/CNF_DungeonStatusBar.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Character/CNF_PlayerController.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_NodeManager.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "UI/Lobby/CNF_OptionsMenu.h"
#include "UI/Dungeon/CNF_CardListPopupUI.h"
#include "Data/CNF_TowerThemeData.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

UCNF_DungeonStatusBar::UCNF_DungeonStatusBar(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    static ConstructorHelpers::FClassFinder<UCNF_OptionsMenu> OptionsMenuFinder(TEXT("/Game/UI/Lobby/WBP_OptionsMenu"));
    if (OptionsMenuFinder.Succeeded())
    {
        OptionsMenuClass = OptionsMenuFinder.Class;
    }

    static ConstructorHelpers::FClassFinder<UCNF_CardListPopupUI> CardListPopupFinder(TEXT("/Game/UI/Dungeon/WBP_CardListPopupUI"));
    if (CardListPopupFinder.Succeeded())
    {
        CardListPopupClass = CardListPopupFinder.Class;
    }

    static ConstructorHelpers::FObjectFinder<UDataTable> CardDTFinder(TEXT("/Game/Data/DT_CardData"));
    if (CardDTFinder.Succeeded())
    {
        CardDataTable = CardDTFinder.Object;
    }
}

void UCNF_DungeonStatusBar::NativeConstruct()
{
    Super::NativeConstruct();

    // 상태 바 루트 컨테이너가 뷰포트 전체 클릭(HitTest)을 막지 않도록 SelfHitTestInvisible 설정
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);

    UE_LOG(LogCNF, Log, TEXT("[DungeonStatusBar] NativeConstruct 시작 (SelfHitTestInvisible 적용 완료)"));

    if (Btn_Map)
    {
        Btn_Map->OnClicked.AddUniqueDynamic(this, &UCNF_DungeonStatusBar::OnMapButtonClickedInternal);
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonStatusBar] NativeConstruct: Btn_Map이 null - BindWidgetOptional 실패 가능성"));
    }

    if (Btn_Settings)
    {
        Btn_Settings->OnClicked.AddUniqueDynamic(this, &UCNF_DungeonStatusBar::OnSettingsButtonClicked);
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonStatusBar] NativeConstruct: Btn_Settings가 null - BindWidgetOptional 실패 가능성"));
    }

    if (Btn_MasterDeck)
    {
        Btn_MasterDeck->OnClicked.AddUniqueDynamic(this, &UCNF_DungeonStatusBar::OnMasterDeckButtonClicked);
    }

    // 체력/최대체력 변경 시 HealthText를 갱신하도록 연결
    if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
    {
        if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
        {
            if (UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent())
            {
                HealthAttributeDelegateHandle = ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetHealthAttribute())
                    .AddUObject(this, &UCNF_DungeonStatusBar::HandleHealthAttributeChanged);
                MaxHealthAttributeDelegateHandle = ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetMaxHealthAttribute())
                    .AddUObject(this, &UCNF_DungeonStatusBar::HandleMaxHealthAttributeChanged);
                CachedCurrentHealth = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
                CachedMaxHealth = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
                SetHealthText();
            }
            else
            {
                UE_LOG(LogCNF, Warning, TEXT("[DungeonStatusBar] NativeConstruct: AbilitySystemComponent를 찾지 못해 체력 UI 바인딩 스킵 (%s)"),
                    *PlayerChar->GetName());
            }
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[DungeonStatusBar] NativeConstruct: PlayerController->GetPawn() 캐스트 실패"));
        }
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonStatusBar] NativeConstruct: GetOwningPlayer() 캐스트 실패 (ACNF_PlayerController 아님)"));
    }

    RefreshGoldAndFloorText();

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(RefreshTimerHandle, this, &UCNF_DungeonStatusBar::RefreshGoldAndFloorText, 0.25f, true);
    }

    UE_LOG(LogCNF, Log, TEXT("[DungeonStatusBar] NativeConstruct 완료 (0.25s 주기 타이머 가동)"));
}

void UCNF_DungeonStatusBar::NativeDestruct()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(RefreshTimerHandle);
    }

    if (Btn_Map)        Btn_Map->OnClicked.RemoveDynamic(this, &UCNF_DungeonStatusBar::OnMapButtonClickedInternal);
    if (Btn_Settings)   Btn_Settings->OnClicked.RemoveDynamic(this, &UCNF_DungeonStatusBar::OnSettingsButtonClicked);
    if (Btn_MasterDeck) Btn_MasterDeck->OnClicked.RemoveDynamic(this, &UCNF_DungeonStatusBar::OnMasterDeckButtonClicked);

    if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
    {
        if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
        {
            if (UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent())
            {
                if (HealthAttributeDelegateHandle.IsValid())
                {
                    ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetHealthAttribute())
                        .Remove(HealthAttributeDelegateHandle);
                    HealthAttributeDelegateHandle.Reset();
                }
                if (MaxHealthAttributeDelegateHandle.IsValid())
                {
                    ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetMaxHealthAttribute())
                        .Remove(MaxHealthAttributeDelegateHandle);
                    MaxHealthAttributeDelegateHandle.Reset();
                }
            }
        }
    }

    Super::NativeDestruct();
}

void UCNF_DungeonStatusBar::OnMapButtonClickedInternal()
{
    UE_LOG(LogCNF, Log, TEXT("[DungeonStatusBar] Btn_Map 클릭 → OnMapButtonClicked 브로드캐스트"));
    OnMapButtonClicked.Broadcast();
}

void UCNF_DungeonStatusBar::OnSettingsButtonClicked()
{
    if (!OptionsMenuClass)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonStatusBar] OnSettingsButtonClicked: OptionsMenuClass 미설정 - 에디터에서 WBP_OptionsMenu 지정 필요"));
        return;
    }

    // ⭐️ 설정 메뉴 중복 생성 방지: 이미 열려있다면 닫기(토글) 처리
    TArray<UUserWidget*> ActivePopups;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), ActivePopups, UCNF_OptionsMenu::StaticClass(), false);
    for (UUserWidget* Widget : ActivePopups)
    {
        if (Widget && Widget->IsInViewport() && Widget->IsVisible())
        {
            if (UCNF_OptionsMenu* ExistingOptions = Cast<UCNF_OptionsMenu>(Widget))
            {
                ExistingOptions->ClosePopup();
                return;
            }
        }
    }

    if (UCNF_OptionsMenu* OptionsMenu = CreateWidget<UCNF_OptionsMenu>(GetOwningPlayer(), OptionsMenuClass))
    {
        // 다른 던전 UI(카드, 팝업)보다 위에 오도록 높은 ZOrder로 추가. 닫기(ESC/Btn_Close)는
        // UCNF_PopupBaseUI/UCNF_OptionsMenu 자체가 처리하므로 여기선 띄우기만 하면 된다.
        OptionsMenu->AddToViewport(100);
        UE_LOG(LogCNF, Log, TEXT("[DungeonStatusBar] 설정(옵션) 메뉴 오픈"));
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonStatusBar] OnSettingsButtonClicked: OptionsMenu 위젯 생성 실패"));
    }
}

void UCNF_DungeonStatusBar::OnMasterDeckButtonClicked()
{
    // ⭐️ 마스터 덱 팝업 중복 생성 방지: 이미 뷰포트에 오픈된 팝업이 있다면 기존 팝업을 토글(닫기) 처리
    TArray<UUserWidget*> ActivePopups;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), ActivePopups, UCNF_CardListPopupUI::StaticClass(), false);
    for (UUserWidget* Widget : ActivePopups)
    {
        if (Widget && Widget->IsInViewport() && Widget->IsVisible())
        {
            if (UCNF_CardListPopupUI* ExistingPopup = Cast<UCNF_CardListPopupUI>(Widget))
            {
                UE_LOG(LogCNF, Log, TEXT("[DungeonStatusBar] 마스터 덱 팝업이 이미 오픈되어 있습니다 -> 기존 팝업 토글 닫기 처리 (중복 생성 차단)"));
                ExistingPopup->ClosePopup();
                return;
            }
        }
    }
    TSubclassOf<UCNF_CardListPopupUI> UseClass = CardListPopupClass;
    if (!UseClass)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonStatusBar] CardListPopupClass가 null입니다! 기본 C++ 클래스로 폴백합니다."));
        UseClass = UCNF_CardListPopupUI::StaticClass();
    }

    ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer());
    ACNF_CharacterBase* PlayerChar = PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
    UCNF_DeckComponent* DeckComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_DeckComponent>() : nullptr;
    UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance());

    TArray<FName> MasterIDs;
    UDataTable* CardDT = nullptr;

    if (DeckComp)
    {
        MasterIDs = DeckComp->MasterDeck;
        CardDT = DeckComp->CardDataTable;
    }
    else if (GI)
    {
        MasterIDs = GI->MasterDeckCardIDs;
    }

    if (MasterIDs.IsEmpty() && GI)
    {
        MasterIDs = GI->MasterDeckCardIDs;
    }

    if (!CardDT)
    {
        if (GI)
        {
            CardDT = GI->GetCardDataTable();
        }
        if (!CardDT)
        {
            CardDT = CardDataTable;
        }
    }

    if (UseClass)
    {
        if (UCNF_CardListPopupUI* Popup = CreateWidget<UCNF_CardListPopupUI>(GetOwningPlayer(), UseClass))
        {
            // 상단 상태바(ZOrder >= 100)가 어두운 팝업 배경 위로 선명하게 계속 보이도록 팝업 ZOrder를 50으로 설정
            Popup->AddToViewport(50);
            Popup->SetupCardListView(ECNF_CardListViewMode::MasterDeck, MasterIDs, CardDT);
            UE_LOG(LogCNF, Log, TEXT("[DungeonStatusBar] 마스터 덱 팝업 오픈 성공 (%d장)"), MasterIDs.Num());
        }
    }
}

void UCNF_DungeonStatusBar::HandleHealthAttributeChanged(const FOnAttributeChangeData& Data)
{
    CachedCurrentHealth = Data.NewValue;
    SetHealthText();
}

void UCNF_DungeonStatusBar::HandleMaxHealthAttributeChanged(const FOnAttributeChangeData& Data)
{
    CachedMaxHealth = Data.NewValue;
    SetHealthText();
}

void UCNF_DungeonStatusBar::SetHealthText()
{
    if (HealthText)
    {
        HealthText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"),
            FMath::RoundToInt(CachedCurrentHealth), FMath::RoundToInt(CachedMaxHealth))));
    }
}

void UCNF_DungeonStatusBar::OnLanguageRefreshed_Implementation()
{
    // FloorText는 번역되는 테마 이름을 포함한다. 값이 그대로면 RefreshGoldAndFloorText가
    // SetText를 건너뛰므로, 표시값 캐시를 무효화(-1)해 강제로 다시 그리게 한다.
    LastDisplayedStageIndex = -1;
    LastDisplayedFloorInStage = -1;
    RefreshGoldAndFloorText();
}

void UCNF_DungeonStatusBar::RefreshGoldAndFloorText()
{
    if (GoldText)
    {
        if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
        {
            if (GI->PlayerGold != LastDisplayedGold)
            {
                LastDisplayedGold = GI->PlayerGold;
                GoldText->SetText(FText::FromString(FString::Printf(TEXT("%d"), LastDisplayedGold)));
            }
        }
    }

    if (FloorText)
    {
        if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
        {
            if (ACNF_NodeManager* NodeManager = PC->GetNodeManager())
            {
                if (NodeManager->StageIndex != LastDisplayedStageIndex || NodeManager->FloorInStage != LastDisplayedFloorInStage)
                {
                    LastDisplayedStageIndex = NodeManager->StageIndex;
                    LastDisplayedFloorInStage = NodeManager->FloorInStage;

                    const int32 TotalBabelFloor = (LastDisplayedStageIndex - 1) * 10 + LastDisplayedFloorInStage;
                    const ECNF_TowerTheme Theme = FCNF_TowerThemeHelper::GetThemeForFloor(TotalBabelFloor);
                    const FString ThemeKR = FCNF_TowerThemeHelper::GetThemeNameKR(Theme);

                    FloorText->SetText(FText::FromString(FString::Printf(TEXT("%d - %d (%s)"),
                        LastDisplayedStageIndex, LastDisplayedFloorInStage, *ThemeKR)));
                }
            }
        }
    }

    if (MasterDeckCountText)
    {
        int32 MasterCount = 0;
        if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
        {
            MasterCount = GI->MasterDeckCardIDs.Num();
        }
        if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
        {
            if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
            {
				if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
				{
					if (DeckComp->MasterDeck.Num() > 0)
					{
						MasterCount = DeckComp->MasterDeck.Num();
					}
				}
            }
        }

        if (MasterCount != LastDisplayedMasterDeckCount)
        {
            LastDisplayedMasterDeckCount = MasterCount;
            MasterDeckCountText->SetText(FText::AsNumber(MasterCount));
        }
    }
}
