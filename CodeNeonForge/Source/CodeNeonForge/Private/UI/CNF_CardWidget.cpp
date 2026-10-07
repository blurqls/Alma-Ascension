// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/CNF_CardWidget.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/DragDropOperation.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/CanvasPanelSlot.h"
#include "Engine/DataTable.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_GameInstance.h"
#include "Subsystem/CNF_UISFXSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Math/UnrealMathUtility.h"
#include "Framework/Application/SlateApplication.h"
#include "CodeNeonForge.h"

void UCNF_CardWidget::NativeConstruct()
{
    Super::NativeConstruct();

    SetVisibility(ESlateVisibility::Visible);
    SetRenderOpacity(1.0f);
    SetRenderScale(GetBaseScaleFactor());
    SetRenderTranslation(FVector2D::ZeroVector);
    SetRenderTransformAngle(0.0f);

    ResetHoverVisualState(false);
    BindOwnerAttributes();
}

FVector2D UCNF_CardWidget::GetBaseScaleFactor() const
{
    return FVector2D(
        (BaseCardVisualSize.X > KINDA_SMALL_NUMBER) ? (CardVisualSize.X / BaseCardVisualSize.X) : 1.f,
        (BaseCardVisualSize.Y > KINDA_SMALL_NUMBER) ? (CardVisualSize.Y / BaseCardVisualSize.Y) : 1.f);
}

void UCNF_CardWidget::SetCardVisualSize(FVector2D InSize)
{
    CardVisualSize = InSize;
    SetRenderScale(GetBaseScaleFactor());
}

void UCNF_CardWidget::NativeDestruct()
{
    UnbindOwnerAttributes();

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(DragVisibilityFailsafeHandle);
    }
    ActiveDragVisualWidget.Reset();

    Super::NativeDestruct();
}

void UCNF_CardWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

    UE_LOG(LogCNF, Verbose, TEXT("[CardWidget] NativeOnMouseEnter: CardID=%s, HandIndex=%d"),
        *CardID.ToString(), HandIndex);

    // 목표만 설정 - 실제 확대/들어올림은 NativeTick의 보간이 부드럽게 처리한다.
    if (CardVisualRoot)
    {
        VisualRootTargetScale = HoverScale;
        VisualRootTargetTranslation = HoverLiftOffset;

        // 카드가 커지면서 옆 카드에 가려지지 않도록 그리기 순서를 앞으로 당긴다.
        if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
        {
            CanvasSlot->SetZOrder(100);
        }
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[CardWidget] NativeOnMouseEnter: CardVisualRoot가 null - BindWidget 실패 가능성 (CardID=%s)"),
            *CardID.ToString());
    }

    // 주변 카드가 자리를 비켜주도록 DungeonWidget에 호버 시작을 알린다.
    OnCardHoverStarted.Broadcast(this);
}

void UCNF_CardWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
    Super::NativeOnMouseLeave(InMouseEvent);

    UE_LOG(LogCNF, Verbose, TEXT("[CardWidget] NativeOnMouseLeave: CardID=%s, HandIndex=%d"),
        *CardID.ToString(), HandIndex);

    // 목표만 원래대로 되돌림 - 실제 축소/복귀는 NativeTick의 보간이 부드럽게 처리한다.
    if (CardVisualRoot)
    {
        VisualRootTargetScale = FVector2D(1.f, 1.f);
        VisualRootTargetTranslation = FVector2D::ZeroVector;

        if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
        {
            CanvasSlot->SetZOrder(0);
        }
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[CardWidget] NativeOnMouseLeave: CardVisualRoot가 null - BindWidget 실패 가능성 (CardID=%s)"),
            *CardID.ToString());
    }

    // 주변 카드가 제자리로 돌아오도록 DungeonWidget에 호버 종료를 알린다.
    OnCardHoverEnded.Broadcast(this);
}

FReply UCNF_CardWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    // 좌클릭이 눌렸을 때 드래그 시작을 감지하도록 설정
    if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
    {
        UE_LOG(LogCNF, Log, TEXT("[CardWidget] NativeOnMouseButtonDown: 좌클릭 감지 → 드래그 시작 (CardID=%s, HandIndex=%d)"),
            *CardID.ToString(), HandIndex);

        // 드래그와 별개로 "클릭"했다는 사실 자체도 브로드캐스트. 전투 손패에서는 구독자가 있어
        // 기존 드래그-시전 동작에 영향 없고, 보상 드래프트/상점/강화/인챈트 모달처럼 클릭=선택인 화면에서 사용한다.
        OnCardWidgetClicked.Broadcast(this);

        return UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton).NativeReply;
    }

    UE_LOG(LogCNF, Verbose, TEXT("[CardWidget] NativeOnMouseButtonDown: 좌클릭이 아닌 입력 무시 (CardID=%s)"),
        *CardID.ToString());
    return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UCNF_CardWidget::TriggerCardClicked()
{
    OnCardWidgetClicked.Broadcast(this);
}

