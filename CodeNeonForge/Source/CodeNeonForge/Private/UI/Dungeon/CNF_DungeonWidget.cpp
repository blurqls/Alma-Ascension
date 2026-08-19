// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Dungeon/CNF_DungeonWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Blueprint/DragDropOperation.h"
#include "Math/UnrealMathUtility.h"
#include "Character/CNF_PlayerController.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Core/CNF_BattleManager.h"
#include "UI/CNF_CardWidget.h"
#include "UI/Dungeon/CNF_CardDropZone.h"
#include "Engine/DataTable.h"
#include "Kismet/GameplayStatics.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Framework/Application/SlateApplication.h"
#include "UI/CNF_RelicPopup.h"
#include "UI/Lobby/CNF_OptionsMenu.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_NodeManager.h"
#include "UI/Dungeon/CNF_EnemyTooltipWidget.h"
#include "Components/Overlay.h"
#include "CodeNeonForge.h"

void UCNF_DungeonWidget::NativeConstruct()
{
    Super::NativeConstruct();

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeConstruct 시작"));

    // 1. 플레이어 폰의 DeckComponent를 찾아 이벤트 바인딩
    if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
    {
        if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
        {
            if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
            {
                // 카드를 뽑거나, 사용(버림)하거나, 소멸될 때마다 UI를 갱신하도록 연결합니다.
                // AddUniqueDynamic을 사용하여 위젯 재생성 시 중복 바인딩되는 것을 방지합니다.
                DeckComp->OnCardDrawn.AddUniqueDynamic(this, &UCNF_DungeonWidget::OnCardStateChanged);
                DeckComp->OnCardDiscarded.AddUniqueDynamic(this, &UCNF_DungeonWidget::OnCardStateChanged);
                DeckComp->OnCardExhausted.AddUniqueDynamic(this, &UCNF_DungeonWidget::OnCardStateChanged);

                UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeConstruct: DeckComponent 이벤트 바인딩 완료 (%s)"),
                    *PlayerChar->GetName());
            }
            else
            {
                UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] NativeConstruct: DeckComponent를 찾지 못함 (%s)"),
                    *PlayerChar->GetName());
            }

            // 마나(코스트) 변경 시 CostText를 갱신하도록 연결
            if (UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent())
            {
                ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetManaAttribute())
                    .AddUObject(this, &UCNF_DungeonWidget::HandleManaAttributeChanged);
                SetCostText(ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute()));

                // 체력/최대체력 변경 시 HealthText를 갱신하도록 연결
                ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetHealthAttribute())
                    .AddUObject(this, &UCNF_DungeonWidget::HandleHealthAttributeChanged);
                ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetMaxHealthAttribute())
                    .AddUObject(this, &UCNF_DungeonWidget::HandleMaxHealthAttributeChanged);
                CachedCurrentHealth = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
                CachedMaxHealth = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
                SetHealthText();
            }
            else
            {
                UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] NativeConstruct: AbilitySystemComponent를 찾지 못해 마나/체력 UI 바인딩 스킵 (%s)"),
                    *PlayerChar->GetName());
            }
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] NativeConstruct: PlayerController->GetPawn() 캐스트 실패"));
        }
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] NativeConstruct: GetOwningPlayer() 캐스트 실패 (ACNF_PlayerController 아님)"));
    }

    // 2. 턴 넘기기 버튼 클릭 이벤트 바인딩
    if (EndTurnButton)
    {
        EndTurnButton->OnClicked.AddUniqueDynamic(this, &UCNF_DungeonWidget::OnEndTurnButtonClicked);
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeConstruct: EndTurnButton 바인딩 완료"));
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] NativeConstruct: EndTurnButton이 null - BindWidget 실패 가능성"));
    }

    // 3. 카드 드롭 전용 구역 바인딩 (화면 전체가 아니라 이 구역에 드롭해야만 카드 사용 처리)
    if (CardDropZone)
    {
        CardDropZone->OnCardDroppedInZone.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleCardDroppedInZone);
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeConstruct: CardDropZone 바인딩 완료"));
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] NativeConstruct: CardDropZone이 null - BindWidget 실패 가능성"));
    }

    // 4. 설정(옵션) 버튼 바인딩
    if (Btn_Settings)
    {
        Btn_Settings->OnClicked.AddUniqueDynamic(this, &UCNF_DungeonWidget::OnSettingsButtonClicked);
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeConstruct: Btn_Settings 바인딩 완료"));
    }

    // 5. 적 정보 툴팁 위젯 생성
    // EnemyTooltipAnchor(WBP에 배치된 Overlay)가 있으면 그 자식으로, 없으면 뷰포트에 폴백
    if (EnemyTooltipWidgetClass)
    {
        EnemyTooltipWidget = CreateWidget<UCNF_EnemyTooltipWidget>(GetOwningPlayer(), EnemyTooltipWidgetClass);
        if (EnemyTooltipWidget)
        {
            if (EnemyTooltipAnchor)
            {
                EnemyTooltipAnchor->AddChild(EnemyTooltipWidget);
            }
            else
            {
                EnemyTooltipWidget->AddToViewport(50);
            }
            EnemyTooltipWidget->SetVisibility(ESlateVisibility::Collapsed);
        }
    }

    RefreshHandUI();
    RefreshGoldAndFloorText();

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeConstruct 완료"));
}


