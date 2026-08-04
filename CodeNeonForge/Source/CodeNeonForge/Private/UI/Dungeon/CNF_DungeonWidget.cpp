// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Dungeon/CNF_DungeonWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/DragDropOperation.h"
#include "Math/UnrealMathUtility.h"

void UCNF_DungeonWidget::NativeConstruct()
{
    Super::NativeConstruct();
    
    // 게임 시작 시 기본 5장의 카드를 뽑습니다.
    for (int32 i = 0; i < DefaultHandSize; ++i)
    {
        DrawCard();
    }

    // 뽑은 5장의 카드를 부채꼴로 정렬합니다.
    UpdateCardLayout();
}

void UCNF_DungeonWidget::DrawCard()
{
    // 카드 클래스가 지정되어 있지 않거나 캔버스가 없으면 실행 중지
    if (!CardWidgetClass || !CardHandCanvas) return;

    // 새로운 카드 위젯 생성
    UUserWidget* NewCard = CreateWidget<UUserWidget>(GetWorld(), CardWidgetClass);
    if (NewCard)
    {
        // 캔버스 패널에 카드 추가
        UPanelSlot* PanelSlot = CardHandCanvas->AddChild(NewCard);
        
        // 추가된 슬롯을 CanvasPanelSlot으로 형변환하여 하단 중앙에 고정(Anchor) 설정
        UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(PanelSlot);
        if (CanvasSlot)
        {
            // 카드의 기준점을 하단 중앙으로 설정 (화면 하단에 부채꼴이 이쁘게 펴지기 위함)
            CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f)); 
            CanvasSlot->SetAlignment(FVector2D(0.5f, 1.0f));
            CanvasSlot->SetPosition(FVector2D(0.0f, 0.0f));
            // 카드의 기본 크기 설정 (필요시 에디터에서 설정한 크기에 맞게 조절하세요)
            CanvasSlot->SetSize(FVector2D(150.0f, 220.0f)); 
            CanvasSlot->SetAutoSize(true);
        }
    }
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
        UUserWidget* DroppedCard = Cast<UUserWidget>(InOperation->Payload);
        
        if (DroppedCard && CardHandCanvas->HasChild(DroppedCard))
        {
            // ==========================================
            // [스킬 사용 로직 구현부]
            // ==========================================

            // 1. 소모된 카드를 캔버스(핸드)에서 제거합니다.
            DroppedCard->RemoveFromParent();

            // 2. 카드를 1장 소모했으므로, 즉시 덱에서 1장을 새로 뽑습니다(보충).
            DrawCard();

            // 3. 5장이 된 카드를 다시 부채꼴 모양으로 재배치합니다.
            UpdateCardLayout();

            return true; // 드롭 성공
        }
    }

    return false; // 드롭 실패
}