void UCNF_CardWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
    Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

    // 시전 불가 카드 (Cost < 0인 상태이상/저주 카드: 부상, 어지러움 등)는 드래그 시전 차단
    if (CachedCardDataTable && !CardID.IsNone())
    {
        FName BaseCardID;
        bool bIsUpgraded = false;
        FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded);
        if (const FCNF_CardDataRow* Row = CachedCardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("DragCheck")))
        {
            if (Row->IsUnplayable(bIsUpgraded))
            {
                UE_LOG(LogCNF, Log, TEXT("[CardWidget] 시전 불가 카드 드래그 차단: CardID=%s"), *CardID.ToString());
                OutOperation = nullptr;
                return;
            }
        }
    }

    UE_LOG(LogCNF, Log, TEXT("[CardWidget] NativeOnDragDetected: 드래그 감지 (CardID=%s, HandIndex=%d)"),
        *CardID.ToString(), HandIndex);

    // 🎯 슬더스 스타일 타겟팅 확인: 단일 대상 공격/디버프 카드인지 판별
    bool bNeedsEnemyTarget = false;
    if (CachedCardDataTable && !CardID.IsNone())
    {
        FName BaseCardID;
        bool bIsUpgraded = false;
        FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded);
        if (const FCNF_CardDataRow* Row = CachedCardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("TargetCheck")))
        {
            if (!Row->bTargetAllEnemies && !Row->bRandomEnemyTarget)
            {
                if (Row->CardType == ECNF_CardType::Attack || Row->ApplyWeak > 0.f || Row->ApplyVulnerable > 0.f || Row->ReduceTargetStrength > 0.f)
                {
                    bNeedsEnemyTarget = true;
                }
            }
        }
    }

    // 드래그 앤 드롭 오퍼레이션 생성
    UDragDropOperation* DragOperation = NewObject<UDragDropOperation>(this);
    if (DragOperation)
    {
        // 1. 드롭할 때 던전 위젯이 이 카드의 정보를 읽을 수 있도록 Payload에 Self를 담아줍니다.
        DragOperation->Payload = this;

        // 2. 🎯 슬더스 스타일 타겟팅: 타겟 지정 카드는 마우스 커서에 카드를 매달지 않고, 마우스 포인터만 자유롭게 조준선으로 사용!
        if (bNeedsEnemyTarget)
        {
            DragOperation->DefaultDragVisual = nullptr;
            ActiveDragVisualWidget.Reset();
        }
        else
        {
            // 비타겟 카드(방어도, 파워 등)는 기존처럼 드래그 고스트가 마우스를 따라다님
            UCNF_CardWidget* DragVisualWidget = CreateWidget<UCNF_CardWidget>(GetOwningPlayer(), GetClass());
            if (DragVisualWidget)
            {
                DragVisualWidget->SetRenderOpacity(0.8f);
                DragVisualWidget->CardID = CardID;
                DragVisualWidget->HandIndex = HandIndex;
                // 이 카드가 DungeonWidget 등 외부에서 크기를 덮어쓴 상태일 수 있으므로, 드래그
                // 고스트도 같은 크기로 맞춰야 드래그 중 갑자기 커지거나 작아져 보이지 않는다.
                // 거기에 "살짝 들어올려진" 느낌의 1.05배를 추가로 곱해 합성한다.
                DragVisualWidget->SetCardVisualSize(CardVisualSize);
                DragVisualWidget->SetRenderScale(DragVisualWidget->GetBaseScaleFactor() * 1.05f);
                if (CachedCardDataTable)
                {
                    DragVisualWidget->UpdateCardUI(CachedCardDataTable);
                }
                DragOperation->DefaultDragVisual = DragVisualWidget;
                DragOperation->Pivot = EDragPivot::MouseDown;
                ActiveDragVisualWidget = DragVisualWidget;
            }
        }

        OutOperation = DragOperation;
    }
    else
    {
        UE_LOG(LogCNF, Warning, TEXT("[CardWidget] NativeOnDragDetected: DragOperation 생성 실패 (CardID=%s)"),
            *CardID.ToString());
    }

    if (bNeedsEnemyTarget)
    {
        // 🎯 슬더스 스타일 타겟팅: 카드는 화면 중앙 하단으로 붕 떠올라 고정되고, 손패 부채꼴 위로 확대 표시
        SetVisibility(ESlateVisibility::HitTestInvisible);
        SetLayoutTarget(FVector2D(0.f, -190.f), 0.f);
        if (CardVisualRoot)
        {
            CardVisualRoot->SetRenderScale(FVector2D(1.15f, 1.15f));
        }
        if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
        {
            CanvasSlot->SetZOrder(100);
        }
    }
    else
    {
        SetVisibility(ESlateVisibility::Collapsed);
    }

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(DragVisibilityFailsafeHandle, this, &UCNF_CardWidget::RestoreVisibilityFailsafe, 2.0f, false);
    }

    // 드래그 시작을 알려 DungeonWidget의 거리 기반 타겟팅 및 베지어 화살표 활성화
    OnCardDragStarted.Broadcast(this);
    UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::CardDragStart);
}

void UCNF_CardWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
    Super::NativeOnDragCancelled(InDragDropEvent, InOperation);

    UE_LOG(LogCNF, Log, TEXT("[CardWidget] NativeOnDragCancelled: 드래그 취소 (CardID=%s)"), *CardID.ToString());

    // 드롭존 밖에 놓아 취소된 경우이므로, 숨겼던 원본 카드를 손패로 되돌아가는 애니메이션과 함께 다시 표시한다.
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(DragVisibilityFailsafeHandle);
    }

    SetVisibility(ESlateVisibility::Visible);
    if (CardVisualRoot)
    {
        CardVisualRoot->SetRenderScale(FVector2D(1.f, 1.f));
    }
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
    {
        CanvasSlot->SetZOrder(0);
    }
    PlayReturnToHandAnimation();

    // 드래그가 정상적으로 끝났으므로 참조를 비운다.
    ActiveDragVisualWidget.Reset();

    // 드래그 종료를 알려 하이라이트 해제 및 (DungeonWidget 쪽) 부채꼴 재배치 트리거
    OnCardDragEnded.Broadcast();
}

