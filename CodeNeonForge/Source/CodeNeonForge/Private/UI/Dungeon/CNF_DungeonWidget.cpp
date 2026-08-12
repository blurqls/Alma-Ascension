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
        // TODO:: 몬스터를 직접 클릭해서 타겟을 바꾸는 기능은 아직 없음(3D 월드 클릭 처리 별도 작업 필요).
        // 그때까진 생존한 적 중 체력이 가장 낮은 하나를 기본 타겟으로 자동 지정한다
        // (적이 1마리뿐이면 자연스럽게 그 몹이 지정됨). 논타겟 카드는 GAS 어빌리티 쪽에서
        // TargetChar 를 그냥 안 쓰므로 여기서 항상 채워 넘겨도 무방하다.
        ACNF_CharacterBase* TargetChar = nullptr;
        if (ACNF_BattleManager* BM = Cast<ACNF_BattleManager>(
            UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_BattleManager::StaticClass())))
        {
            TargetChar = BM->GetDefaultEnemyTarget();
        }

        // 손패 인덱스를 넘겨 실제 Ability 실행 요청
        PC->Server_PlayCardAbility(DroppedCard->HandIndex, TargetChar);
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDroppedInZone: Server_PlayCardAbility 요청 전송 (HandIndex=%d)"),
            DroppedCard->HandIndex);
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] HandleCardDroppedInZone: GetOwningPlayer() 캐스트 실패 - 서버 요청 불가"));
    }

    // 2. 사용한 카드를 캔버스(핸드)에서 제거
    DroppedCard->RemoveFromParent();

    // ※ 주의: 실제 게임 로직에 따라 드롭 즉시 DrawCard()를 호출할지, 서버의 응답/턴 시스템에 맡길지 결정해야 합니다.
    // 덱 빌딩 장르 특성상, 카드를 사용했다고 무조건 새로 한 장을 즉시 뽑지는 않으므로 여기선 제외했습니다.

    // 3. 남은 카드를 다시 부채꼴 모양으로 재배치
    UpdateCardLayout();

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDroppedInZone 완료"));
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