void UCNF_DungeonWidget::NativeDestruct()
{
    // 앵커 자식이면 부모 소멸 시 자동 정리됨. 폴백으로 뷰포트에 올라간 경우만 명시적 제거.
    if (EnemyTooltipWidget && !EnemyTooltipAnchor && EnemyTooltipWidget->IsInViewport())
    {
        EnemyTooltipWidget->RemoveFromParent();
    }
    if (CurrentHoverTarget.IsValid())
    {
        CurrentHoverTarget->SetEnemyHighlight(false);
    }
    CurrentHoverTarget = nullptr;
    EnemyTooltipWidget = nullptr;

    Super::NativeDestruct();
}

void UCNF_DungeonWidget::DrawCardFromDeck(FName InCardID, int32 InHandIndex, UDataTable* InCardDataTable, int32 InStaggerOrder)
{
    if (!CardWidgetClass || !CardHandCanvas)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] DrawCardFromDeck 스킵: CardWidgetClass=%s, CardHandCanvas=%s (CardID=%s, HandIndex=%d)"),
            CardWidgetClass ? TEXT("OK") : TEXT("null"),
            CardHandCanvas ? TEXT("OK") : TEXT("null"),
            *InCardID.ToString(), InHandIndex);
        return;
    }

    // UCNF_CardWidget으로 캐스팅하여 데이터 주입. GetWorld()가 아니라 GetOwningPlayer()로 생성해야
    // UpdateCardUI 내부의 GetOwningPlayerPawn()이 정상적으로 현재 플레이어를 찾아 설명 텍스트
    // (피해량/방어도 미리보기 수치 등)가 제대로 채워진다.
    UCNF_CardWidget* NewCard = CreateWidget<UCNF_CardWidget>(GetOwningPlayer(), CardWidgetClass);
    if (NewCard)
    {
        // UI 위젯에 실제 카드 데이터 바인딩
        NewCard->CardID = InCardID;
        NewCard->HandIndex = InHandIndex;

        // 카드 클릭 시 적 툴팁 닫기
        NewCard->OnCardWidgetClicked.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleCardClicked);

        // 드래그 시작/종료 이벤트 구독 (거리 기반 타겟팅 및 부채꼴 재배치 연동)
        NewCard->OnCardDragStarted.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleCardDragStarted);
        NewCard->OnCardDragEnded.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleCardDragEnded);

        // 호버 시작/종료 이벤트 구독 (주변 카드 밀어내기 재배치 연동)
        NewCard->OnCardHoverStarted.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleCardHoverStarted);
        NewCard->OnCardHoverEnded.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleCardHoverEnded);

        // 데이터 테이블을 넘겨주어 화면 상의 이름/코스트 텍스트를 즉시 갱신
        NewCard->UpdateCardUI(InCardDataTable);

        UPanelSlot* PanelSlot = CardHandCanvas->AddChild(NewCard);

        UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(PanelSlot);
        if (CanvasSlot)
        {
            CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f));
            CanvasSlot->SetAlignment(FVector2D(0.5f, 1.0f));
            CanvasSlot->SetPosition(FVector2D(0.0f, 0.0f));
            CanvasSlot->SetSize(FVector2D(150.0f, 220.0f));
            CanvasSlot->SetAutoSize(true);
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] DrawCardFromDeck: PanelSlot이 UCanvasPanelSlot이 아님 (CardID=%s)"),
                *InCardID.ToString());
        }

        // 패 더미 위치에서 목표 자리로 미끄러지듯 등장 (여러 장이면 InStaggerOrder만큼 순서대로 지연)
        NewCard->PlayDrawInAnimation(InStaggerOrder * CardDrawStaggerDelay);

        ActiveCardWidgets.Add(NewCard);

        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] DrawCardFromDeck 완료: CardID=%s, HandIndex=%d, 현재 카드 위젯 수=%d"),
            *InCardID.ToString(), InHandIndex, ActiveCardWidgets.Num());
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] DrawCardFromDeck: CreateWidget 실패 (CardID=%s, HandIndex=%d)"),
            *InCardID.ToString(), InHandIndex);
    }
}