void UCNF_CardWidget::RestoreVisibilityFailsafe()
{
    // 사용자가 아직 마우스를 쥐고 드래그/조준 중인 경우, 의도적으로 카드를 타겟에 조준하는 중이므로
    // 드래그를 강제로 취소하지 않고 타이머를 연장해 계속 조준할 수 있도록 둡니다.
    if (FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping())
    {
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().SetTimer(DragVisibilityFailsafeHandle, this, &UCNF_CardWidget::RestoreVisibilityFailsafe, 2.0f, false);
        }
        return;
    }

    DragVisibilityFailsafeHandle.Invalidate();

    UE_LOG(LogCNF, Warning, TEXT("[CardWidget] RestoreVisibilityFailsafe: 드롭 후 일정 시간 동안 손패 갱신이 없어 카드 표시를 강제로 복구함 "
        "(서버가 카드 사용을 거절했을 가능성, CardID=%s, HandIndex=%d)"), *CardID.ToString(), HandIndex);

    // 이미 정상적으로 드롭까지 끝난 뒤(서버 응답만 늦어지는 중) 케이스이므로, 여기서 직접 복구한다.
    if (ActiveDragVisualWidget.IsValid())
    {
        ActiveDragVisualWidget->SetVisibility(ESlateVisibility::Collapsed);
    }
    ActiveDragVisualWidget.Reset();

    // 서버가 카드 사용을 거절한 경우이므로, 취소 때와 동일하게 손패로 되돌아가는 애니메이션을 재생한다.
    SetVisibility(ESlateVisibility::Visible);
    if (CardVisualRoot)
    {
        CardVisualRoot->SetRenderScale(FVector2D(1.f, 1.f));
    }
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
    {
        CanvasSlot->SetZOrder(0);
    }
    PlayReturnToHandAnimation();

    // 드래그가 완전히 끝났음을 알려 DungeonWidget이 부채꼴을 다시 갱신(이 카드를 포함해 재배치)하도록 한다.
    OnCardDragEnded.Broadcast();
}

void UCNF_CardWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // ─── 이벤트 드리븐(Event-Driven) 툴팁/코스트 자동 갱신 ───
    if (bCardUIDirty)
    {
        bCardUIDirty = false;
        if (!CardID.IsNone())
        {
            if (!CachedCardDataTable)
            {
                if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
                {
                    CachedCardDataTable = GI->GetCardDataTable();
                }
            }

            if (CachedCardDataTable)
            {
                UpdateCardUI(CachedCardDataTable);
            }
        }
    }

    // 호버 확대/들어올림 보간 (CardVisualRoot 전용). 부채꼴 배치 보간(아래)과는 독립적으로 항상 처리한다.
    if (CardVisualRoot)
    {
        const bool bScaleDone = VisualRootCurrentScale.Equals(VisualRootTargetScale, 0.001f);
        const bool bLiftDone = VisualRootCurrentTranslation.Equals(VisualRootTargetTranslation, 0.1f);
        if (!bScaleDone || !bLiftDone)
        {
            VisualRootCurrentScale = FMath::Vector2DInterpTo(VisualRootCurrentScale, VisualRootTargetScale, InDeltaTime, HoverInterpSpeed);
            VisualRootCurrentTranslation = FMath::Vector2DInterpTo(VisualRootCurrentTranslation, VisualRootTargetTranslation, InDeltaTime, HoverInterpSpeed);

            CardVisualRoot->SetRenderScale(VisualRootCurrentScale);
            CardVisualRoot->SetRenderTranslation(VisualRootCurrentTranslation);
        }
    }

    // 등장 대기(스태거) 중이면 스폰 지점에 고정한 채 대기하고, 보간은 아직 시작하지 않는다.
    if (RevealDelayRemaining > 0.f)
    {
        RevealDelayRemaining -= InDeltaTime;
        return;
    }

    const bool bTranslationDone = CurrentTranslation.Equals(TargetTranslation, 0.1f);
    const bool bRotationDone = FMath::IsNearlyEqual(CurrentRotationAngle, TargetRotationAngle, 0.1f);
    const bool bOpacityDone = FMath::IsNearlyEqual(CurrentOpacity, TargetOpacity, 0.01f);
    if (bTranslationDone && bRotationDone && bOpacityDone)
    {
        return; // 이미 목표에 도달했으면 매 프레임 SetRenderXxx 호출을 반복하지 않는다.
    }

    CurrentTranslation = FMath::Vector2DInterpTo(CurrentTranslation, TargetTranslation, InDeltaTime, LayoutInterpSpeed);
    CurrentRotationAngle = FMath::FInterpTo(CurrentRotationAngle, TargetRotationAngle, InDeltaTime, LayoutInterpSpeed);
    CurrentOpacity = FMath::FInterpTo(CurrentOpacity, TargetOpacity, InDeltaTime, LayoutInterpSpeed);

    SetRenderTranslation(CurrentTranslation);
    SetRenderTransformAngle(CurrentRotationAngle);
    SetRenderOpacity(CurrentOpacity);
}

