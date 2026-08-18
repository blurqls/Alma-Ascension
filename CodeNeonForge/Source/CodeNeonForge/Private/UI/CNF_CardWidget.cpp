// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/CNF_CardWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/DragDropOperation.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Data/CNF_CardDataRow.h"
#include "Engine/DataTable.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Character/CNF_CharacterBase.h"
#include "CodeNeonForge.h"

void UCNF_CardWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

    UE_LOG(LogCNF, Verbose, TEXT("[CardWidget] NativeOnMouseEnter: CardID=%s, HandIndex=%d"),
        *CardID.ToString(), HandIndex);

    // 마우스를 올렸을 때 카드가 살짝 커지고 위로 올라오는 효과
    if (CardVisualRoot)
    {
        CardVisualRoot->SetRenderScale(FVector2D(1.1f, 1.1f));
        CardVisualRoot->SetRenderTranslation(FVector2D(0.0f, -20.0f));
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[CardWidget] NativeOnMouseEnter: CardVisualRoot가 null - BindWidget 실패 가능성 (CardID=%s)"),
            *CardID.ToString());
    }
}

void UCNF_CardWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
    Super::NativeOnMouseLeave(InMouseEvent);

    UE_LOG(LogCNF, Verbose, TEXT("[CardWidget] NativeOnMouseLeave: CardID=%s, HandIndex=%d"),
        *CardID.ToString(), HandIndex);

    // 마우스가 벗어나면 원래 상태로 복구
    if (CardVisualRoot)
    {
        CardVisualRoot->SetRenderScale(FVector2D(1.0f, 1.0f));
        CardVisualRoot->SetRenderTranslation(FVector2D(0.0f, 0.0f));
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[CardWidget] NativeOnMouseLeave: CardVisualRoot가 null - BindWidget 실패 가능성 (CardID=%s)"),
            *CardID.ToString());
    }
}

FReply UCNF_CardWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    // 좌클릭이 눌렸을 때 드래그 시작을 감지하도록 설정
    if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
    {
        UE_LOG(LogCNF, Log, TEXT("[CardWidget] NativeOnMouseButtonDown: 좌클릭 감지 → 드래그 시작 (CardID=%s, HandIndex=%d)"),
            *CardID.ToString(), HandIndex);

        // 드래그와 별개로 "클릭"했다는 사실 자체도 브로드캐스트. 전투 손패에서는 구독자가 없어
        // 기존 드래그-시전 동작에 영향 없고, 보상 드래프트처럼 클릭=선택인 화면에서 사용한다.
        OnCardWidgetClicked.Broadcast(this);

        return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
    }

    UE_LOG(LogCNF, Verbose, TEXT("[CardWidget] NativeOnMouseButtonDown: 좌클릭이 아닌 입력 무시 (CardID=%s)"),
        *CardID.ToString());
    return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UCNF_CardWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
    Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

    UE_LOG(LogCNF, Log, TEXT("[CardWidget] NativeOnDragDetected: 드래그 감지 (CardID=%s, HandIndex=%d)"),
        *CardID.ToString(), HandIndex);

    // 드래그 앤 드롭 오퍼레이션 생성
    UDragDropOperation* DragOperation = NewObject<UDragDropOperation>(this);
    if (DragOperation)
    {
        // 1. 드롭할 때 던전 위젯이 이 카드의 정보를 읽을 수 있도록 Payload에 Self를 담아줍니다.
        DragOperation->Payload = this;

        // 2. 드래그 중 마우스 커서를 따라다닐 시각적 위젯(Drag Visual) 설정
        // 동일한 WBP_Card 클래스를 하나 더 생성하여 반투명하게 만들거나 그대로 사용합니다.
        UCNF_CardWidget* DragVisualWidget = CreateWidget<UCNF_CardWidget>(GetWorld(), GetClass());
        if (DragVisualWidget)
        {
            DragVisualWidget->SetRenderOpacity(0.8f); // 약간 투명하게 설정

            // 원본 카드의 정보를 복제해서 새로 생성된 위젯이 기본값이 아닌 실제 카드 내용을 보여주도록 함
            DragVisualWidget->CardID = CardID;
            DragVisualWidget->HandIndex = HandIndex;
            if (CachedCardDataTable)
            {
                DragVisualWidget->UpdateCardUI(CachedCardDataTable);
            }

            DragOperation->DefaultDragVisual = DragVisualWidget;
            DragOperation->Pivot = EDragPivot::MouseDown; // 마우스 클릭 위치 기준 정렬
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[CardWidget] NativeOnDragDetected: DragVisualWidget 생성 실패 (CardID=%s)"),
                *CardID.ToString());
        }

        OutOperation = DragOperation;
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[CardWidget] NativeOnDragDetected: DragOperation 생성 실패 (CardID=%s)"),
            *CardID.ToString());
    }

    // 드래그 시작을 알려 DungeonWidget의 거리 기반 타겟팅을 활성화
    OnCardDragStarted.Broadcast(this);
}