void UCNF_DungeonWidget::RefreshHandUI()
{
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] RefreshHandUI 시작"));

    if (!CardHandCanvas)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] RefreshHandUI 스킵: CardHandCanvas가 null (BindWidget 실패 가능성)"));
        return;
    }

    ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer());
    ACNF_CharacterBase* PlayerChar = PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
    UCNF_DeckComponent* DeckComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_DeckComponent>() : nullptr;

    if (!PC)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] RefreshHandUI: GetOwningPlayer() 캐스트 실패 (ACNF_PlayerController 아님)"));
        return;
    }
    if (!PlayerChar)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] RefreshHandUI: PlayerController->GetPawn() 캐스트 실패"));
        return;
    }
    if (!DeckComp)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] RefreshHandUI: DeckComponent를 찾지 못함 (%s)"), *PlayerChar->GetName());
        return;
    }

    const TArray<FName>& NewHand = DeckComp->Hand;
    const int32 OldCount = ActiveCardWidgets.Num();
    const int32 NewCount = NewHand.Num();

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] RefreshHandUI: 기존 %d장 → 새 %d장"), OldCount, NewCount);

    // 1. 겹치는 슬롯(0 ~ min-1)은 위젯을 파괴/재생성하지 않고 그대로 재사용한다. 카드 내용만
    // 갱신하고 위치는 아래 UpdateCardLayout()이 매 프레임 부드럽게 옮겨준다. 이렇게 해야 카드
    // 한 장을 사용했을 때 손패 전체가 다시 "등장" 애니메이션을 타지 않고, 뒤쪽 카드들이 한 칸씩
    // 자연스럽게 당겨오는 것처럼 보인다.
    const int32 ReuseCount = FMath::Min(OldCount, NewCount);
    for (int32 i = 0; i < ReuseCount; ++i)
    {
        UCNF_CardWidget* CardWidget = ActiveCardWidgets[i];
        if (!CardWidget)
        {
            continue;
        }

        CardWidget->CardID = NewHand[i];
        CardWidget->HandIndex = i;
        CardWidget->UpdateCardUI(DeckComp->CardDataTable);

        // 이 슬롯이 드래그로 숨겨져 있던 위젯을 재사용하는 경우를 대비해 숨김/투명 상태를 초기화한다.
        CardWidget->ResetDragVisualState();
    }

    // 2. 손패가 늘었으면(카드를 새로 뽑음) 늘어난 만큼만 새로 생성해 순서대로 슬라이드-인시킨다.
    for (int32 i = OldCount; i < NewCount; ++i)
    {
        DrawCardFromDeck(NewHand[i], i, DeckComp->CardDataTable, i - OldCount);
    }

    // 3. 손패가 줄었으면(카드 사용/버림) 남는 뒤쪽 위젯들만 제거한다.
    for (int32 i = OldCount - 1; i >= NewCount; --i)
    {
        if (ActiveCardWidgets.IsValidIndex(i))
        {
            if (UCNF_CardWidget* Extra = ActiveCardWidgets[i])
            {
                Extra->RemoveFromParent();
            }
            ActiveCardWidgets.RemoveAt(i);
        }
    }

    // 덱 잔여 장수 / 다음 셔플 시 덱으로 돌아올 장수 텍스트 갱신
    if (DeckCountText)
    {
        DeckCountText->SetText(FText::FromString(FString::Printf(TEXT("%d"), DeckComp->Deck.Num())));
    }
    if (DeckReturnCountText)
    {
        DeckReturnCountText->SetText(FText::FromString(FString::Printf(TEXT("%d"), DeckComp->DiscardPile.Num())));
    }

    // 4. 부채꼴 정렬 갱신 (각 카드가 새 목표 위치로 부드럽게 이동을 시작)
    UpdateCardLayout();

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] RefreshHandUI 완료: 카드 위젯 %d개"), ActiveCardWidgets.Num());
}