void UCNF_CardWidget::SetLayoutTarget(FVector2D InTranslation, float InRotationAngle)
{
    TargetTranslation = InTranslation;
    TargetRotationAngle = InRotationAngle;
    TargetOpacity = 1.f;
}

void UCNF_CardWidget::PlayDrawInAnimation(float InStaggerDelay)
{
    RevealDelayRemaining = FMath::Max(0.f, InStaggerDelay);

    // 목표 위치는 아직 모른다(DungeonWidget::UpdateCardLayout이 이 직후 SetLayoutTarget으로 알려줌).
    // 그때까지는 스폰 지점에 그대로 고정되도록 Target도 스폰 지점과 동일하게 맞춰둔다.
    CurrentTranslation = DrawInSpawnOffset;
    CurrentRotationAngle = 0.f;
    CurrentOpacity = 0.f;
    TargetTranslation = CurrentTranslation;
    TargetRotationAngle = CurrentRotationAngle;
    TargetOpacity = 0.f;

    SetRenderTranslation(CurrentTranslation);
    SetRenderTransformAngle(CurrentRotationAngle);
    SetRenderOpacity(CurrentOpacity);
}

void UCNF_CardWidget::ResetHoverVisualState(bool bResetZOrder)
{
    VisualRootCurrentScale = FVector2D(1.f, 1.f);
    VisualRootTargetScale = FVector2D(1.f, 1.f);
    VisualRootCurrentTranslation = FVector2D::ZeroVector;
    VisualRootTargetTranslation = FVector2D::ZeroVector;

    if (CardVisualRoot)
    {
        CardVisualRoot->SetRenderScale(VisualRootCurrentScale);
        CardVisualRoot->SetRenderTranslation(VisualRootCurrentTranslation);
        CardVisualRoot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        CardVisualRoot->SetRenderOpacity(1.0f);
    }

    if (!bResetZOrder)
    {
        return;
    }

    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
    {
        CanvasSlot->SetZOrder(0);
    }
}

void UCNF_CardWidget::PlayReturnToHandAnimation()
{
    // 현재 목표(TargetTranslation/Angle)는 드래그 시작 전 마지막 손패 자리 그대로 남아있다.
    // 거기서 살짝 어긋난 지점 + 반투명 상태에서 시작해, 그 자리로 부드럽게 되돌아가며 서서히
    // 선명해지는 모션을 만든다.
    CurrentTranslation = TargetTranslation + ReturnSettleOffset;
    CurrentRotationAngle = TargetRotationAngle;
    CurrentOpacity = 0.4f;
    RevealDelayRemaining = 0.f;
    TargetOpacity = 1.f;

    SetRenderTranslation(CurrentTranslation);
    SetRenderTransformAngle(CurrentRotationAngle);
    SetRenderOpacity(CurrentOpacity);

    SetVisibility(ESlateVisibility::Visible);

    // 드래그 중엔 MouseLeave가 발생하지 않을 수 있어, 호버 확대/들어올림 상태가 남아있을 수 있다.
    // 손패로 복귀하는 시점엔 항상 평상시 상태로 되돌린다.
    ResetHoverVisualState();

    UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::CardDropFail);
}

void UCNF_CardWidget::PlayAutoPlayFlyTo(FVector2D InLocalDelta)
{
    // 오토 전투: 실제 드래그처럼 카드를 드롭존 쪽으로 부드럽게 날려 보낸다. 목표(TargetTranslation)만
    // 갱신하면 실제 이동은 NativeTick의 기존 보간(CurrentTranslation→TargetTranslation)이 처리한다.
    SetVisibility(ESlateVisibility::Visible);
    RevealDelayRemaining = 0.f;
    TargetTranslation = CurrentTranslation + InLocalDelta;
    TargetRotationAngle = 0.f;
    TargetOpacity = 1.f;
}

void UCNF_CardWidget::PlayUsedEffect(FVector2D InLocalDelta)
{
    // 이 함수는 DungeonWidget이 "놓은 자리"에 새로 만든 고스트 복제본 위에서만 호출된다(실제 손패
    // 위젯은 건드리지 않음). 갓 생성된 위젯이라 Visible/불투명 상태이므로 명시적으로 한 번 더
    // 맞춰준 뒤, 드롭존(InLocalDelta 방향) 쪽으로 빨려들어가듯 이동하면서 작아지고 투명해지도록
    // 목표만 설정한다 - 실제 이동/축소/페이드는 기존 NativeTick 보간이 그대로 처리한다.
    SetVisibility(ESlateVisibility::Visible);
    CurrentOpacity = 1.f;
    SetRenderOpacity(CurrentOpacity);

    TargetTranslation = CurrentTranslation + InLocalDelta;
    VisualRootTargetScale = FVector2D(0.3f, 0.3f);
    TargetOpacity = 0.f;
}

void UCNF_CardWidget::ResetDragVisualState()
{
    // RefreshHandUI가 이 위젯을 다른 카드 내용으로 재사용할 때, 혹시 드래그로 숨겨진/투명한
    // 상태였다면 안전하게 초기화한다(정상적으로 복구됐어도 중복 호출은 무해함).
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(DragVisibilityFailsafeHandle);
    }

    RevealDelayRemaining = 0.f;
    CurrentOpacity = 1.f;
    TargetOpacity = 1.f;

    SetVisibility(ESlateVisibility::Visible);
    SetRenderOpacity(1.f);
    if (CardVisualRoot)
    {
        CardVisualRoot->SetRenderScale(FVector2D(1.f, 1.f));
    }
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
    {
        CanvasSlot->SetZOrder(0);
    }

    // 다른 카드 내용으로 재사용되는 슬롯이므로 호버 확대/들어올림 상태도 평상시로 되돌린다.
    ResetHoverVisualState();

    // 혹시 이전 드래그의 고스트가 아직 안 지워졌다면 숨기고 참조를 비운다.
    if (ActiveDragVisualWidget.IsValid())
    {
        ActiveDragVisualWidget->SetVisibility(ESlateVisibility::Collapsed);
    }
    ActiveDragVisualWidget.Reset();
}

