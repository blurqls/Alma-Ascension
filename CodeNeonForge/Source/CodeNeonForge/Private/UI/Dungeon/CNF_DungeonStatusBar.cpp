// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_DungeonStatusBar.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Character/CNF_PlayerController.h"
#include "Character/CNF_CharacterBase.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_NodeManager.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "UI/Lobby/CNF_OptionsMenu.h"
#include "CodeNeonForge.h"

void UCNF_DungeonStatusBar::NativeConstruct()
{
    Super::NativeConstruct();

    UE_LOG(LogCNF, Log, TEXT("[DungeonStatusBar] NativeConstruct 시작"));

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

    // 체력/최대체력 변경 시 HealthText를 갱신하도록 연결
    if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
    {
        if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
        {
            if (UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent())
            {
                ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetHealthAttribute())
                    .AddUObject(this, &UCNF_DungeonStatusBar::HandleHealthAttributeChanged);
                ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetMaxHealthAttribute())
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

    UE_LOG(LogCNF, Log, TEXT("[DungeonStatusBar] NativeConstruct 완료"));
}

void UCNF_DungeonStatusBar::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // 골드/현재 층수는 전투 중이 아닐 때(보상/상점/이벤트 노드 등)도 바뀔 수 있으므로 매 프레임 확인한다.
    // 내부적으로 값이 실제로 바뀌었을 때만 SetText 하므로 매 프레임 호출해도 비용이 크지 않다.
    RefreshGoldAndFloorText();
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
                    FloorText->SetText(FText::FromString(FString::Printf(TEXT("%d - %d"),
                        LastDisplayedStageIndex, LastDisplayedFloorInStage)));
                }
            }
        }
    }
}