void UCNF_DungeonWidget::UpdateCardLayout()
{
    if (!CardHandCanvas)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] UpdateCardLayout 스킵: CardHandCanvas가 null"));
        return;
    }

    // 드래그 중이라 숨겨진(Collapsed) 카드는 부채꼴 배치 계산에서 제외한다. 이렇게 하면 카드를
    // 드래그로 들어올렸을 때 나머지 카드들이 자동으로 그 빈자리를 메우며 서로 모이는 것처럼
    // 보이고, 드래그가 취소/거절되어 다시 보이면 다시 자리를 벌리며 받아들이는 것처럼 보인다.
    TArray<UCNF_CardWidget*> VisibleCards;
    VisibleCards.Reserve(ActiveCardWidgets.Num());
    for (const TObjectPtr<UCNF_CardWidget>& CardWidget : ActiveCardWidgets)
    {
        if (CardWidget && CardWidget->GetVisibility() != ESlateVisibility::Collapsed)
        {
            VisibleCards.Add(CardWidget);
        }
    }

    const int32 TotalCards = VisibleCards.Num();
    if (TotalCards == 0)
    {
        UE_LOG(LogCNF, Verbose, TEXT("[DungeonWidget] UpdateCardLayout: 표시할 카드가 0장이라 배치 스킵"));
        return;
    }

    UE_LOG(LogCNF, Verbose, TEXT("[DungeonWidget] UpdateCardLayout: %d장 부채꼴 배치 갱신"), TotalCards);

    // 중앙 인덱스 계산 (5장일 경우 2.0)
    const float CenterIndex = (TotalCards - 1) / 2.0f;

    // 현재 호버 중인 카드가 있으면 그 인덱스를 찾아둔다. 다른 카드들은 이 인덱스에서 멀어지는
    // 방향으로 살짝 밀려나 "자리를 비켜주는" 것처럼 보이고, 호버 중인 카드 본인은 부채꼴상
    // 위치는 그대로 두고(CardVisualRoot의 자체 확대/들어올림만으로 강조) 밀어내지 않는다.
    const int32 HoveredIndex = (CurrentHoveredCard) ? VisibleCards.IndexOfByKey(CurrentHoveredCard.Get()) : INDEX_NONE;

    for (int32 i = 0; i < TotalCards; ++i)
    {
        UCNF_CardWidget* CardWidget = VisibleCards[i];

        // 중앙을 기준으로 한 상대적 위치 (-2, -1, 0, 1, 2)
        const float Offset = i - CenterIndex;

        // X 위치: 오프셋 * 간격
        float TargetX = Offset * CardSpacing;

        // Y 위치: Offset의 제곱에 비례하여 아래로 내려감 (부채꼴의 곡선 형태)
        const float TargetY = FMath::Abs(Offset) * FMath::Abs(Offset) * CurveStrength;

        // 회전 각도
        const float TargetAngle = Offset * RotationStrength;

        // 호버 중인 카드의 주변 카드를 밀어낸다. 바로 옆 칸이 가장 크게 밀리고, 멀어질수록
        // 거리에 반비례해 약해진다 (즉시 옆 카드 1칸: 100%, 2칸: 50%, 3칸: 33%...).
        if (HoveredIndex != INDEX_NONE && i != HoveredIndex)
        {
            const int32 DistanceFromHovered = i - HoveredIndex;
            const float PushDirection = FMath::Sign((float)DistanceFromHovered);
            TargetX += PushDirection * (HoverNeighborPushDistance / FMath::Abs((float)DistanceFromHovered));
        }

        // 목표만 갱신 - 실제 이동은 카드 위젯의 NativeTick 보간이 매 프레임 처리한다.
        CardWidget->SetLayoutTarget(FVector2D(TargetX, TargetY), TargetAngle);
    }
}