void UCNF_CardWidget::SetUpgradePreviewMode(bool bInPreview)
{
    bIsUpgradePreview = bInPreview;

    // 도감/팝업 등 정적 그리드 렌더링 시 보간 떨림(Jittering/Vibration)을 100% 방지하기 위해 트랜스폼을 즉시 정수로 스냅 고정
    CurrentTranslation = FVector2D::ZeroVector;
    TargetTranslation = FVector2D::ZeroVector;
    CurrentRotationAngle = 0.0f;
    TargetRotationAngle = 0.0f;
    CurrentOpacity = 1.0f;
    TargetOpacity = 1.0f;
    RevealDelayRemaining = 0.0f;

    SetRenderTranslation(FVector2D::ZeroVector);
    SetRenderTransformAngle(0.0f);
    SetRenderScale(GetBaseScaleFactor());
    SetRenderOpacity(1.0f);

    if (CachedCardDataTable)
    {
        UpdateCardUI(CachedCardDataTable);
    }
}

void UCNF_CardWidget::OnLanguageRefreshed_Implementation()
{
    // 캐시된 DataTable + 현재 CardID로 이름/설명/코스트를 다시 그린다.
    if (!CachedCardDataTable)
    {
        if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
        {
            CachedCardDataTable = GI->GetCardDataTable();
        }
    }

    if (CachedCardDataTable && !CardID.IsNone())
    {
        UpdateCardUI(CachedCardDataTable);
    }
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

    // ASC 어트리뷰트 변동 델리게이트 바인딩 상태 확인 및 지연 바인딩 지원
    if (!BoundASC.IsValid())
    {
        BindOwnerAttributes();
    }

    FName BaseCardID;
    bool bIsUpgraded = false;
    int32 UpgradeLevel = 0;
    ECNF_CardEnchantment ParsedEnchantment = ECNF_CardEnchantment::None;
    FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded, UpgradeLevel, ParsedEnchantment);

    // BaseCardID로 데이터 테이블에서 해당 카드의 상세 정보(Row)를 찾습니다.
    const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("UpdateCardUI"));

    if (Row)
    {
        const ECNF_CardEnchantment EffectiveEnchantment = (PreviewEnchantment != ECNF_CardEnchantment::None) ? PreviewEnchantment : (ParsedEnchantment != ECNF_CardEnchantment::None ? ParsedEnchantment : Row->Enchantment);

        // 1. 카드 이름 텍스트 갱신 (이름 텍스트 오염 없이 "타격", "타격+" 순수 명칭만 유지)
        if (CardNameText)
        {
            CardNameText->SetText(Row->GetBaseCardNameWithUpgrade(UpgradeLevel));
            if (bIsUpgradePreview && bIsUpgraded)
            {
                CardNameText->SetColorAndOpacity(FSlateColor(FLinearColor(0.25f, 1.0f, 0.45f, 1.0f))); // 강화 모달 미리보기 시 초록색
            }
            else if (EffectiveEnchantment != ECNF_CardEnchantment::None)
            {
                CardNameText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.3f, 1.0f))); // 인챈트 적용 카드는 황금빛 글자 강조
            }
            else
            {
                CardNameText->SetColorAndOpacity(FSlateColor(FLinearColor::White)); // 평소에는 기본 흰색
            }
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[CardWidget] UpdateCardUI: CardNameText가 null - BindWidget 실패 가능성 (CardID=%s)"),
                *CardID.ToString());
        }

        // 1-B. 카드 인챈트 배지 텍스트 갱신 (BindWidgetOptional)
        if (EnchantmentText)
        {
            if (EffectiveEnchantment != ECNF_CardEnchantment::None)
            {
                EnchantmentText->SetText(FCNF_CardDataRow::GetEnchantmentText(EffectiveEnchantment));
                EnchantmentText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            }
            else
            {
                EnchantmentText->SetVisibility(ESlateVisibility::Collapsed);
            }
        }

        // 1-C. 카드 인챈트 아이콘 이미지 갱신 (BindWidgetOptional - 다중 이름 호환)
        UImage* TargetEncImg = EnchantmentIconImage ? EnchantmentIconImage :
                              (Image_EnchantmentIcon ? Image_EnchantmentIcon :
                              (Image_Enchantment ? Image_Enchantment :
                              (Image_EnchantIcon ? Image_EnchantIcon : Image_Enchant)));

        if (TargetEncImg)
        {
            if (EffectiveEnchantment != ECNF_CardEnchantment::None)
            {
                UTexture2D* IconTex = Row->CustomEnchantmentIcon.Get();
                if (!IconTex && !Row->CustomEnchantmentIcon.IsNull())
                {
                    IconTex = Row->CustomEnchantmentIcon.LoadSynchronous();
                }
                if (!IconTex)
                {
                    IconTex = FCNF_CardDataRow::GetDefaultEnchantmentIcon(EffectiveEnchantment);
                }

                if (IconTex)
                {
                    TargetEncImg->SetBrushFromTexture(IconTex, false);
                    TargetEncImg->SetDesiredSizeOverride(FVector2D(36.0f, 36.0f));
                    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(TargetEncImg->Slot))
                    {
                        CanvasSlot->SetSize(FVector2D(36.0f, 36.0f));
                    }
                    TargetEncImg->SetColorAndOpacity(FLinearColor::White);
                    TargetEncImg->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                }
                else
                {
                    TargetEncImg->SetVisibility(ESlateVisibility::Collapsed);
                }
            }
            else
            {
                TargetEncImg->SetVisibility(ESlateVisibility::Collapsed);
            }
        }

        // 2. 에너지 코스트 갱신 (동적 피격 할인 / 턴 사용 횟수 할인 및 강화 시 코스트 감소 반영)
        if (EnergyCostText)
        {
            int32 TimesDamaged = 0;
            int32 TurnCardsPlayed = 0;
            if (APawn* OwningPawn = GetOwningPlayerPawn())
            {
                if (ACNF_CharacterBase* OwningChar = Cast<ACNF_CharacterBase>(OwningPawn))
                {
                    TimesDamaged = OwningChar->GetTimesDamagedThisCombat();
                }
            }
            if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
            {
                TurnCardsPlayed = BM->TurnCardsPlayedCount;
            }

            const int32 EffectiveCost = Row->GetEffectiveEnergyCost(bIsUpgraded, TimesDamaged, TurnCardsPlayed, EffectiveEnchantment);
            const int32 BaseCost = Row->GetEffectiveEnergyCost(bIsUpgraded, 0, 0, EffectiveEnchantment);

            if (Row->IsUnplayable(bIsUpgraded, 0, 0, EffectiveEnchantment))
            {
                EnergyCostText->SetText(FText::FromString(TEXT("X")));
                EnergyCostText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.25f, 0.25f, 1.0f))); // 빨간색 X 표시
            }
            else
            {
                EnergyCostText->SetText(FText::AsNumber(EffectiveCost));
                if (EffectiveCost < BaseCost || (bIsUpgradePreview && bIsUpgraded && Row->UpgradeCostBonus < 0))
                {
                    EnergyCostText->SetColorAndOpacity(FSlateColor(FLinearColor(0.25f, 1.0f, 0.45f, 1.0f)));
                }
                else
                {
                    EnergyCostText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
                }
            }
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[CardWidget] UpdateCardUI: EnergyCostText가 null - BindWidget 실패 가능성 (CardID=%s)"),
                *CardID.ToString());
        }

        // 3. 카드 설명 갱신 (강화 데미지/방어도/턴버프 계산 반영)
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

            float ArgValue = 0.0f;
            float EffectiveBaseDmg = Row->GetEffectiveDamage(UpgradeLevel, EffectiveEnchantment);
            const float Multiplier = Row->GetEffectiveScaleMultiplier(bIsUpgraded);
            float ScalingBonusDmg = 0.0f;
            int32 MatchCount = 0;

            if (Row->ScalingType == ECNF_DamageScalingType::CurrentBlock && OwnerASC)
            {
                const float CurrentBlock = OwnerASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
                ScalingBonusDmg = (CurrentBlock * Multiplier);
                EffectiveBaseDmg += ScalingBonusDmg;
            }
            else if (Row->ScalingType == ECNF_DamageScalingType::DeckKeywordCount)
            {
                if (const APlayerController* PC = GetOwningPlayer())
                {
                    if (const APawn* Pawn = PC->GetPawn())
                    {
                        if (const UCNF_DeckComponent* DeckComp = Pawn->FindComponentByClass<UCNF_DeckComponent>())
                        {
                            const FString Keyword = Row->ScaleKeyword.IsEmpty() ? TEXT("Strike") : Row->ScaleKeyword;
                            for (const FName& DeckCardID : DeckComp->MasterDeck)
                            {
                                if (DeckCardID.ToString().Contains(Keyword))
                                {
                                    MatchCount++;
                                }
                            }
                            ScalingBonusDmg = (MatchCount * Multiplier);
                            EffectiveBaseDmg += ScalingBonusDmg;
                        }
                    }
                }
            }
            else if (Row->ScalingType == ECNF_DamageScalingType::StrengthMultiplier && OwnerASC)
            {
                const float Strength = OwnerASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
                ScalingBonusDmg = FMath::Max(0.0f, Strength * FMath::Max(0.0f, Multiplier - 1.0f));
                EffectiveBaseDmg += ScalingBonusDmg;
            }
            else if (Row->ScalingType == ECNF_DamageScalingType::TurnCardsPlayed)
            {
                int32 TurnCardsCount = 0;
                if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
                {
                    TurnCardsCount = BM->TurnCardsPlayedCount;
                }
                ScalingBonusDmg = (static_cast<float>(TurnCardsCount) * Multiplier);
                EffectiveBaseDmg += ScalingBonusDmg;
            }
            else if (Row->ScalingType == ECNF_DamageScalingType::ExhaustPileCount)
            {
                if (const APlayerController* PC = GetOwningPlayer())
                {
                    if (const APawn* Pawn = PC->GetPawn())
                    {
                        if (const UCNF_DeckComponent* DeckComp = Pawn->FindComponentByClass<UCNF_DeckComponent>())
                        {
                            ScalingBonusDmg = (static_cast<float>(DeckComp->ExhaustPile.Num()) * Multiplier);
                            EffectiveBaseDmg += ScalingBonusDmg;
                        }
                    }
                }
            }
            else if (Row->ScalingType == ECNF_DamageScalingType::MissingHealth && OwnerASC)
            {
                const float CurHP = OwnerASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
                const float MaxHP = OwnerASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
                const float MissingHP = FMath::Max(0.0f, MaxHP - CurHP);
                ScalingBonusDmg = (MissingHP * Multiplier);
                EffectiveBaseDmg += ScalingBonusDmg;
            }

            const float FinalPreviewDmg = UCNF_AttributeSet::CalculatePreviewDamage(EffectiveBaseDmg, OwnerASC);

            if (Row->CardType == ECNF_CardType::Power)
            {
                // 파워 카드는 플레이어의 현재 힘/약화 등에 영향을 받지 않는 '고정 버프 수치' 그대로 표시
                const float EffectiveBuff = Row->GetEffectiveTurnBuffValue(bIsUpgraded);
                if (EffectiveBuff > 0.0f)
                {
                    ArgValue = EffectiveBuff;
                }
                else
                {
                    ArgValue = (Row->BaseDamage > 0.0f) ? Row->GetEffectiveDamage(UpgradeLevel, EffectiveEnchantment) : Row->GetEffectiveBlock(UpgradeLevel, EffectiveEnchantment);
                }
            }
            else if (Row->CardType == ECNF_CardType::Skill)
            {
                ArgValue = UCNF_AttributeSet::CalculatePreviewBlock(Row->GetEffectiveBlock(UpgradeLevel, EffectiveEnchantment), OwnerASC);
            }
            else
            {
                ArgValue = FinalPreviewDmg;
            }

            FFormatNamedArguments Args;
            Args.Add(TEXT("argv"), FText::AsNumber(FMath::RoundToInt(ArgValue)));
            Args.Add(TEXT("hits"), FText::AsNumber(Row->GetEffectiveHitCount(bIsUpgraded)));
            Args.Add(TEXT("hit"), FText::AsNumber(Row->GetEffectiveHitCount(bIsUpgraded)));
            Args.Add(TEXT("dmg"), FText::AsNumber(FMath::RoundToInt(FinalPreviewDmg)));
            Args.Add(TEXT("damage"), FText::AsNumber(FMath::RoundToInt(FinalPreviewDmg)));
            Args.Add(TEXT("base"), FText::AsNumber(FMath::RoundToInt(Row->GetEffectiveDamage(UpgradeLevel, EffectiveEnchantment))));
            Args.Add(TEXT("scale"), FText::AsNumber(FMath::RoundToInt(Multiplier)));
            Args.Add(TEXT("bonus"), FText::AsNumber(FMath::RoundToInt(ScalingBonusDmg)));
            Args.Add(TEXT("count"), FText::AsNumber(MatchCount));
            Args.Add(TEXT("block"), FText::AsNumber(FMath::RoundToInt(UCNF_AttributeSet::CalculatePreviewBlock(Row->GetEffectiveBlock(UpgradeLevel, EffectiveEnchantment), OwnerASC))));
            Args.Add(TEXT("guard"), FText::AsNumber(FMath::RoundToInt(UCNF_AttributeSet::CalculatePreviewBlock(Row->GetEffectiveBlock(UpgradeLevel, EffectiveEnchantment), OwnerASC))));
            Args.Add(TEXT("draw"), FText::AsNumber(Row->GetEffectiveDrawCount(bIsUpgraded)));
            Args.Add(TEXT("energy"), FText::AsNumber(Row->GetEffectiveGainEnergy(bIsUpgraded)));
            Args.Add(TEXT("mana"), FText::AsNumber(Row->GetEffectiveGainEnergy(bIsUpgraded)));
            Args.Add(TEXT("weak"), FText::AsNumber(FMath::RoundToInt(Row->GetEffectiveWeak(UpgradeLevel, EffectiveEnchantment))));
            Args.Add(TEXT("vuln"), FText::AsNumber(FMath::RoundToInt(Row->GetEffectiveVulnerable(bIsUpgraded))));
            Args.Add(TEXT("vulnerable"), FText::AsNumber(FMath::RoundToInt(Row->GetEffectiveVulnerable(bIsUpgraded))));
            Args.Add(TEXT("buff"), FText::AsNumber(FMath::RoundToInt(Row->GetEffectiveTurnBuffValue(bIsUpgraded))));
            Args.Add(TEXT("power"), FText::AsNumber(FMath::RoundToInt(Row->GetEffectiveTurnBuffValue(bIsUpgraded))));

            const FText DescTemplate = (bIsUpgraded && !Row->UpgradedDescription.IsEmpty()) ? Row->UpgradedDescription : Row->Description;
            DescriptionText->SetText(FText::Format(DescTemplate, Args));
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[CardWidget] UpdateCardUI: DescriptionText가 null - BindWidget 실패 가능성 (CardID=%s)"),
                *CardID.ToString());
        }

        // 4. 카드 일러스트 이미지 갱신 (AI 보정모드 옵션 활성화 시 AICorrectionCardImage 교체 적용)
        if (CardImage)
        {
            bool bUseAICorrection = false;
            if (UWorld* World = GetWorld())
            {
                if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
                {
                    bUseAICorrection = GI->bEnableAICorrectionMode;
                }
            }

            UTexture2D* TargetIconTex = nullptr;

            // 🤖 AI 보정모드 활성화 시 AI 보정 이미지 우선 참조 (메모리에 있으면 .Get()으로 즉시 획득)
            if (bUseAICorrection && !Row->AICorrectionCardImage.IsNull())
            {
                TargetIconTex = Row->AICorrectionCardImage.Get();
                if (!TargetIconTex)
                {
                    TargetIconTex = Row->AICorrectionCardImage.LoadSynchronous();
                }
            }

            // AI 보정 이미지가 없거나 옵션 비활성화 시 일반 카드 일러스트 참조
            if (!TargetIconTex && !Row->CardIcon.IsNull())
            {
                TargetIconTex = Row->CardIcon.Get();
                if (!TargetIconTex)
                {
                    TargetIconTex = Row->CardIcon.LoadSynchronous();
                }
            }

            if (TargetIconTex)
            {
                CardImage->SetBrushFromTexture(TargetIconTex);
                CardImage->SetVisibility(ESlateVisibility::Visible);
            }
            else
            {
                CardImage->SetBrushFromTexture(nullptr);
                CardImage->SetVisibility(ESlateVisibility::Collapsed);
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

void UCNF_CardWidget::SetSilenceState(bool bInSilenced, bool bInSilenceLocked)
{
	bIsSilenced = bInSilenced;
	bIsSilenceLocked = bInSilenceLocked;

	if (bIsSilenceLocked)
	{
		// 다른 침묵 카드가 시전되어 이번 턴 봉인된 카드 ➔ 어둡고 반투명하게 무효화 연출!
		SetRenderOpacity(0.45f);
		if (EnchantmentText)
		{
			EnchantmentText->SetText(CNFLOC("UI.Card.Sealed", "🔒 봉인됨"));
			EnchantmentText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.2f, 0.2f)));
			EnchantmentText->SetVisibility(ESlateVisibility::Visible);
		}
	}
	else if (bIsSilenced)
	{
		// 침묵 상태이상 부여된 카드 ➔ 🔇 침묵 배지 표출!
		SetRenderOpacity(1.0f);
		if (EnchantmentText)
		{
			EnchantmentText->SetText(CNFLOC("UI.Card.Silenced", "🔇 침묵"));
			EnchantmentText->SetColorAndOpacity(FSlateColor(FLinearColor(0.7f, 0.4f, 1.0f)));
			EnchantmentText->SetVisibility(ESlateVisibility::Visible);
		}
	}
	else
	{
		SetRenderOpacity(1.0f);
	}
}

