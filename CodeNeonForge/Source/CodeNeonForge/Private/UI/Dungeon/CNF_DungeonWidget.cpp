// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Dungeon/CNF_DungeonWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Button.h"
#include "Blueprint/DragDropOperation.h"
#include "Math/UnrealMathUtility.h"
#include "Character/CNF_PlayerController.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "UI/CNF_CardWidget.h"
#include "Engine/DataTable.h"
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

bool UCNF_DungeonWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
    Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeOnDrop 시작"));

    if (InOperation)
    {
        // 1. 드래그 중인 페이로드를 데이터를 가진 커스텀 카드 위젯으로 캐스팅
        UCNF_CardWidget* DroppedCard = Cast<UCNF_CardWidget>(InOperation->Payload);

        if (DroppedCard && CardHandCanvas->HasChild(DroppedCard))
        {
            UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeOnDrop: 카드 드롭 확인 (HandIndex=%d)"), DroppedCard->HandIndex);

            // 2. 플레이어 컨트롤러를 통해 서버에 카드 사용 요청
            if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
            {
                // 타겟을 지정하는 카드일 경우, 마우스 위치 기반의 Trace 등으로 몬스터(TargetChar)를 찾아야 합니다.
                // 논타겟 카드라면 nullptr로 넘깁니다.
                ACNF_CharacterBase* TargetChar = nullptr;

                // 손패 인덱스를 넘겨 실제 Ability 실행 요청
                PC->Server_PlayCardAbility(DroppedCard->HandIndex, TargetChar);
                UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeOnDrop: Server_PlayCardAbility 요청 전송 (HandIndex=%d)"),
                    DroppedCard->HandIndex);
            }
            else
            {
                UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] NativeOnDrop: GetOwningPlayer() 캐스트 실패 - 서버 요청 불가"));
            }

            // 3. 사용한 카드를 캔버스(핸드)에서 제거
            DroppedCard->RemoveFromParent();

            // ※ 주의: 실제 게임 로직에 따라 드롭 즉시 DrawCard()를 호출할지, 서버의 응답/턴 시스템에 맡길지 결정해야 합니다.
            // 덱 빌딩 장르 특성상, 카드를 사용했다고 무조건 새로 한 장을 즉시 뽑지는 않으므로 여기선 제외했습니다.

            // 4. 남은 카드를 다시 부채꼴 모양으로 재배치
            UpdateCardLayout();

            UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeOnDrop 완료: 드롭 성공"));
            return true; // 드롭 성공
        }

        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] NativeOnDrop: Payload가 카드 위젯이 아니거나 CardHandCanvas의 자식이 아님"));
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] NativeOnDrop: InOperation이 null"));
    }

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeOnDrop 완료: 드롭 실패"));
    return false; // 드롭 실패
}

void UCNF_DungeonWidget::OnCardStateChanged(FName CardID)
{
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] OnCardStateChanged: CardID=%s → RefreshHandUI 호출"), *CardID.ToString());
    RefreshHandUI();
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