void UCNF_DungeonWidget::HandleCardDroppedInZone(UCNF_CardWidget* DroppedCard)
{
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDroppedInZone 시작"));

    // CardDropZone 이 카드 위젯이라는 것까진 확인해서 넘겨주지만, 우리 손패(CardHandCanvas)에서
    // 나온 카드가 맞는지는 여기서 한 번 더 검증한다.
    if (!DroppedCard || !CardHandCanvas || !CardHandCanvas->HasChild(DroppedCard))
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] HandleCardDroppedInZone: 카드 위젯이 아니거나 CardHandCanvas의 자식이 아님 - 무시"));
        return;
    }

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDroppedInZone: 카드 드롭 확인 (HandIndex=%d)"), DroppedCard->HandIndex);

    // 1. 플레이어 컨트롤러를 통해 서버에 카드 사용 요청
    if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
    {
        // 드래그 중 거리 기반 타겟팅으로 잡은 적 우선 사용.
        // 범위 안에 적이 없었으면 생존 적 중 체력 최저 적으로 자동 폴백.
        ACNF_CharacterBase* TargetChar = CurrentDragTarget;
        if (!TargetChar)
        {
            if (ACNF_BattleManager* BM = Cast<ACNF_BattleManager>(
                UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_BattleManager::StaticClass())))
            {
                TargetChar = BM->GetDefaultEnemyTarget();
            }
        }

        // 손패 인덱스를 넘겨 실제 Ability 실행 요청
        PC->Server_PlayCardAbility(DroppedCard->HandIndex, TargetChar);
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDroppedInZone: Server_PlayCardAbility 요청 전송 (HandIndex=%d, Target=%s)"),
            DroppedCard->HandIndex, TargetChar ? *TargetChar->GetName() : TEXT("None"));
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] HandleCardDroppedInZone: GetOwningPlayer() 캐스트 실패 - 서버 요청 불가"));
    }

    // 드롭 완료 → 하이라이트 해제 및 드래그 상태 초기화
    HandleCardDragEnded();

    // 2. 카드는 여기서 바로 제거하지 않습니다. 사용 가능 여부(마나, 턴, 타겟 등)는 서버
    // (Server_PlayCardAbility_Validate)가 최종 판단하며, 실제로 카드가 소모됐을 때만
    // Deck->OnCardPlayed → OnCardDiscarded/OnCardExhausted → RefreshHandUI 흐름으로 손패에서 사라집니다. 
    
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDroppedInZone 완료: 서버에 요청 전송"));
}

void UCNF_DungeonWidget::OnCardStateChanged(FName CardID)
{
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] OnCardStateChanged: CardID=%s → RefreshHandUI 호출"), *CardID.ToString());
    RefreshHandUI();
}

void UCNF_DungeonWidget::HandleManaAttributeChanged(const FOnAttributeChangeData& Data)
{
    SetCostText(Data.NewValue);
}

void UCNF_DungeonWidget::SetCostText(float ManaValue)
{
    if (CostText)
    {
        CostText->SetText(FText::FromString(FString::Printf(TEXT("%d"), FMath::RoundToInt(ManaValue))));
    }
}

void UCNF_DungeonWidget::HandleHealthAttributeChanged(const FOnAttributeChangeData& Data)
{
    CachedCurrentHealth = Data.NewValue;
    SetHealthText();
}

