// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Dungeon/CNF_DungeonWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/DragDropOperation.h"
#include "Math/UnrealMathUtility.h"
#include "Character/CNF_PlayerController.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "UI/CNF_CardWidget.h"
#include "Engine/DataTable.h"

void UCNF_DungeonWidget::NativeConstruct()
{
    Super::NativeConstruct();
    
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
            }
        }
    }
    
    RefreshHandUI();
}


void UCNF_DungeonWidget::DrawCardFromDeck(FName InCardID, int32 InHandIndex,UDataTable* InCardDataTable)
{
    if (!CardWidgetClass || !CardHandCanvas) return;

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
    }
}

void UCNF_DungeonWidget::RefreshHandUI()
{
    if (!CardHandCanvas) return;

    // 1. 캔버스에 남아있는 기존 카드 위젯들을 모두 지웁니다 (중복 방지)
    CardHandCanvas->ClearChildren();

    // 2. 현재 덱 컴포넌트의 손패(Hand)를 읽어와 카드를 다시 그립니다.
    if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
    {
        if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
        {
            if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
            {
                // 손패 개수만큼 카드 재생성
                for (int32 i = 0; i < DeckComp->Hand.Num(); ++i)
                {
                    DrawCardFromDeck(DeckComp->Hand[i], i, DeckComp->CardDataTable);
                }
            }
        }
    }

    // 3. 부채꼴 정렬 갱신
    UpdateCardLayout();
}

void UCNF_DungeonWidget::UpdateCardLayout()
{
    if (!CardHandCanvas) return;        

    int32 TotalCards = CardHandCanvas->GetChildrenCount();
    if (TotalCards == 0) return;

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

    if (InOperation)
    {
        // 1. 드래그 중인 페이로드를 데이터를 가진 커스텀 카드 위젯으로 캐스팅
        UCNF_CardWidget* DroppedCard = Cast<UCNF_CardWidget>(InOperation->Payload);
        
        if (DroppedCard && CardHandCanvas->HasChild(DroppedCard))
        {
            // 2. 플레이어 컨트롤러를 통해 서버에 카드 사용 요청
            if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
            {
                // 타겟을 지정하는 카드일 경우, 마우스 위치 기반의 Trace 등으로 몬스터(TargetChar)를 찾아야 합니다.
                // 논타겟 카드라면 nullptr로 넘깁니다.
                ACNF_CharacterBase* TargetChar = nullptr; 
                
                // 손패 인덱스를 넘겨 실제 Ability 실행 요청
                PC->Server_PlayCardAbility(DroppedCard->HandIndex, TargetChar);
            }

            // 3. 사용한 카드를 캔버스(핸드)에서 제거
            DroppedCard->RemoveFromParent();

            // ※ 주의: 실제 게임 로직에 따라 드롭 즉시 DrawCard()를 호출할지, 서버의 응답/턴 시스템에 맡길지 결정해야 합니다.
            // 덱 빌딩 장르 특성상, 카드를 사용했다고 무조건 새로 한 장을 즉시 뽑지는 않으므로 여기선 제외했습니다.

            // 4. 남은 카드를 다시 부채꼴 모양으로 재배치
            UpdateCardLayout();

            return true; // 드롭 성공
        }
    }

    return false; // 드롭 실패
}

void UCNF_DungeonWidget::OnCardStateChanged(FName CardID)
{
    RefreshHandUI();
}
