// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/CNF_CardWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/DragDropOperation.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Data/CNF_CardDataRow.h"
#include "Engine/DataTable.h"

void UCNF_CardWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

    // 마우스를 올렸을 때 카드가 살짝 커지고 위로 올라오는 효과
    if (CardVisualRoot)
    {
        CardVisualRoot->SetRenderScale(FVector2D(1.1f, 1.1f));
        CardVisualRoot->SetRenderTranslation(FVector2D(0.0f, -20.0f));
    }
}

void UCNF_CardWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
    Super::NativeOnMouseLeave(InMouseEvent);

    // 마우스가 벗어나면 원래 상태로 복구
    if (CardVisualRoot)
    {
        CardVisualRoot->SetRenderScale(FVector2D(1.0f, 1.0f));
        CardVisualRoot->SetRenderTranslation(FVector2D(0.0f, 0.0f));
    }
}

FReply UCNF_CardWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    // 좌클릭이 눌렸을 때 드래그 시작을 감지하도록 설정
    if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
    {
        return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
    }
    
    return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UCNF_CardWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
    Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

    // 드래그 앤 드롭 오퍼레이션 생성
    UDragDropOperation* DragOperation = NewObject<UDragDropOperation>(this);
    if (DragOperation)
    {
        // 1. 드롭할 때 던전 위젯이 이 카드의 정보를 읽을 수 있도록 Payload에 Self를 담아줍니다.
        DragOperation->Payload = this;

        // 2. 드래그 중 마우스 커서를 따라다닐 시각적 위젯(Drag Visual) 설정
        // 동일한 WBP_Card 클래스를 하나 더 생성하여 반투명하게 만들거나 그대로 사용합니다.
        UUserWidget* DragVisualWidget = CreateWidget<UUserWidget>(GetWorld(), GetClass());
        if (DragVisualWidget)
        {
            DragVisualWidget->SetRenderOpacity(0.8f); // 약간 투명하게 설정
            DragOperation->DefaultDragVisual = DragVisualWidget;
            DragOperation->Pivot = EDragPivot::MouseDown; // 마우스 클릭 위치 기준 정렬
        }

        OutOperation = DragOperation;
    }
}

void UCNF_CardWidget::UpdateCardUI(UDataTable* CardDataTable)
{
    if (!CardDataTable || CardID.IsNone()) return;

    // CardID로 데이터 테이블에서 해당 카드의 상세 정보(Row)를 찾습니다.
    const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(CardID, TEXT("UpdateCardUI"));
    
    if (Row)
    {
        // 1. 카드 이름 텍스트 갱신
        if (CardNameText)
        {
            CardNameText->SetText(Row->CardName); // 구조체에 CardName이 있다고 가정
        }

        // 2. 에너지 코스트 갱신
        if (EnergyCostText)
        {
            EnergyCostText->SetText(FText::AsNumber(Row->EnergyCost));
        }

        // 3. 카드 설명 갱신
        if (DescriptionText)
        {
            DescriptionText->SetText(Row->Description); // 구조체에 Description(FText)이 있다고 가정
        }

        // 4. 카드 이미지 갱신 (구조체에 이미지가 있다면)
        /*
        if (CardImage && Row->CardIcon)
        {
            CardImage->SetBrushFromTexture(Row->CardIcon);
        }
        */
    }
}