void UCNF_CardWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
    Super::NativeOnDragCancelled(InDragDropEvent, InOperation);

    UE_LOG(LogCNF, Log, TEXT("[CardWidget] NativeOnDragCancelled: 드래그 취소 (CardID=%s)"), *CardID.ToString());

    // 드래그 취소 시 원래 스케일과 위치로 복구
    if (CardVisualRoot)
    {
        CardVisualRoot->SetRenderScale(FVector2D(1.0f, 1.0f));
        CardVisualRoot->SetRenderTranslation(FVector2D(0.0f, 0.0f));
    }

    // 드래그 종료를 알려 하이라이트 해제 및 타겟 초기화
    OnCardDragEnded.Broadcast();
}

void UCNF_CardWidget::UpdateCardUI(UDataTable* CardDataTable)
{
    if (!CardDataTable || CardID.IsNone())
    {
        UE_LOG(LogCNF, Warning, TEXT("[CardWidget] UpdateCardUI 스킵: CardDataTable=%s, CardID=%s"),
            CardDataTable ? TEXT("OK") : TEXT("null"), *CardID.ToString());
        return;
    }

    CachedCardDataTable = CardDataTable;

    // CardID로 데이터 테이블에서 해당 카드의 상세 정보(Row)를 찾습니다.
    const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(CardID, TEXT("UpdateCardUI"));

    if (Row)
    {
        // 1. 카드 이름 텍스트 갱신
        if (CardNameText)
        {
            CardNameText->SetText(Row->CardName); // 구조체에 CardName이 있다고 가정
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[CardWidget] UpdateCardUI: CardNameText가 null - BindWidget 실패 가능성 (CardID=%s)"),
                *CardID.ToString());
        }

        // 2. 에너지 코스트 갱신
        if (EnergyCostText)
        {
            EnergyCostText->SetText(FText::AsNumber(Row->EnergyCost));
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[CardWidget] UpdateCardUI: EnergyCostText가 null - BindWidget 실패 가능성 (CardID=%s)"),
                *CardID.ToString());
        }

        // 3. 카드 설명 갱신
        if (DescriptionText)
        {
            UAbilitySystemComponent* OwnerASC = nullptr;
            if (APawn* OwningPawn = GetOwningPlayerPawn())
            {
                if (ACNF_CharacterBase* OwningChar = Cast<ACNF_CharacterBase>(OwningPawn))
                {
                    OwnerASC = OwningChar->GetAbilitySystemComponent();
                }
            }

            const float ArgValue = (Row->CardType == ECNF_CardType::Skill)
                ? UCNF_AttributeSet::CalculatePreviewBlock(Row->BaseBlock, OwnerASC)
                : UCNF_AttributeSet::CalculatePreviewDamage(Row->BaseDamage, OwnerASC);

            FFormatNamedArguments Args;
            Args.Add(TEXT("argv"), FText::AsNumber(ArgValue));
            DescriptionText->SetText(FText::Format(Row->Description, Args));
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[CardWidget] UpdateCardUI: DescriptionText가 null - BindWidget 실패 가능성 (CardID=%s)"),
                *CardID.ToString());
        }

        // 4. 카드 일러스트 이미지 갱신
        if (CardImage)
        {
            if (!Row->CardIcon.IsNull())
            {
                if (UTexture2D* IconTex = Row->CardIcon.LoadSynchronous())
                {
                    CardImage->SetBrushFromTexture(IconTex);
                    CardImage->SetVisibility(ESlateVisibility::Visible);
                }
            }
        }

        UE_LOG(LogCNF, Log, TEXT("[CardWidget] UpdateCardUI 완료: CardID=%s, Name=%s, Cost=%d"),
            *CardID.ToString(), *Row->CardName.ToString(), Row->EnergyCost);
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[CardWidget] UpdateCardUI: CardDataTable에서 Row를 찾지 못함 (CardID=%s)"),
            *CardID.ToString());
    }
}