void UCNF_CardWidget::MarkCardUIDirty()
{
	bCardUIDirty = true;
}

void UCNF_CardWidget::BindOwnerAttributes()
{
	APawn* OwningPawn = GetOwningPlayerPawn();
	ACNF_CharacterBase* OwningChar = OwningPawn ? Cast<ACNF_CharacterBase>(OwningPawn) : nullptr;
	UAbilitySystemComponent* ASC = OwningChar ? OwningChar->GetAbilitySystemComponent() : nullptr;

	if (!ASC)
	{
		return;
	}

	if (BoundASC.Get() == ASC)
	{
		return;
	}

	if (BoundASC.IsValid())
	{
		UnbindOwnerAttributes();
	}

	BoundASC = ASC;

	StrengthChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetStrengthAttribute())
		.AddUObject(this, &UCNF_CardWidget::HandleOwnerAttributeChanged);
	DexterityChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetDexterityAttribute())
		.AddUObject(this, &UCNF_CardWidget::HandleOwnerAttributeChanged);
	BlockChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetBlockAttribute())
		.AddUObject(this, &UCNF_CardWidget::HandleOwnerAttributeChanged);
	WeakChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetWeakAttribute())
		.AddUObject(this, &UCNF_CardWidget::HandleOwnerAttributeChanged);
	ManaChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetManaAttribute())
		.AddUObject(this, &UCNF_CardWidget::HandleOwnerAttributeChanged);
	HealthChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetHealthAttribute())
		.AddUObject(this, &UCNF_CardWidget::HandleOwnerAttributeChanged);
}

void UCNF_CardWidget::UnbindOwnerAttributes()
{
	if (UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		if (StrengthChangedHandle.IsValid())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetStrengthAttribute()).Remove(StrengthChangedHandle);
			StrengthChangedHandle.Reset();
		}
		if (DexterityChangedHandle.IsValid())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetDexterityAttribute()).Remove(DexterityChangedHandle);
			DexterityChangedHandle.Reset();
		}
		if (BlockChangedHandle.IsValid())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetBlockAttribute()).Remove(BlockChangedHandle);
			BlockChangedHandle.Reset();
		}
		if (WeakChangedHandle.IsValid())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetWeakAttribute()).Remove(WeakChangedHandle);
			WeakChangedHandle.Reset();
		}
		if (ManaChangedHandle.IsValid())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetManaAttribute()).Remove(ManaChangedHandle);
			ManaChangedHandle.Reset();
		}
		if (HealthChangedHandle.IsValid())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetHealthAttribute()).Remove(HealthChangedHandle);
			HealthChangedHandle.Reset();
		}
	}
	BoundASC.Reset();
}

void UCNF_CardWidget::HandleOwnerAttributeChanged(const FOnAttributeChangeData& ChangeData)
{
	bCardUIDirty = true;
}

