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
            }
            else
            {
                UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] NativeConstruct: AbilitySystemComponent를 찾지 못해 마나 UI 바인딩 스킵 (%s)"),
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

    RefreshHandUI();

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeConstruct 완료"));
}


void UCNF_DungeonWidget::DrawCardFromDeck(FName InCardID, int32 InHandIndex,UDataTable* InCardDataTable)
{
    if (!CardWidgetClass || !CardHandCanvas)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] DrawCardFromDeck 스킵: CardWidgetClass=%s, CardHandCanvas=%s (CardID=%s, HandIndex=%d)"),
            CardWidgetClass ? TEXT("OK") : TEXT("null"),
            CardHandCanvas ? TEXT("OK") : TEXT("null"),
            *InCardID.ToString(), InHandIndex);
        return;
    }

    // UCNF_CardWidget으로 캐스팅하여 데이터 주입
    UCNF_CardWidget* NewCard = CreateWidget<UCNF_CardWidget>(GetWorld(), CardWidgetClass);
    if (NewCard)
    {
        // UI 위젯에 실제 카드 데이터 바인딩
        NewCard->CardID = InCardID;
        NewCard->HandIndex = InHandIndex;

        // 드래그 시작/종료 이벤트 구독 (거리 기반 타겟팅 연동)
        NewCard->OnCardDragStarted.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleCardDragStarted);
        NewCard->OnCardDragEnded.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleCardDragEnded);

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

        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] DrawCardFromDeck 완료: CardID=%s, HandIndex=%d, 현재 카드 위젯 수=%d"),
            *InCardID.ToString(), InHandIndex, CardHandCanvas->GetChildrenCount());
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

    // 1. 캔버스에 남아있는 기존 카드 위젯들을 모두 지웁니다 (중복 방지)
    CardHandCanvas->ClearChildren();

    // 2. 현재 덱 컴포넌트의 손패(Hand)를 읽어와 카드를 다시 그립니다.
    if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
    {
        if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
        {
            if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
            {
                UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] RefreshHandUI: Hand %d장 재생성 시작"), DeckComp->Hand.Num());

                // 손패 개수만큼 카드 재생성
                for (int32 i = 0; i < DeckComp->Hand.Num(); ++i)
                {
                    DrawCardFromDeck(DeckComp->Hand[i], i, DeckComp->CardDataTable);
                }

                // 덱/묘지 잔여 장수 텍스트 갱신
                if (DeckCountText)
                {
                    DeckCountText->SetText(FText::FromString(FString::Printf(TEXT("남은 덱수 : %d"), DeckComp->Deck.Num())));
                }
                if (DiscardCountText)
                {
                    DiscardCountText->SetText(FText::FromString(FString::Printf(TEXT("현재 묘지 수 : %d"), DeckComp->DiscardPile.Num())));
                }
            }
            else
            {
                UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] RefreshHandUI: DeckComponent를 찾지 못함 (%s)"),
                    *PlayerChar->GetName());
            }
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] RefreshHandUI: PlayerController->GetPawn() 캐스트 실패"));
        }
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] RefreshHandUI: GetOwningPlayer() 캐스트 실패 (ACNF_PlayerController 아님)"));
    }

    // 3. 부채꼴 정렬 갱신
    UpdateCardLayout();

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] RefreshHandUI 완료: 카드 위젯 %d개"), CardHandCanvas->GetChildrenCount());
}

void UCNF_DungeonWidget::UpdateCardLayout()
{
    if (!CardHandCanvas)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] UpdateCardLayout 스킵: CardHandCanvas가 null"));
        return;
    }

    int32 TotalCards = CardHandCanvas->GetChildrenCount();
    if (TotalCards == 0)
    {
        UE_LOG(LogCNF, Verbose, TEXT("[DungeonWidget] UpdateCardLayout: 카드가 0장이라 배치 스킵"));
        return;
    }

    UE_LOG(LogCNF, Verbose, TEXT("[DungeonWidget] UpdateCardLayout: %d장 부채꼴 배치 갱신"), TotalCards);

    // 중앙 인덱스 계산 (5장일 경우 2.0)
    float CenterIndex = (TotalCards - 1) / 2.0f;

    for (int32 i = 0; i < TotalCards; ++i)
    {
        UWidget* CardWidget = CardHandCanvas->GetChildAt(i);
        if (!CardWidget) continue;

        // 중앙을 기준으로 한 상대적 위치 (-2, -1, 0, 1, 2)
        float Offset = i - CenterIndex;

        // X 위치: 오프셋 * 간격
        float TargetX = Offset * CardSpacing;
        
        // Y 위치: Offset의 제곱에 비례하여 아래로 내려감 (부채꼴의 곡선 형태)
        float TargetY = FMath::Abs(Offset) * FMath::Abs(Offset) * CurveStrength; 
        
        // 회전 각도
        float TargetAngle = Offset * RotationStrength;

        // 트랜스폼 적용
        CardWidget->SetRenderTranslation(FVector2D(TargetX, TargetY));
        CardWidget->SetRenderTransformAngle(TargetAngle);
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
        CostText->SetText(FText::FromString(FString::Printf(TEXT("남은 코스트 : %d"), FMath::RoundToInt(ManaValue))));
    }
}

void UCNF_DungeonWidget::OnEndTurnButtonClicked()
{
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] OnEndTurnButtonClicked: 턴 종료 버튼 클릭"));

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
    if (!bIsPlayerVictory || !RewardData.bHasRelicReward) return;
    if (!RelicPopupClass)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] HandleBattleFinished: RelicPopupClass 미설정 - 에디터에서 WBP_RelicPopup 지정 필요"));
        return;
    }

    UCNF_RelicPopup* Popup = CreateWidget<UCNF_RelicPopup>(this, RelicPopupClass);
    if (!Popup) return;

    Popup->AddToViewport();
    Popup->ShowRelic(RewardData.RelicReward.RelicID);

    // 확인 버튼 클릭 시 서버에 노드 진행 재개 요청
    Popup->OnRelicPopupConfirmed.AddUniqueDynamic(this, &UCNF_DungeonWidget::OnRelicPopupConfirmed);

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 릴릭 팝업 표시: %s"), *RewardData.RelicReward.RelicID.ToString());
}

void UCNF_DungeonWidget::OnRelicPopupConfirmed()
{
    if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
    {
        PC->Server_ConfirmRelicPopup();
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 릴릭 팝업 확인 → Server_ConfirmRelicPopup 전송"));
    }
}

void UCNF_DungeonWidget::HandleCardDragStarted(UCNF_CardWidget* DraggedCard)
{
    bIsCardDragging = true;
    CurrentDragTarget = nullptr;
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDragStarted: 거리 기반 타겟팅 시작"));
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
}

void UCNF_DungeonWidget::NativeTick(const FGeometry& AllottedGeometry, float InDeltaTime)
{
    Super::NativeTick(AllottedGeometry, InDeltaTime);

    ACNF_BattleManager* BM = Cast<ACNF_BattleManager>(
        UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_BattleManager::StaticClass()));

    // NativeConstruct 시점엔 BM이 없을 수 있으므로 여기서 지연 구독
    if (BM)
    {
        BM->OnBattleFinished.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleBattleFinished);
    }

    if (!bIsCardDragging) return;

    ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer());
    if (!PC) return;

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