void UCNF_DungeonWidget::HandleMaxHealthAttributeChanged(const FOnAttributeChangeData& Data)
{
    CachedMaxHealth = Data.NewValue;
    SetHealthText();
}

void UCNF_DungeonWidget::SetHealthText()
{
    if (HealthText)
    {
        HealthText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"),
            FMath::RoundToInt(CachedCurrentHealth), FMath::RoundToInt(CachedMaxHealth))));
    }
}

void UCNF_DungeonWidget::OnEndTurnButtonClicked()
{
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] OnEndTurnButtonClicked: 턴 종료 버튼 클릭"));

    // 턴 종료 시 적 툴팁을 닫는다
    if (CurrentHoverTarget.IsValid())
    {
        CurrentHoverTarget->SetEnemyHighlight(false);
        CurrentHoverTarget = nullptr;
    }
    if (EnemyTooltipWidget)
    {
        EnemyTooltipWidget->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
    {
        // 서버에 턴 종료 요청 (유효성 검사는 Server_EndPlayerTurn_Validate에서 처리됨)
        PC->Server_EndPlayerTurn();
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] OnEndTurnButtonClicked: Server_EndPlayerTurn 요청 전송"));
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] OnEndTurnButtonClicked: GetOwningPlayer() 캐스트 실패 - 턴 종료 요청 불가"));
    }
}

void UCNF_DungeonWidget::HandleBattleFinished(bool bIsPlayerVictory, FCNF_BattleReward RewardData)
{
    // 보상 처리는 WBP_CombatRewardScreen(DungeonHUD)에서 통합 처리되므로 중복 팝업을 띄우지 않습니다.
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleBattleFinished 수신 (Victory=%s, RelicReward=%s) ➔ CombatRewardScreen으로 일원화"),
        bIsPlayerVictory ? TEXT("True") : TEXT("False"),
        RewardData.bHasRelicReward ? *RewardData.RelicReward.RelicID.ToString() : TEXT("None"));
}

void UCNF_DungeonWidget::OnRelicPopupConfirmed()
{
    if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
    {
        PC->Server_ConfirmRelicPopup();
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 릴릭 팝업 확인 → Server_ConfirmRelicPopup 전송"));
    }
}

void UCNF_DungeonWidget::OnSettingsButtonClicked()
{
    if (!OptionsMenuClass)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] OnSettingsButtonClicked: OptionsMenuClass 미설정 - 에디터에서 WBP_OptionsMenu 지정 필요"));
        return;
    }

    if (UCNF_OptionsMenu* OptionsMenu = CreateWidget<UCNF_OptionsMenu>(GetOwningPlayer(), OptionsMenuClass))
    {
        // 다른 던전 UI(카드, 팝업)보다 위에 오도록 높은 ZOrder로 추가. 닫기(ESC/Btn_Close)는
        // UCNF_PopupBaseUI/UCNF_OptionsMenu 자체가 처리하므로 여기선 띄우기만 하면 된다.
        OptionsMenu->AddToViewport(100);
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 설정(옵션) 메뉴 오픈"));
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] OnSettingsButtonClicked: OptionsMenu 위젯 생성 실패"));
    }
}

void UCNF_DungeonWidget::RefreshGoldAndFloorText()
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

void UCNF_DungeonWidget::HandleCardDragStarted(UCNF_CardWidget* DraggedCard)
{
    bIsCardDragging = true;
    CurrentDragTarget = nullptr;

    // 드래그 중에는 클릭 툴팁을 닫는다
    if (CurrentHoverTarget.IsValid())
    {
        CurrentHoverTarget->SetEnemyHighlight(false);
        CurrentHoverTarget = nullptr;
    }
    if (EnemyTooltipWidget)
    {
        EnemyTooltipWidget->SetVisibility(ESlateVisibility::Collapsed);
    }

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDragStarted: 거리 기반 타겟팅 시작"));

    // 드래그로 카드 한 장이 숨겨졌으므로, 남은 카드들이 빈자리를 메우며 모이도록 부채꼴을 재계산한다.
    UpdateCardLayout();
}

void UCNF_DungeonWidget::HandleCardDragEnded()
{
    bIsCardDragging = false;

    if (CurrentDragTarget)
    {
        CurrentDragTarget->SetEnemyHighlight(false);
        CurrentDragTarget = nullptr;
    }

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDragEnded: 하이라이트 해제"));

    // 드래그가 끝났으므로(취소/거절로 복귀했든, 드롭되어 여전히 숨겨져 있든) 부채꼴을 다시 갱신한다.
    UpdateCardLayout();
}

void UCNF_DungeonWidget::HandleCardClicked(UCNF_CardWidget* ClickedCard)
{
    // 카드를 클릭하면 적 툴팁을 닫는다
    if (CurrentHoverTarget.IsValid())
    {
        CurrentHoverTarget->SetEnemyHighlight(false);
        CurrentHoverTarget = nullptr;
    }
    if (EnemyTooltipWidget)
    {
        EnemyTooltipWidget->SetVisibility(ESlateVisibility::Collapsed);
    }
}

void UCNF_DungeonWidget::HandleCardHoverStarted(UCNF_CardWidget* HoveredCard)
{
    CurrentHoveredCard = HoveredCard;
    UE_LOG(LogCNF, Verbose, TEXT("[DungeonWidget] HandleCardHoverStarted: 주변 카드 밀어내기 시작"));

    // 주변 카드가 자리를 비켜주도록 부채꼴을 재계산한다.
    UpdateCardLayout();
}

void UCNF_DungeonWidget::HandleCardHoverEnded(UCNF_CardWidget* HoveredCard)
{
    // 이미 다른 카드로 호버가 넘어간 뒤 도착한 낡은 종료 이벤트라면 무시한다(이번 호버 상태를 덮어쓰지 않도록).
    if (CurrentHoveredCard != HoveredCard)
    {
        return;
    }

    CurrentHoveredCard = nullptr;
    UE_LOG(LogCNF, Verbose, TEXT("[DungeonWidget] HandleCardHoverEnded: 주변 카드 제자리로 복귀"));

    // 주변 카드가 제자리로 돌아오도록 부채꼴을 재계산한다.
    UpdateCardLayout();
}

void UCNF_DungeonWidget::NativeTick(const FGeometry& AllottedGeometry, float InDeltaTime)
{
    Super::NativeTick(AllottedGeometry, InDeltaTime);

    // 골드/현재 층수는 전투 중이 아닐 때(보상/상점/이벤트 노드 등)도 바뀔 수 있으므로 매 프레임 확인한다.
    // 내부적으로 값이 실제로 바뀌었을 때만 SetText 하므로 매 프레임 호출해도 비용이 크지 않다.
    RefreshGoldAndFloorText();

    if (!CachedBattleManager.IsValid())
    {
        if (ACNF_BattleManager* BM = Cast<ACNF_BattleManager>(
            UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_BattleManager::StaticClass())))
        {
            CachedBattleManager = BM;
            BM->OnBattleFinished.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleBattleFinished);
        }
    }

    // 툴팁이 열려 있는 적의 HP/의도를 매 프레임 갱신 (전투 중 변하므로)
    if (CurrentHoverTarget.IsValid() && EnemyTooltipWidget &&
        EnemyTooltipWidget->GetVisibility() != ESlateVisibility::Collapsed)
    {
        EnemyTooltipWidget->InitializeFromEnemy(CurrentHoverTarget.Get());
    }

    if (!bIsCardDragging) return;

    ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer());
    if (!PC) return;

    ACNF_BattleManager* BM = CachedBattleManager.Get();
    if (!BM) return;

    // OS 커서 좌표(Slate 절대) → 뷰포트 픽셀 좌표로 변환
    FVector2D AbsCursorPos = FSlateApplication::Get().GetCursorPos();
    FVector2D CursorScreenPos, Dummy;
    USlateBlueprintLibrary::AbsoluteToViewport(GetWorld(), AbsCursorPos, CursorScreenPos, Dummy);

    // 모든 적을 순회하며 화면상 거리가 가장 가까운 적을 타겟으로 선택
    ACNF_CharacterBase* NewTarget = nullptr;
    float MinDistSq = TargetingRadius * TargetingRadius;

    for (TObjectPtr<ACNF_CharacterBase>& Combatant : BM->Combatants)
    {
        ACNF_CharacterBase* Char = Combatant.Get();
        if (!Char || Char->GetTeamID() == 0 || !Char->IsAlive()) continue;

        FVector2D EnemyScreenPos;
        if (!PC->ProjectWorldLocationToScreen(Char->GetActorLocation(), EnemyScreenPos, true)) continue;

        const float DistSq = FVector2D::DistSquared(CursorScreenPos, EnemyScreenPos);
        if (DistSq < MinDistSq)
        {
            MinDistSq = DistSq;
            NewTarget = Char;
        }
    }

    // 타겟이 바뀔 때만 하이라이트 갱신
    if (NewTarget != CurrentDragTarget)
    {
        if (CurrentDragTarget)
        {
            CurrentDragTarget->SetEnemyHighlight(false);
        }
        CurrentDragTarget = NewTarget;
        if (CurrentDragTarget)
        {
            CurrentDragTarget->SetEnemyHighlight(true);
        }
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 드래그 타겟 변경: %s"),
            CurrentDragTarget ? *CurrentDragTarget->GetName() : TEXT("없음"));
    }
}

FReply UCNF_DungeonWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    // 드래그 중에는 클릭 툴팁 로직을 건너뜀
    if (bIsCardDragging)
    {
        return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
    }

    ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer());
    ACNF_BattleManager* BM = CachedBattleManager.Get();
    if (!PC || !BM)
    {
        return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
    }

    // OS 커서 좌표 → 뷰포트 픽셀 좌표
    FVector2D AbsCursorPos = FSlateApplication::Get().GetCursorPos();
    FVector2D CursorScreenPos, Dummy;
    USlateBlueprintLibrary::AbsoluteToViewport(GetWorld(), AbsCursorPos, CursorScreenPos, Dummy);

    // 클릭 지점에서 가장 가까운 적을 탐색 (TargetingRadius 픽셀 이내)
    ACNF_CharacterBase* ClickedEnemy = nullptr;
    float MinDistSq = TargetingRadius * TargetingRadius;

    for (TObjectPtr<ACNF_CharacterBase>& Combatant : BM->Combatants)
    {
        ACNF_CharacterBase* Char = Combatant.Get();
        if (!Char || Char->GetTeamID() == 0 || !Char->IsAlive()) continue;

        FVector2D EnemyScreenPos;
        if (!PC->ProjectWorldLocationToScreen(Char->GetActorLocation(), EnemyScreenPos, true)) continue;

        const float DistSq = FVector2D::DistSquared(CursorScreenPos, EnemyScreenPos);
        if (DistSq < MinDistSq)
        {
            MinDistSq = DistSq;
            ClickedEnemy = Char;
        }
    }

    if (ClickedEnemy)
    {
        // 같은 적을 다시 클릭하면 토글(닫기)
        if (CurrentHoverTarget.Get() == ClickedEnemy)
        {
            ClickedEnemy->SetEnemyHighlight(false);
            CurrentHoverTarget = nullptr;
            if (EnemyTooltipWidget)
            {
                EnemyTooltipWidget->SetVisibility(ESlateVisibility::Collapsed);
            }
        }
        else
        {
            // 이전 타겟 하이라이트 해제
            if (CurrentHoverTarget.IsValid())
            {
                CurrentHoverTarget->SetEnemyHighlight(false);
            }

            CurrentHoverTarget = ClickedEnemy;
            ClickedEnemy->SetEnemyHighlight(true);

            if (EnemyTooltipWidget)
            {
                EnemyTooltipWidget->InitializeFromEnemy(ClickedEnemy);
                EnemyTooltipWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            }
        }
        return FReply::Handled();
    }

    // 빈 곳 클릭 → 툴팁 닫기
    if (CurrentHoverTarget.IsValid())
    {
        CurrentHoverTarget->SetEnemyHighlight(false);
        CurrentHoverTarget = nullptr;
        if (EnemyTooltipWidget)
        {
            EnemyTooltipWidget->SetVisibility(ESlateVisibility::Collapsed);
        }
    }

    return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
