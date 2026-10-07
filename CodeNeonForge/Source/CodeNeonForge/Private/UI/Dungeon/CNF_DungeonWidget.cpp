// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Dungeon/CNF_DungeonWidget.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Blueprint/DragDropOperation.h"
#include "Math/UnrealMathUtility.h"
#include "Character/CNF_PlayerController.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Core/CNF_BattleManager.h"
#include "UI/CNF_CardWidget.h"
#include "UI/Dungeon/CNF_CardDropZone.h"
#include "UI/Dungeon/CNF_CardListPopupUI.h"
#include "UI/Dungeon/CNF_EnemyIntentDescription.h"
#include "Engine/DataTable.h"
#include "Kismet/GameplayStatics.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Framework/Application/SlateApplication.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_NodeManager.h"
#include "Core/CNF_GameMode.h"
#include "Core/CNF_BattleCamera.h"
#include "Subsystem/CNF_UISFXSubsystem.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
#include "Components/PanelSlot.h"
#include "UI/Dungeon/CNF_DungeonStatusBar.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "UnrealClient.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Texture2D.h"
#include "CodeNeonForge.h"
#include "Data/CNF_CardDataRow.h"
#include "Styling/SlateBrush.h"

UCNF_DungeonWidget::UCNF_DungeonWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    static ConstructorHelpers::FClassFinder<UCNF_CardListPopupUI> CardListPopupFinder(TEXT("/Game/UI/Dungeon/WBP_CardListPopupUI"));
    if (CardListPopupFinder.Succeeded())
    {
        CardListPopupClass = CardListPopupFinder.Class;
    }

    static ConstructorHelpers::FObjectFinder<UTexture2D> DefaultArrowHead(TEXT("/Game/Art/Icons/Arrow.Arrow"));
    if (DefaultArrowHead.Succeeded())
    {
        ArrowHeadTexture = DefaultArrowHead.Object;
    }

    static ConstructorHelpers::FObjectFinder<UTexture2D> DefaultArrowDot(TEXT("/Game/Art/Icons/Widget/AutoBattle_Ring.AutoBattle_Ring"));
    if (DefaultArrowDot.Succeeded())
    {
        ArrowDotTexture = DefaultArrowDot.Object;
    }
}

TWeakObjectPtr<UCNF_DungeonWidget> UCNF_DungeonWidget::ActiveDungeonWidgetInstance = nullptr;

UCNF_DungeonWidget* UCNF_DungeonWidget::GetActiveInstance()
{
    return ActiveDungeonWidgetInstance.Get();
}

namespace
{
    // 🎯 슬더스 스타일 타겟팅 화살표 시스템 내부 상태
    TWeakObjectPtr<UCNF_CardWidget> ActiveTargetingCard = nullptr;
    TArray<TWeakObjectPtr<UImage>> ArrowSegmentPool;
    TWeakObjectPtr<UImage> ArrowHeadImage = nullptr;
    bool bTargetingArrowVisible = false;

    // 적의 타겟팅 바운드 꼭짓점 8개를 화면에 투영해 감싸는 사각형(뷰포트 픽셀)을 구한다.
    bool GetEnemyScreenRect(const APlayerController* PC, const ACNF_CharacterBase* Enemy, FBox2D& OutRect)
    {
        if (!PC || !Enemy)
        {
            return false;
        }

        FVector Corners[8];
        Enemy->GetTargetingBounds().GetVertices(Corners);

        OutRect.Init();
        for (const FVector& Corner : Corners)
        {
            FVector2D ScreenPos;
            if (!PC->ProjectWorldLocationToScreen(Corner, ScreenPos, true))
            {
                return false;
            }
            OutRect += ScreenPos;
        }
        return OutRect.bIsValid;
    }

    // 커서가 화면 사각형(Padding만큼 확장) 안에 있는 살아있는 적. 여럿 겹치면 사각형 중심이 커서에 가장 가까운 적.
    ACNF_CharacterBase* FindEnemyUnderCursor(const APlayerController* PC, const ACNF_BattleManager* BM, const FVector2D& CursorScreenPos, float Padding)
    {
        if (!PC || !BM)
        {
            return nullptr;
        }

        ACNF_CharacterBase* Found = nullptr;
        float MinDistSq = TNumericLimits<float>::Max();

        for (const TObjectPtr<ACNF_CharacterBase>& Combatant : BM->Combatants)
        {
            ACNF_CharacterBase* Char = Combatant.Get();
            if (!Char || Char->GetTeamID() == 0 || !Char->IsAlive()) continue;

            FBox2D ScreenRect;
            if (!GetEnemyScreenRect(PC, Char, ScreenRect) || !ScreenRect.ExpandBy(Padding).IsInside(CursorScreenPos)) continue;

            const float DistSq = FVector2D::DistSquared(CursorScreenPos, ScreenRect.GetCenter());
            if (DistSq < MinDistSq)
            {
                MinDistSq = DistSq;
                Found = Char;
            }
        }
        return Found;
    }

    constexpr int32 NUM_ARROW_SEGMENTS = 14;

    void EnsureArrowWidgets(UCNF_DungeonWidget* Widget, UCanvasPanel* Canvas)
    {
        if (!Canvas) return;

        // 🛡️ 무효화된 약포인터(레벨 전환이나 재진입으로 파괴된 이전 위젯) 제거 및 부모 캔버스 일치 검증
        ArrowSegmentPool.RemoveAll([Canvas](const TWeakObjectPtr<UImage>& Ptr)
        {
            return !Ptr.IsValid() || Ptr->GetParent() != Canvas;
        });

        if (ArrowHeadImage.IsValid() && ArrowHeadImage->GetParent() != Canvas)
        {
            ArrowHeadImage = nullptr;
        }

        UTexture2D* DotTex = (Widget && Widget->ArrowDotTexture) ? Widget->ArrowDotTexture.Get() : nullptr;
        UTexture2D* HeadTex = (Widget && Widget->ArrowHeadTexture) ? Widget->ArrowHeadTexture.Get() : nullptr;
        const int32 DesiredSegments = Widget ? FMath::Clamp(Widget->NumArrowSegments, 4, 32) : NUM_ARROW_SEGMENTS;

        FSlateBrush DotBrush;
        if (DotTex)
        {
            DotBrush.SetResourceObject(DotTex);
            DotBrush.DrawAs = ESlateBrushDrawType::Image;
        }
        else
        {
            DotBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
            DotBrush.OutlineSettings.CornerRadii = FVector4(16.f, 16.f, 16.f, 16.f);
            DotBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
            DotBrush.TintColor = FSlateColor(FLinearColor::White);
        }

        while (ArrowSegmentPool.Num() < DesiredSegments)
        {
            UImage* Seg = NewObject<UImage>(Canvas);
            Seg->SetBrush(DotBrush);
            Seg->SetVisibility(ESlateVisibility::Collapsed);
            Canvas->AddChild(Seg);
            ArrowSegmentPool.Add(Seg);
        }

        // 동적으로 텍스처가 변경되었을 경우 브러시 갱신
        for (int32 i = 0; i < ArrowSegmentPool.Num(); ++i)
        {
            if (UImage* Seg = ArrowSegmentPool[i].Get())
            {
                if (Seg->GetBrush().GetResourceObject() != DotTex)
                {
                    Seg->SetBrush(DotBrush);
                }
            }
        }

        if (!ArrowHeadImage.IsValid())
        {
            UImage* Head = NewObject<UImage>(Canvas);
            if (HeadTex)
            {
                Head->SetBrushFromTexture(HeadTex, false);
            }
            else
            {
                FSlateBrush HeadBrush;
                HeadBrush.DrawAs = ESlateBrushDrawType::Box;
                HeadBrush.TintColor = FSlateColor(FLinearColor::White);
                Head->SetBrush(HeadBrush);
            }
            Head->SetVisibility(ESlateVisibility::Collapsed);
            Canvas->AddChild(Head);
            ArrowHeadImage = Head;
        }
        else if (UImage* Head = ArrowHeadImage.Get())
        {
            if (HeadTex && Head->GetBrush().GetResourceObject() != HeadTex)
            {
                Head->SetBrushFromTexture(HeadTex, false);
            }
        }
    }

    void HideTargetingArrow()
    {
        bTargetingArrowVisible = false;
        for (auto& Seg : ArrowSegmentPool)
        {
            if (UImage* Img = Seg.Get())
            {
                Img->SetVisibility(ESlateVisibility::Collapsed);
            }
        }
        if (UImage* Head = ArrowHeadImage.Get())
        {
            Head->SetVisibility(ESlateVisibility::Collapsed);
        }
    }

    void UpdateTargetingArrow(UCNF_DungeonWidget* Widget, ACNF_PlayerController* PC, const FVector2D& AbsCursorPos, UCanvasPanel* Canvas, ACNF_CharacterBase* TargetEnemy)
    {
        if (!Canvas || !ActiveTargetingCard.IsValid())
        {
            HideTargetingArrow();
            return;
        }

        EnsureArrowWidgets(Widget, Canvas);

        // 1. 시작점: 카드 상단 중앙 좌표
        const FGeometry& CardGeo = ActiveTargetingCard->GetCachedGeometry();
        const FVector2D CardTopAbs = CardGeo.GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 0.05f));

        // 2. Canvas Local 좌표계로 변환 (DPI 및 해상도 보정 완벽 일치)
        const FGeometry& CanvasGeo = Canvas->GetCachedGeometry();
        const FVector2D P0 = CanvasGeo.AbsoluteToLocal(CardTopAbs);
        FVector2D P3 = CanvasGeo.AbsoluteToLocal(AbsCursorPos);

        // 끝점: 기본적으로 마우스 커서를 부드럽게 계속 추적하여 멈추는 이질감을 없앰 (슬더스 원작 방식)
        // bSnapArrowToTarget이 true이거나 ArrowMagnetStrength > 0일 때만 적 중심 쪽으로 스냅/유도
        if (TargetEnemy && PC)
        {
            const bool bSnap = Widget ? Widget->bSnapArrowToTarget : false;
            const float MagnetStrength = Widget ? FMath::Clamp(Widget->ArrowMagnetStrength, 0.0f, 1.0f) : 0.0f;

            if (bSnap || MagnetStrength > 0.0f)
            {
                FVector2D EnemyScreenPos;
                if (PC->ProjectWorldLocationToScreen(TargetEnemy->GetActorLocation(), EnemyScreenPos, true))
                {
                    FVector2D EnemyLocalPos;
                    USlateBlueprintLibrary::ScreenToWidgetLocal(PC->GetWorld(), CanvasGeo, EnemyScreenPos, EnemyLocalPos, false);
                    if (bSnap)
                    {
                        P3 = EnemyLocalPos;
                    }
                    else
                    {
                        P3 = FMath::Lerp(P3, EnemyLocalPos, MagnetStrength);
                    }
                }
            }
        }

        const FVector2D Delta = P3 - P0;
        const float Dist = Delta.Size();

        // 4. 3차 베지어 제어점 (자연스럽게 위로 솟아오르는 곡선 아치)
        const float ArcMin = Widget ? Widget->ArrowArcHeightMin : 150.0f;
        const float ArcMax = Widget ? Widget->ArrowArcHeightMax : 420.0f;
        const float ArcHeight = FMath::Clamp(FMath::Abs(Delta.Y) * 0.45f + 120.f, ArcMin, ArcMax);
        const FVector2D P1 = P0 + FVector2D(Delta.X * 0.15f, -ArcHeight * 0.85f);
        const FVector2D P2 = P3 + FVector2D(-Delta.X * 0.15f, -ArcHeight * 0.35f);

        const bool bLockedOn = (TargetEnemy != nullptr);
        // 적 타겟 조준 시: 네온 레드/오렌지(공격 락온), 일반 조준 시: 사이버 네온 시안
        const FLinearColor DefaultCol = Widget ? Widget->ArrowDefaultColor : FLinearColor(0.0f, 0.85f, 1.0f, 1.0f);
        const FLinearColor LockedOnCol = Widget ? Widget->ArrowLockedOnColor : FLinearColor(1.0f, 0.22f, 0.08f, 1.0f);
        const FLinearColor BaseColor = bLockedOn ? LockedOnCol : DefaultCol;

        const int32 SegmentsCount = Widget ? FMath::Clamp(Widget->NumArrowSegments, 4, 32) : NUM_ARROW_SEGMENTS;
        const float MinDot = Widget ? Widget->ArrowMinDotSize : 8.0f;
        const float MaxDot = Widget ? Widget->ArrowMaxDotSize : 24.0f;

        // 5. 점선 세그먼트 (카드에서 마우스로 갈수록 점진적 확대)
        for (int32 i = 0; i < SegmentsCount; ++i)
        {
            if (i >= ArrowSegmentPool.Num()) break;
            UImage* Seg = ArrowSegmentPool[i].Get();
            if (!Seg) continue;

            const float T = (float)(i + 1) / (float)(SegmentsCount + 1);
            const float U = 1.0f - T;

            const FVector2D Pt = (U * U * U) * P0 + (3.f * U * U * T) * P1 + (3.f * U * T * T) * P2 + (T * T * T) * P3;
            const float DotSize = FMath::Lerp(MinDot, MaxDot, T);
            const float Alpha = FMath::Lerp(0.35f, 0.95f, T);

            if (UCanvasPanelSlot* SegSlot = Cast<UCanvasPanelSlot>(Seg->Slot))
            {
                SegSlot->SetAnchors(FAnchors(0.f, 0.f));
                SegSlot->SetAlignment(FVector2D(0.5f, 0.5f));
                SegSlot->SetPosition(Pt);
                SegSlot->SetSize(FVector2D(DotSize, DotSize));
                SegSlot->SetZOrder(200 + i);
            }

            FLinearColor SegColor = BaseColor;
            SegColor.A = Alpha;
            Seg->SetColorAndOpacity(SegColor);
            Seg->SetVisibility(ESlateVisibility::HitTestInvisible);
        }

        // 혹시 풀에 더 많은 세그먼트가 남아있다면 숨김 처리
        for (int32 i = SegmentsCount; i < ArrowSegmentPool.Num(); ++i)
        {
            if (UImage* ExtraSeg = ArrowSegmentPool[i].Get())
            {
                ExtraSeg->SetVisibility(ESlateVisibility::Collapsed);
            }
        }

        // 6. 화살촉 머리 (Arrow Head)
        if (UImage* Head = ArrowHeadImage.Get())
        {
            const FVector2D Tangent = (Dist > 10.f) ? (P3 - P2) : FVector2D(0.f, -1.f);
            const float AngleRad = FMath::Atan2(Tangent.Y, Tangent.X);
            const float AngleDeg = FMath::RadiansToDegrees(AngleRad);

            const float HeadDefaultSize = Widget ? Widget->ArrowHeadSize : 38.0f;
            const float HeadLockedSize = Widget ? Widget->ArrowHeadLockedOnSize : 46.0f;
            const float HeadSize = bLockedOn ? HeadLockedSize : HeadDefaultSize;

            if (UCanvasPanelSlot* HeadSlot = Cast<UCanvasPanelSlot>(Head->Slot))
            {
                HeadSlot->SetAnchors(FAnchors(0.f, 0.f));
                HeadSlot->SetAlignment(FVector2D(0.5f, 0.5f));
                HeadSlot->SetPosition(P3);
                HeadSlot->SetSize(FVector2D(HeadSize, HeadSize));
                HeadSlot->SetZOrder(300);
            }

            Head->SetRenderTransformAngle(AngleDeg);
            Head->SetColorAndOpacity(BaseColor);
            Head->SetVisibility(ESlateVisibility::HitTestInvisible);
        }
    }
}

void UCNF_DungeonWidget::BorrowStatusBar(UUserWidget* HostWidget)
{
    if (!StatusBar)
    {
        return;
    }

    // 처음 빌려주는 시점의 부모를 "원래 자리"로 기억해둔다. RemoveFromParent 이후엔 GetParent()가
    // nullptr이 되어 더 이상 알아낼 수 없으므로 반드시 옮기기 전에 캐싱해야 한다.
    if (!StatusBarHomeParent.IsValid())
    {
        StatusBarHomeParent = Cast<UPanelWidget>(StatusBar->GetParent());
    }

    // "지금 빌려간 주체"는 뷰포트에 이미 떠 있는지와 무관하게 항상 최신으로 갱신한다. 그래야
    // 이전 화면(A)이 페이드아웃 등으로 반납을 미루는 사이 다음 화면(B)이 먼저 빌려갔을 때, A의
    // 뒤늦은 반납 호출이 "지금 주인은 B"라는 걸 알고 무시할 수 있다.
    StatusBarCurrentBorrower = HostWidget;

    if (StatusBar->IsInViewport())
    {
        return; // 이미 떠 있음 - 주인만 갱신하고 중복으로 다시 띄울 필요는 없음
    }

    // HostWidget(상점/휴식터/이벤트/지도 선택 등)의 위젯 트리 안에 자식으로 끼워 넣지 않고,
    // 화면 최상단에 완전히 독립적인 뷰포트 오버레이로 띄운다. 트리 안에 넣으면 그 화면이 자기
    // 콘텐츠를 다시 그리며 패널을 ClearChildren() 할 때 상태바까지 같이 지워져버리는 문제가 있었다.
    StatusBar->RemoveFromParent();
    StatusBar->AddToViewport(ZOrder_BorrowedStatusBar);

    // 주의: SetPositionInViewport/SetDesiredSizeInViewport는 내부적으로 Anchors를 (0,0)(단일
    // 지점, Stretch 아님)으로 리셋해버린다(UGameViewportSubsystem::SetWidgetSlotPosition/
    // SetWidgetSlotDesiredSize). 그래서 Stretch 앵커를 적용하는 SetAnchorsInViewport는 반드시
    // 이 둘보다 "나중에" 호출해야 한다 - 먼저 호출하면 바로 덮어써져 사라진다.
    StatusBar->SetPositionInViewport(FVector2D(0.f, 0.f), false);
    StatusBar->SetDesiredSizeInViewport(FVector2D(0.f, 80.f)); // Stretch 상태에서는 Right/Bottom 여백으로 쓰임
    StatusBar->SetAnchorsInViewport(FAnchors(0.f, 0.f, 1.f, 0.f)); // Top-Stretch (가로 100%)
    StatusBar->SetAlignmentInViewport(FVector2D(0.f, 0.f));

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] BorrowStatusBar: StatusBar를 뷰포트 오버레이로 띄움 (요청: %s)"),
        HostWidget ? *HostWidget->GetName() : TEXT("Unknown"));
}

void UCNF_DungeonWidget::ReclaimStatusBar(UUserWidget* HostWidget)
{
    UPanelWidget* HomeParent = StatusBarHomeParent.Get();
    if (!StatusBar || !HomeParent)
    {
        return;
    }

    // 지금 실제로 빌려간 주체가 호출자와 다르면(그 사이 다른 화면이 먼저 다시 빌려갔으면) 이
    // 반납 호출은 무시한다 - 안 그러면 늦게 들어온 반납이 새 주인의 상태바를 가로채가버린다.
    if (StatusBarCurrentBorrower.IsValid() && StatusBarCurrentBorrower.Get() != HostWidget)
    {
        UE_LOG(LogCNF, Verbose, TEXT("[DungeonWidget] ReclaimStatusBar: %s의 반납 요청 무시 (현재 주인: %s)"),
            HostWidget ? *HostWidget->GetName() : TEXT("Unknown"), *StatusBarCurrentBorrower.Get()->GetName());
        return;
    }

    StatusBarCurrentBorrower = nullptr;

    if (!StatusBar->IsInViewport())
    {
        return; // 뷰포트에 떠 있지 않다면 이미 제자리(또는 애초에 빌려간 적 없음)
    }

    StatusBar->RemoveFromParent();
    if (UPanelSlot* NewSlot = HomeParent->AddChild(StatusBar))
    {
        DockStatusBarToTop(NewSlot);
    }

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] ReclaimStatusBar: StatusBar를 원래 자리로 복귀"));
}

void UCNF_DungeonWidget::DockStatusBarToTop(UPanelSlot* TargetSlot) const
{
    if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(TargetSlot))
    {
        CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f)); // Top-Stretch (가로 100%)
        CanvasSlot->SetOffsets(FMargin(0.0f, 0.0f, 0.0f, 80.0f)); // Left:0, Top:0, Right:0, Bottom/Height:80
        CanvasSlot->SetAlignment(FVector2D(0.0f, 0.0f));
        CanvasSlot->SetZOrder(100);
    }
    else if (UOverlaySlot* OverlaySlotPtr = Cast<UOverlaySlot>(TargetSlot))
    {
        OverlaySlotPtr->SetHorizontalAlignment(HAlign_Fill);
        OverlaySlotPtr->SetVerticalAlignment(VAlign_Top);
    }
}

void UCNF_DungeonWidget::SetCombatHUDVisibility(bool bVisible)
{
    const ESlateVisibility TargetVisibility = bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
    const ESlateVisibility HitTestVisibility = bVisible ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed;

    if (CardHandCanvas)
    {
        CardHandCanvas->SetVisibility(HitTestVisibility);
    }
    if (EndTurnButton)
    {
        EndTurnButton->SetVisibility(TargetVisibility);
    }
    if (CardDropZone)
    {
        CardDropZone->SetVisibility(TargetVisibility);
    }
    if (CostText)
    {
        CostText->SetVisibility(HitTestVisibility);
    }
    if (DeckCountText)
    {
        DeckCountText->SetVisibility(HitTestVisibility);
    }
    if (DeckReturnCountText)
    {
        DeckReturnCountText->SetVisibility(HitTestVisibility);
    }
    if (Btn_DrawPile)
    {
        Btn_DrawPile->SetVisibility(TargetVisibility);
    }
    if (Btn_DiscardPile)
    {
        Btn_DiscardPile->SetVisibility(TargetVisibility);
    }
    if (Btn_MasterDeck)
    {
        Btn_MasterDeck->SetVisibility(TargetVisibility);
    }
    if (Btn_ExhaustPile)
    {
        Btn_ExhaustPile->SetVisibility(TargetVisibility);
    }
}

void UCNF_DungeonWidget::NativeConstruct()
{
    Super::NativeConstruct();

    ActiveDungeonWidgetInstance = this;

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
                ManaAttributeDelegateHandle = ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetManaAttribute())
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
    

    // 5. 덱/버림카드/마스터덱/소멸덱 조회 버튼 바인딩
    if (Btn_DrawPile)    Btn_DrawPile->OnClicked.AddUniqueDynamic(this, &UCNF_DungeonWidget::OpenDrawPileView);
    if (Btn_DiscardPile) Btn_DiscardPile->OnClicked.AddUniqueDynamic(this, &UCNF_DungeonWidget::OpenDiscardPileView);
    if (Btn_MasterDeck)  Btn_MasterDeck->OnClicked.AddUniqueDynamic(this, &UCNF_DungeonWidget::OpenMasterDeckView);
    if (Btn_ExhaustPile) Btn_ExhaustPile->OnClicked.AddUniqueDynamic(this, &UCNF_DungeonWidget::OpenExhaustPileView);

    // 6. 오토 전투 토글 버튼 (선택 바인딩 - WBP에 "AutoBattleButton"이 있으면 자동 연결)
    if (AutoBattleButton)
    {
        AutoBattleButton->OnClicked.AddUniqueDynamic(this, &UCNF_DungeonWidget::OnAutoBattleButtonClicked);
    }

    RefreshHandUI();

    // 전투 카메라가 레터박스로 캡핑하는 영역(최대 21:9)과 화면상 위치/크기를 맞춘다.
    ApplyLetterboxSafeArea();
    FViewport::ViewportResizedEvent.AddUObject(this, &UCNF_DungeonWidget::HandleViewportResized);

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] NativeConstruct 완료"));
}


void UCNF_DungeonWidget::NativeDestruct()
{
    StopAutoPlayTimers();

    // 🎯 슬더스 스타일 타겟팅 화살표 위젯 풀 안전 정리
    for (auto& Seg : ArrowSegmentPool)
    {
        if (UImage* Img = Seg.Get())
        {
            Img->RemoveFromParent();
        }
    }
    ArrowSegmentPool.Empty();
    if (UImage* Head = ArrowHeadImage.Get())
    {
        Head->RemoveFromParent();
    }
    ArrowHeadImage = nullptr;
    ActiveTargetingCard = nullptr;

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(PendingPlayedEffectTimerHandle);
        World->GetTimerManager().ClearTimer(PendingPlayConfirmTimeoutHandle);
    }
    if (UCNF_CardWidget* Ghost = PendingPlayedEffectGhost.Get())
    {
        Ghost->RemoveFromParent();
    }
    PendingPlayedEffectGhost = nullptr;
    if (AutoBattleButton) AutoBattleButton->OnClicked.RemoveDynamic(this, &UCNF_DungeonWidget::OnAutoBattleButtonClicked);

    if (EndTurnButton) EndTurnButton->OnClicked.RemoveDynamic(this, &UCNF_DungeonWidget::OnEndTurnButtonClicked);
    if (CardDropZone) CardDropZone->OnCardDroppedInZone.RemoveDynamic(this, &UCNF_DungeonWidget::HandleCardDroppedInZone);

    if (Btn_DrawPile)    Btn_DrawPile->OnClicked.RemoveDynamic(this, &UCNF_DungeonWidget::OpenDrawPileView);
    if (Btn_DiscardPile) Btn_DiscardPile->OnClicked.RemoveDynamic(this, &UCNF_DungeonWidget::OpenDiscardPileView);
    if (Btn_MasterDeck)  Btn_MasterDeck->OnClicked.RemoveDynamic(this, &UCNF_DungeonWidget::OpenMasterDeckView);
    if (Btn_ExhaustPile) Btn_ExhaustPile->OnClicked.RemoveDynamic(this, &UCNF_DungeonWidget::OpenExhaustPileView);

    if (APlayerController* PC = GetOwningPlayer())
    {
        if (APawn* Pawn = PC->GetPawn())
        {
            if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(Pawn))
            {
                if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
                {
                    DeckComp->OnCardDrawn.RemoveDynamic(this, &UCNF_DungeonWidget::OnCardStateChanged);
                    DeckComp->OnCardDiscarded.RemoveDynamic(this, &UCNF_DungeonWidget::OnCardStateChanged);
                    DeckComp->OnCardExhausted.RemoveDynamic(this, &UCNF_DungeonWidget::OnCardStateChanged);
                }

                if (ManaAttributeDelegateHandle.IsValid())
                {
                    if (UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent())
                    {
                        ASC->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetManaAttribute())
                            .Remove(ManaAttributeDelegateHandle);
                    }
                    ManaAttributeDelegateHandle.Reset();
                }
            }
        }
    }

    if (CachedBattleManager.IsValid())
    {
        CachedBattleManager->OnBattleFinished.RemoveDynamic(this, &UCNF_DungeonWidget::HandleBattleFinished);
        CachedBattleManager->OnTurnChanged.RemoveDynamic(this, &UCNF_DungeonWidget::HandleTurnChanged);
        CachedBattleManager.Reset();
    }

    if (EnemyIntentDescription)
    {
        EnemyIntentDescription->RemoveFromParent();
        EnemyIntentDescription = nullptr;
    }
    CurrentHoveredEnemy = nullptr;

    if (ActiveDungeonWidgetInstance.Get() == this)
    {
        ActiveDungeonWidgetInstance = nullptr;
    }

    FViewport::ViewportResizedEvent.RemoveAll(this);

    Super::NativeDestruct();
}

void UCNF_DungeonWidget::HandleViewportResized(FViewport* Viewport, uint32 Unused)
{
    ApplyLetterboxSafeArea();
}

// 전투 카메라(있으면 그 MaxAspectRatio, 없으면 FallbackMaxAspectRatio)를 기준으로, 이 위젯이
// 뷰포트 안에서 중앙 정렬로 차지할 영역(최대 21:9)을 계산해 적용한다.
void UCNF_DungeonWidget::ApplyLetterboxSafeArea()
{
    float MaxAspectRatio = FallbackMaxAspectRatio;

    if (ACNF_GameMode* GM = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(this)))
    {
        if (ACNF_BattleCamera* BattleCamera = GM->GetBattleCameraActor())
        {
            MaxAspectRatio = BattleCamera->GetMaxAspectRatio();
        }
    }

    // GetViewportSize는 실제 물리 픽셀 크기를 반환한다(ACNF_BattleCamera가 FViewport::GetSizeXY()로
    // 구하는 값과 동일) - 카메라와 정확히 같은 기준으로 비율을 계산하기 위해 이 값을 쓴다.
    const FVector2D RawViewportSize = UWidgetLayoutLibrary::GetViewportSize(this);
    if (RawViewportSize.Y <= 0.f)
    {
        return;
    }

    const float CurrentAspectRatio = RawViewportSize.X / RawViewportSize.Y;

    FVector2D SafeSize = RawViewportSize;
    if (CurrentAspectRatio > MaxAspectRatio)
    {
        // 화면이 카메라의 레터박스 한계보다 넓다 - 세로는 그대로, 가로만 그 비율만큼으로 줄여서
        // 카메라가 실제로 그려주는 영역과 정확히 겹치게 한다.
        SafeSize.X = RawViewportSize.Y * MaxAspectRatio;
    }

    // SetPositionInViewport/SetDesiredSizeInViewport가 실제로 쓰는 좌표계는 DPI 스케일을 나눈
    // "로컬" 픽셀이다. SetPositionInViewport는 bRemoveDPIScale=true로 넘기면 알아서 나눠주지만
    // SetDesiredSizeInViewport에는 그런 옵션이 없어 크기는 직접 나눠줘야 한다 - 그래서 위치도
    // 같은 방식(직접 나눔)으로 통일해 둘이 서로 어긋나지 않게 한다.
    const float DPIScale = UWidgetLayoutLibrary::GetViewportScale(this);
    const FVector2D LocalViewportSize = (DPIScale > 0.f) ? (RawViewportSize / DPIScale) : RawViewportSize;
    const FVector2D LocalSafeSize = (DPIScale > 0.f) ? (SafeSize / DPIScale) : SafeSize;

    // Anchors는 Position/Size를 설정하는 순간 내부적으로 (0,0)으로 재설정되므로 따로 지정할
    // 필요가 없다 - Alignment(0.5, 0.5) + Position(뷰포트 중앙) 조합만으로 중앙 정렬이 완성된다.
    SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
    SetPositionInViewport(LocalViewportSize * 0.5f, false);
    SetDesiredSizeInViewport(LocalSafeSize);
}

void UCNF_DungeonWidget::OpenCardListPopup(ECNF_CardListViewMode ViewMode)
{
    TSubclassOf<UCNF_CardListPopupUI> UseClass = CardListPopupClass;
    if (!UseClass)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] CardListPopupClass가 null입니다! 기본 C++ 클래스로 폴백합니다."));
        UseClass = UCNF_CardListPopupUI::StaticClass();
    }

    ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer());
    ACNF_CharacterBase* PlayerChar = PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
    UCNF_DeckComponent* DeckComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_DeckComponent>() : nullptr;

    if (!DeckComp)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] OpenCardListPopup 스킵: DeckComponent를 찾지 못함"));
        return;
    }

    TArray<FName> TargetIDs;
    switch (ViewMode)
    {
    case ECNF_CardListViewMode::MasterDeck:
        TargetIDs = DeckComp->MasterDeck;
        break;
    case ECNF_CardListViewMode::DrawPile:
        TargetIDs = DeckComp->Deck;
        break;
    case ECNF_CardListViewMode::DiscardPile:
        TargetIDs = DeckComp->DiscardPile;
        break;
    case ECNF_CardListViewMode::ExhaustPile:
        TargetIDs = DeckComp->ExhaustPile;
        break;
    }

    // ⭐️ 기존 카드 목록 팝업이 이미 열려있는 경우: 같은 모드면 토글 닫기, 다른 모드면 내용만 갱신 (중복 스택 생성 방어)
    TArray<UUserWidget*> ActivePopups;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), ActivePopups, UCNF_CardListPopupUI::StaticClass(), false);
    for (UUserWidget* Widget : ActivePopups)
    {
        if (Widget && Widget->IsInViewport() && Widget->IsVisible())
        {
            if (UCNF_CardListPopupUI* ExistingPopup = Cast<UCNF_CardListPopupUI>(Widget))
            {
                if (ExistingPopup->GetCurrentViewMode() == ViewMode)
                {
                    ExistingPopup->ClosePopup();
                    return;
                }
                else
                {
                    ExistingPopup->SetupCardListView(ViewMode, TargetIDs, DeckComp->CardDataTable);
                    return;
                }
            }
        }
    }

    UCNF_CardListPopupUI* Popup = CreateWidget<UCNF_CardListPopupUI>(this, UseClass);
    if (Popup)
    {
        Popup->AddToViewport(100);
        Popup->SetupCardListView(ViewMode, TargetIDs, DeckComp->CardDataTable);
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] OpenCardListPopup 성공: ViewMode=%d, 카드 %d장"), (int32)ViewMode, TargetIDs.Num());
    }
}

void UCNF_DungeonWidget::OpenMasterDeckView()  { OpenCardListPopup(ECNF_CardListViewMode::MasterDeck); }
void UCNF_DungeonWidget::OpenDrawPileView()    { OpenCardListPopup(ECNF_CardListViewMode::DrawPile); }
void UCNF_DungeonWidget::OpenDiscardPileView() { OpenCardListPopup(ECNF_CardListViewMode::DiscardPile); }
void UCNF_DungeonWidget::OpenExhaustPileView() { OpenCardListPopup(ECNF_CardListViewMode::ExhaustPile); }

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

        // WBP_Card를 직접 고치지 않고 여기서 손패 카드 크기를 일괄 조절할 수 있게 한다.
        NewCard->SetCardVisualSize(HandCardSize);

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

        // Slate 위젯을 사전에 동기 생성하여 Slate ConstraintCanvas Ensure 에러 차단!
        NewCard->TakeWidget();

        if (UCanvasPanelSlot* CanvasSlot = CardHandCanvas->AddChildToCanvas(NewCard))
        {
            CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f));
            CanvasSlot->SetAlignment(FVector2D(0.5f, 1.0f));
            CanvasSlot->SetPosition(FVector2D(0.0f, 0.0f));
            CanvasSlot->SetAutoSize(true);
        }
        else
        {
            UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] DrawCardFromDeck: AddChildToCanvas 실패 (CardID=%s)"),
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

void UCNF_DungeonWidget::OnLanguageRefreshed_Implementation()
{
    // 손패 카드 이름/설명 다시 그림.
    RefreshHandUI();

    // 캐시된 호버 대상을 초기화해 적 의도 설명을 강제로 다시 렌더링한다.
    CurrentHoveredEnemy = nullptr;
    UpdateEnemyIntentDescription();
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
                if (CurrentHoveredCard == Extra)
                {
                    CurrentHoveredCard = nullptr;
                }
                Extra->OnCardHoverStarted.RemoveAll(this);
                Extra->OnCardHoverEnded.RemoveAll(this);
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
        // 🎯 슬더스 스타일 타겟팅 카드는 중앙 상단에 고정되므로 부채꼴 계산에서 제외하여 나머지 카드가 자연스럽게 모이도록 함
        if (CardWidget && CardWidget->GetVisibility() != ESlateVisibility::Collapsed && CardWidget != ActiveTargetingCard.Get())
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

        // Y 위치: Offset의 제곱에 비례하여 아래로 내려감 (부채꼴의 곡선 형태) + HandBaseYOffset 보정
        const float TargetY = (FMath::Abs(Offset) * FMath::Abs(Offset) * CurveStrength) + HandBaseYOffset;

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

void UCNF_DungeonWidget::HandleCardDroppedInZone(UCNF_CardWidget* DroppedCard, FVector2D DropScreenPosition)
{
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDroppedInZone 시작"));

    // 🎯 슬더스 스타일 타겟팅 화살표 및 카드 상태 정리
    HideTargetingArrow();
    if (ActiveTargetingCard.IsValid())
    {
        if (UCanvasPanelSlot* TargetCardSlot = Cast<UCanvasPanelSlot>(ActiveTargetingCard->Slot))
        {
            TargetCardSlot->SetZOrder(0);
        }
        ActiveTargetingCard = nullptr;
    }

    // CardDropZone 이 카드 위젯이라는 것까진 확인해서 넘겨주지만, 우리 손패(CardHandCanvas)에서
    // 나온 카드가 맞는지는 여기서 한 번 더 검증한다.
    if (!DroppedCard || !CardHandCanvas || !CardHandCanvas->HasChild(DroppedCard))
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] HandleCardDroppedInZone: 카드 위젯이 아니거나 CardHandCanvas의 자식이 아님 - 무시"));
        return;
    }

    // 🔇 침묵 봉인(bIsSilenceLocked) 검사: 이번 턴에 이미 다른 침묵 카드를 사용했으면 시전 불가능!
    if (DroppedCard->bIsSilenceLocked)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] 카드 시전 차단: 침묵 연쇄 봉인 상태 (이미 이번 턴에 다른 침묵 카드를 사용함)"));
        DroppedCard->PlayReturnToHandAnimation();
        HandleCardDragEnded();
        return;
    }

    // 🔇 침묵 카드를 시전한 경우 ➔ 남아있는 다른 침묵 카드들 연쇄 봉인 트리거!
    if (DroppedCard->bIsSilenced)
    {
        HandleSilencedCardPlayed(DroppedCard);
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
            if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
            {
                TargetChar = BM->GetDefaultEnemyTarget();
            }
        }

        // 서버 확인(OnCardStateChanged)이 오면 PlayUsedEffect를 재생할 수 있도록 "RPC를 보내기 전에"
        // 미리 추적해둔다. 리슨 서버 호스트/스탠드얼론처럼 이 클라이언트가 이미 서버 권한을 갖고 있는
        // 경우 Server RPC가 네트워크를 타지 않고 즉시 동기 실행되므로, RPC 호출 이후에 세팅하면
        // 그 사이에 확인이 먼저 도착해버려 항상 놓치게 된다. 확인이 끝내 안 오면(거절)
        // PendingPlayConfirmTimeout 후 스스로 정리된다.
        PendingPlayedCardWidget = DroppedCard;
        PendingPlayedCardID = DroppedCard->CardID;
        PendingPlayedDropPosition = DropScreenPosition;
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().SetTimer(PendingPlayConfirmTimeoutHandle, this,
                &UCNF_DungeonWidget::ClearPendingPlayedCard, PendingPlayConfirmTimeout, false);
        }

        // 손패 인덱스와 ExpectedCardID를 함께 넘겨 실제 Ability 실행 요청 (네트워크 인덱스 꼬임 완전 차단)
        PC->Server_PlayCardAbility(DroppedCard->HandIndex, TargetChar, DroppedCard->CardID);
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDroppedInZone: Server_PlayCardAbility 요청 전송 (HandIndex=%d, CardID=%s, Target=%s)"),
            DroppedCard->HandIndex, *DroppedCard->CardID.ToString(), TargetChar ? *TargetChar->GetName() : TEXT("None"));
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
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] OnCardStateChanged: CardID=%s"), *CardID.ToString());

    // 방금 드롭존에 드롭해 확인을 기다리던 그 카드가 맞는지 확인한다. 맞으면 RefreshHandUI로
    // 위젯이 relabel/제거되기 전에 먼저 사용 이펙트를 재생하고, 그 이펙트가 끝난 뒤에야
    // 실제 손패 갱신을 진행한다(그래야 이펙트가 엉뚱한 카드 위에서 재생되지 않는다).
    if (UCNF_CardWidget* PendingCard = PendingPlayedCardWidget.Get())
    {
        if (CardID == PendingPlayedCardID && CardHandCanvas && CardHandCanvas->HasChild(PendingCard))
        {
            PendingPlayedCardWidget = nullptr;
            PendingPlayedCardID = NAME_None;

            if (UWorld* World = GetWorld())
            {
                World->GetTimerManager().ClearTimer(PendingPlayConfirmTimeoutHandle);
            }

            UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] OnCardStateChanged: 사용 확정 카드(%s) 확인 - 이펙트 재생 후 %.2f초 뒤 RefreshHandUI"),
                *CardID.ToString(), CardUsedEffectDuration);

            // 실제 손패 위젯(PendingCard)은 건드리지 않는다(계속 Collapsed로 두고 RefreshHandUI가
            // 평소대로 relabel/제거하게 둔다). 대신 "놓은 자리"에 별도의 카드 복제본(고스트)을 만들어
            // 그것만 드롭존 중앙으로 날아가며 사라지게 한다 - 실제 손패 부채꼴 배치와 완전히 무관.
            if (CardHandCanvas)
            {
                // 🛡️ 빠른 연속 카드 시전(오토 배틀 또는 연타) 시 이전 고스트가 캔버스에 영구 잔류/누수되는 결함 원천 차단
                if (UCNF_CardWidget* OldGhost = PendingPlayedEffectGhost.Get())
                {
                    OldGhost->RemoveFromParent();
                    PendingPlayedEffectGhost.Reset();
                }

                if (UCNF_CardWidget* Ghost = CreateWidget<UCNF_CardWidget>(GetOwningPlayer(), PendingCard->GetClass()))
                {
                    Ghost->CardID = CardID;
                    Ghost->SetCardVisualSize(HandCardSize);
                    if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
                    {
                        Ghost->UpdateCardUI(GI->GetCardDataTable());
                    }
                    Ghost->TakeWidget();

                    if (UCanvasPanelSlot* GhostSlot = CardHandCanvas->AddChildToCanvas(Ghost))
                    {
                        const FVector2D LocalDropPos = CardHandCanvas->GetCachedGeometry().AbsoluteToLocal(PendingPlayedDropPosition);
                        GhostSlot->SetAnchors(FAnchors(0.f, 0.f));
                        GhostSlot->SetAlignment(FVector2D(0.5f, 0.5f));
                        GhostSlot->SetAutoSize(true);
                        GhostSlot->SetPosition(LocalDropPos);
                        GhostSlot->SetZOrder(1000);
                    }

                    Ghost->PlayUsedEffect(ComputeDropToZoneCenterLocalDelta(PendingPlayedDropPosition));
                    PendingPlayedEffectGhost = Ghost;
                }
            }

            if (UWorld* World = GetWorld())
            {
                World->GetTimerManager().SetTimer(PendingPlayedEffectTimerHandle, this,
                    &UCNF_DungeonWidget::CommitDeferredHandRefresh, FMath::Max(0.05f, CardUsedEffectDuration), false);
            }
            return;
        }

        // 다른 카드의 상태 변화(예: 관련 없는 버림/소멸)가 먼저 도착한 경우 - pending 추적을 정리하고 평소대로 진행.
        PendingPlayedCardWidget = nullptr;
        PendingPlayedCardID = NAME_None;
    }

    RefreshHandUI();
}

void UCNF_DungeonWidget::CommitDeferredHandRefresh()
{
    HideTargetingArrow();
    ActiveTargetingCard = nullptr;

    if (UCNF_CardWidget* Ghost = PendingPlayedEffectGhost.Get())
    {
        Ghost->RemoveFromParent();
    }
    PendingPlayedEffectGhost = nullptr;

    RefreshHandUI();
}

void UCNF_DungeonWidget::ClearPendingPlayedCard()
{
    PendingPlayedCardWidget = nullptr;
    PendingPlayedCardID = NAME_None;
}

FVector2D UCNF_DungeonWidget::ComputeDropToZoneCenterLocalDelta(const FVector2D& DropAbsolutePosition) const
{
    if (!CardDropZone || !CardHandCanvas)
    {
        return FVector2D::ZeroVector;
    }

    const FGeometry& CanvasGeo = CardHandCanvas->GetCachedGeometry();
    const FGeometry& ZoneGeo = CardDropZone->GetCachedGeometry();
    const FVector2D ZoneAbsCenter = ZoneGeo.GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 0.5f));

    // 고스트는 이번 프레임에 막 생성되어 자체 지오메트리가 아직 없을 수 있으므로, 대신 이미
    // 유효한 CardHandCanvas 기준으로 델타를 구한다. 고스트가 그 캔버스의 직계 자식이라 좌표계가 같다.
    return CanvasGeo.AbsoluteToLocal(ZoneAbsCenter) - CanvasGeo.AbsoluteToLocal(DropAbsolutePosition);
}

// ─── 오토 전투 (Auto-Battle) ─────────────────────────────────────────────────

void UCNF_DungeonWidget::SetAutoBattleEnabled(bool bEnabled)
{
    if (bAutoBattleEnabled == bEnabled)
    {
        return;
    }

    bAutoBattleEnabled = bEnabled;
    OnAutoBattleToggled(bEnabled); // 버튼 하이라이트/텍스트 등 시각 연출은 WBP에 위임

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 오토 전투 %s"), bEnabled ? TEXT("ON") : TEXT("OFF"));

    if (bEnabled)
    {
        // 지금이 내 턴이면 바로 자동 진행 시작.
        ACNF_BattleManager* BM = ACNF_BattleManager::Get(this);
        if (BM && BM->IsPlayerTurn())
        {
            AutoPlayCardsThisTurn = 0;
            if (UWorld* World = GetWorld())
            {
                World->GetTimerManager().SetTimer(AutoPlayStepTimerHandle, this,
                    &UCNF_DungeonWidget::AutoPlayStep, AutoPlayBetweenCardsDelay, false);
            }
        }
    }
    else
    {
        StopAutoPlayTimers();
    }
}

void UCNF_DungeonWidget::OnAutoBattleButtonClicked()
{
    ToggleAutoBattle();
}

void UCNF_DungeonWidget::TickAutoBattleRing(float InDeltaTime)
{
    if (!AutoBattleRing)
    {
        return;
    }

    if (bAutoBattleEnabled)
    {
        // 오토 전투 ON: 링을 매 프레임 회전(안쪽 코어는 별도 위젯이라 고정 유지).
        AutoBattleRingAngle = FMath::Fmod(AutoBattleRingAngle + AutoBattleRingSpinSpeed * InDeltaTime, 360.f);
        AutoBattleRing->SetRenderTransformAngle(AutoBattleRingAngle);
    }
    else if (!FMath::IsNearlyZero(AutoBattleRingAngle))
    {
        // OFF: 0도로 정지(1회만 리셋).
        AutoBattleRingAngle = 0.f;
        AutoBattleRing->SetRenderTransformAngle(0.f);
    }
}

void UCNF_DungeonWidget::StopAutoPlayTimers()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(AutoPlayStepTimerHandle);
        World->GetTimerManager().ClearTimer(AutoPlayCommitTimerHandle);
    }
    AutoPlayPendingCard.Reset();
}

FCNF_AutoPlayDecision UCNF_DungeonWidget::DecideNextAutoPlay() const
{
    // ── A안 기본 전략: "지금 낼 수 있는 카드 중 코스트가 가장 높은 카드"를 고른다. ──
    // 전략을 바꾸려면 이 함수만 갈아끼우면 된다. (CanAutoPlayCard / GetCardEffectiveCost 재사용 가능)
    FCNF_AutoPlayDecision Decision;

    int32 BestIndex = INDEX_NONE;
    int32 BestCost = -1;

    for (int32 i = 0; i < ActiveCardWidgets.Num(); ++i)
    {
        UCNF_CardWidget* Card = ActiveCardWidgets[i];
        if (!CanAutoPlayCard(Card))
        {
            continue;
        }

        const int32 Cost = GetCardEffectiveCost(Card);
        if (Cost > BestCost) // 코스트 높은 순 우선
        {
            BestCost = Cost;
            BestIndex = i;
        }
    }

    if (BestIndex != INDEX_NONE)
    {
        Decision.bShouldPlay = true;
        Decision.CardWidgetIndex = BestIndex;
        Decision.Target = nullptr; // 기본 타겟 자동 (체력 최저 적)
    }
    return Decision;
}

void UCNF_DungeonWidget::AutoPlayStep()
{
    if (!bAutoBattleEnabled)
    {
        return;
    }

    // 내 턴이 아니면 대기(턴이 돌아오면 HandleTurnChanged가 다시 시작한다).
    ACNF_BattleManager* BM = ACNF_BattleManager::Get(this);
    if (!BM || !BM->IsPlayerTurn())
    {
        return;
    }

    ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer());
    if (!PC)
    {
        return;
    }

    // 안전장치: 한 턴에 과도하게 많이 시도하면(전략/서버 판정 불일치 등) 턴을 넘겨 무한 루프를 막는다.
    if (AutoPlayCardsThisTurn >= AutoPlayMaxCardsPerTurn)
    {
        UE_LOG(LogCNF, Warning, TEXT("[DungeonWidget] 오토 전투: 한 턴 최대 시도(%d) 초과 → 턴 종료"), AutoPlayMaxCardsPerTurn);
        PC->Server_EndPlayerTurn();
        return;
    }

    const FCNF_AutoPlayDecision Decision = DecideNextAutoPlay();
    if (!Decision.bShouldPlay || !ActiveCardWidgets.IsValidIndex(Decision.CardWidgetIndex))
    {
        // 더 낼 카드 없음 → 턴 종료.
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 오토 전투: 낼 카드 없음 → 턴 종료"));
        PC->Server_EndPlayerTurn();
        return;
    }

    UCNF_CardWidget* Card = ActiveCardWidgets[Decision.CardWidgetIndex];
    if (!Card)
    {
        PC->Server_EndPlayerTurn();
        return;
    }

    // 타겟 지정: HandleCardDroppedInZone이 CurrentDragTarget을 우선 사용하므로 여기에 실어준다.
    CurrentDragTarget = Decision.Target;

    // 실제 드래그처럼 카드를 드롭존 중앙으로 날린다.
    Card->PlayAutoPlayFlyTo(ComputeAutoPlayFlyDelta(Card));
    AutoPlayPendingCard = Card;

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(AutoPlayCommitTimerHandle, this,
            &UCNF_DungeonWidget::AutoPlayCommitPendingCard, FMath::Max(0.05f, AutoPlayCardFlyDuration), false);
    }
}

void UCNF_DungeonWidget::AutoPlayCommitPendingCard()
{
    UCNF_CardWidget* Card = AutoPlayPendingCard.Get();
    AutoPlayPendingCard.Reset();

    if (!bAutoBattleEnabled)
    {
        return;
    }

    ACNF_BattleManager* BM = ACNF_BattleManager::Get(this);
    if (!BM || !BM->IsPlayerTurn())
    {
        return;
    }

    // 실제 드롭과 100% 동일한 경로로 카드 사용 (서버 RPC → 코스트/타겟/애니메이션 처리).
    // 오토 전투는 실제 마우스 드롭이 없으므로, 이미 PlayAutoPlayFlyTo로 날려보낸 드롭존 중앙을
    // "놓은 자리"로 대신 사용한다(사용 확정 이펙트가 그 자리에서 제자리 축소/페이드로 재생됨).
    if (Card && CardHandCanvas && CardHandCanvas->HasChild(Card))
    {
        ++AutoPlayCardsThisTurn;
        const FVector2D ZoneScreenPos = CardDropZone ? CardDropZone->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 0.5f)) : FVector2D::ZeroVector;
        HandleCardDroppedInZone(Card, ZoneScreenPos);
    }

    // 서버에서 카드 사용/거절이 처리되고 손패·마나가 갱신될 시간을 준 뒤 다음 카드를 판단.
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(AutoPlayStepTimerHandle, this,
            &UCNF_DungeonWidget::AutoPlayStep, AutoPlayBetweenCardsDelay, false);
    }
}

FVector2D UCNF_DungeonWidget::ComputeAutoPlayFlyDelta(UCNF_CardWidget* CardWidget) const
{
    if (!CardWidget || !CardDropZone)
    {
        return FVector2D::ZeroVector;
    }

    const FGeometry& CardGeo = CardWidget->GetCachedGeometry();
    const FGeometry& ZoneGeo = CardDropZone->GetCachedGeometry();

    // 두 위젯의 화면(절대) 중심을 구해, 그 차이를 카드의 로컬 렌더 좌표계 델타로 환산한다.
    // (렌더 트랜슬레이션은 로컬 좌표계 → 절대 델타를 로컬 델타로 정규화. DPI/스케일도 함께 반영됨)
    const FVector2D ZoneAbsCenter = ZoneGeo.GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 0.5f));
    const FVector2D CardAbsCenter = CardGeo.GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 0.5f));

    return CardGeo.AbsoluteToLocal(ZoneAbsCenter) - CardGeo.AbsoluteToLocal(CardAbsCenter);
}

UCNF_DeckComponent* UCNF_DungeonWidget::GetPlayerDeck() const
{
    if (APlayerController* PC = GetOwningPlayer())
    {
        if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
        {
            return PlayerChar->FindComponentByClass<UCNF_DeckComponent>();
        }
    }
    return nullptr;
}

float UCNF_DungeonWidget::GetCurrentMana() const
{
    if (APlayerController* PC = GetOwningPlayer())
    {
        if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
        {
            if (UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent())
            {
                return ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
            }
        }
    }
    return 0.f;
}

int32 UCNF_DungeonWidget::GetCardEffectiveCost(UCNF_CardWidget* CardWidget) const
{
    if (!CardWidget)
    {
        return 0;
    }

    UCNF_DeckComponent* Deck = GetPlayerDeck();
    if (!Deck || !Deck->CardDataTable)
    {
        return 0;
    }

    FName BaseCardID;
    bool bIsUpgraded = false;
    int32 UpgradeLevel = 0;
    ECNF_CardEnchantment ParsedEnc = ECNF_CardEnchantment::None;
    FCNF_CardDataRow::ParseCardID(CardWidget->CardID, BaseCardID, bIsUpgraded, UpgradeLevel, ParsedEnc);

    const FCNF_CardDataRow* Row = Deck->CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("AutoPlay_GetCost"));
    if (!Row)
    {
        return 0;
    }

    const ECNF_CardEnchantment EffectiveEnc = (ParsedEnc != ECNF_CardEnchantment::None) ? ParsedEnc : Row->Enchantment;

    int32 TimesDamaged = 0;
    if (APlayerController* PC = GetOwningPlayer())
    {
        if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
        {
            TimesDamaged = PlayerChar->GetTimesDamagedThisCombat();
        }
    }
    int32 TurnCardsPlayed = 0;
    if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
    {
        TurnCardsPlayed = BM->TurnCardsPlayedCount;
    }

    return Row->GetEffectiveEnergyCost(bIsUpgraded, TimesDamaged, TurnCardsPlayed, EffectiveEnc);
}

bool UCNF_DungeonWidget::CanAutoPlayCard(UCNF_CardWidget* CardWidget) const
{
    if (!CardWidget)
    {
        return false;
    }

    // 침묵 봉인 카드나 이미 드래그/사용 중이라 숨겨진(Collapsed) 카드는 제외.
    if (CardWidget->bIsSilenceLocked)
    {
        return false;
    }
    if (CardWidget->GetVisibility() == ESlateVisibility::Collapsed)
    {
        return false;
    }

    UCNF_DeckComponent* Deck = GetPlayerDeck();
    if (!Deck || !Deck->CardDataTable)
    {
        return false;
    }

    FName BaseCardID;
    bool bIsUpgraded = false;
    int32 UpgradeLevel = 0;
    ECNF_CardEnchantment ParsedEnc = ECNF_CardEnchantment::None;
    FCNF_CardDataRow::ParseCardID(CardWidget->CardID, BaseCardID, bIsUpgraded, UpgradeLevel, ParsedEnc);

    const FCNF_CardDataRow* Row = Deck->CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("AutoPlay_CanPlay"));
    if (!Row || !Row->AbilityClass)
    {
        return false;
    }

    const ECNF_CardEnchantment EffectiveEnc = (ParsedEnc != ECNF_CardEnchantment::None) ? ParsedEnc : Row->Enchantment;

    int32 TimesDamaged = 0;
    if (APlayerController* PC = GetOwningPlayer())
    {
        if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
        {
            TimesDamaged = PlayerChar->GetTimesDamagedThisCombat();
        }
    }
    int32 TurnCardsPlayed = 0;
    if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
    {
        TurnCardsPlayed = BM->TurnCardsPlayedCount;
    }

    // 시전 불가 카드(저주/상태이상 등) 제외.
    if (Row->IsUnplayable(bIsUpgraded, TimesDamaged, TurnCardsPlayed, EffectiveEnc))
    {
        return false;
    }

    // 마나가 충분한지 확인.
    const int32 Cost = Row->GetEffectiveEnergyCost(bIsUpgraded, TimesDamaged, TurnCardsPlayed, EffectiveEnc);
    return GetCurrentMana() >= static_cast<float>(Cost);
}

void UCNF_DungeonWidget::HandleManaAttributeChanged(const FOnAttributeChangeData& Data)
{
    SetCostText(Data.NewValue);
}

void UCNF_DungeonWidget::SetCostText(float ManaValue)
{
    if (CostText)
    {
        float MaxManaValue = 3.0f;
        if (APlayerController* PC = GetOwningPlayer())
        {
            if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
            {
                if (UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent())
                {
                    MaxManaValue = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxManaAttribute());
                }
            }
        }

        const int32 CurMana = FMath::RoundToInt(ManaValue);
        const int32 MaxMana = FMath::RoundToInt(MaxManaValue);

        // ⚡️ 현재 마나가 MaxMana를 초과하면 (예: 5/3) 그대로 "5 / 3" 표출!
        CostText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), CurMana, MaxMana)));
    }
}

void UCNF_DungeonWidget::OnEndTurnButtonClicked()
{
    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] OnEndTurnButtonClicked: 턴 종료 버튼 클릭"));
    UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::TurnEndButton);

    if (EndTurnButton)
    {
        EndTurnButton->SetIsEnabled(false);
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
        if (EndTurnButton)
        {
            EndTurnButton->SetIsEnabled(true);
        }
    }
}

void UCNF_DungeonWidget::HandleTurnChanged(bool bIsPlayerTurn, int32 RoundNumber)
{
    if (EndTurnButton)
    {
        EndTurnButton->SetIsEnabled(bIsPlayerTurn);
    }

    if (bIsPlayerTurn)
    {
        RefreshHandUI();

        // 오토 전투가 켜져 있으면 이번 턴도 자동 진행 (손패가 다 뽑히고 배치될 시간을 준 뒤 시작).
        if (bAutoBattleEnabled)
        {
            AutoPlayCardsThisTurn = 0;
            if (UWorld* World = GetWorld())
            {
                World->GetTimerManager().SetTimer(AutoPlayStepTimerHandle, this,
                    &UCNF_DungeonWidget::AutoPlayStep, AutoPlayBetweenCardsDelay, false);
            }
        }
    }
    else
    {
        // 내 턴이 아니면 진행 중이던 오토 타이머를 정리 (적 턴 중 오작동 방지).
        StopAutoPlayTimers();

        // 🛡️ [BUG-02] 적 턴 전환 시 조준 중이던 슬더스 화살표 및 드래그 잔류 완전 정리
        if (FSlateApplication::IsInitialized())
        {
            FSlateApplication::Get().CancelDragDrop();
        }
        bIsCardDragging = false;
        CurrentDragTarget = nullptr;
        ActiveTargetingCard = nullptr;
        HideTargetingArrow();
    }

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleTurnChanged: PlayerTurn=%s, Round=%d ➔ EndTurnButton 활성화=%s"),
        bIsPlayerTurn ? TEXT("True") : TEXT("False"), RoundNumber, bIsPlayerTurn ? TEXT("True") : TEXT("False"));
}

void UCNF_DungeonWidget::HandleBattleFinished(bool bIsPlayerVictory, FCNF_BattleReward RewardData)
{
    StopAutoPlayTimers();

    // 🛡️ [BUG-02] 전투 종료 시 (승리/패배) 조준 중이던 슬더스 화살표 및 드래그 잔류 완전 정리
    if (FSlateApplication::IsInitialized())
    {
        FSlateApplication::Get().CancelDragDrop();
    }
    bIsCardDragging = false;
    CurrentDragTarget = nullptr;
    ActiveTargetingCard = nullptr;
    HideTargetingArrow();

    if (CachedBattleManager.IsValid())
    {
        CachedBattleManager->OnTurnChanged.RemoveDynamic(this, &UCNF_DungeonWidget::HandleTurnChanged);
        CachedBattleManager->OnBattleFinished.RemoveDynamic(this, &UCNF_DungeonWidget::HandleBattleFinished);
        CachedBattleManager.Reset();
    }

    if (EndTurnButton)
    {
        EndTurnButton->SetIsEnabled(false);
    }

    // 🏆 전투 종료 시 (승리/패배) 화면에 남아있던 모든 손패 카드 위젯 완전 제거 및 정리!
    for (TObjectPtr<UCNF_CardWidget>& CardWidget : ActiveCardWidgets)
    {
        if (CardWidget)
        {
            CardWidget->RemoveFromParent();
        }
    }
    ActiveCardWidgets.Empty();

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleBattleFinished 수신 (Victory=%s) ➔ 손패 카드 위젯 완전 정리 완료"),
        bIsPlayerVictory ? TEXT("True") : TEXT("False"));
}

void UCNF_DungeonWidget::HandleCardDragStarted(UCNF_CardWidget* DraggedCard)
{
    bIsCardDragging = true;
    CurrentDragTarget = nullptr;

    // 🛡️ 오토 전투 중 유저가 수동으로 카드를 집어들면 오토 타이머를 일시 중지하여 경합 및 인덱스 비동기화 방어
    if (bAutoBattleEnabled)
    {
        StopAutoPlayTimers();
    }

    // 드래그 중에는 의도 설명 위젯을 숨긴다.
    HideEnemyIntentDescription();

    // 🎯 슬더스 스타일 타겟팅: 단일 대상 공격/디버프 카드인지 판별
    bool bNeedsEnemyTarget = false;
    if (DraggedCard && !DraggedCard->CardID.IsNone())
    {
        if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
        {
            if (UDataTable* DT = GI->GetCardDataTable())
            {
                FName BaseCardID;
                bool bIsUpgraded = false;
                FCNF_CardDataRow::ParseCardID(DraggedCard->CardID, BaseCardID, bIsUpgraded);
                if (const FCNF_CardDataRow* Row = DT->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("TargetCheck")))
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
        }
    }

    if (bNeedsEnemyTarget)
    {
        ActiveTargetingCard = DraggedCard;
        bTargetingArrowVisible = true;
        if (CardHandCanvas)
        {
            EnsureArrowWidgets(this, CardHandCanvas);
        }

        if (DraggedCard)
        {
            DraggedCard->SetVisibility(ESlateVisibility::HitTestInvisible);
            DraggedCard->SetLayoutTarget(FVector2D(0.f, -190.f), 0.f);
            if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(DraggedCard->Slot))
            {
                CanvasSlot->SetZOrder(100);
            }
        }
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 슬더스 스타일 타겟팅 시작 (CardID=%s)"),
            *DraggedCard->CardID.ToString());
    }
    else
    {
        ActiveTargetingCard = nullptr;
        bTargetingArrowVisible = false;
        HideTargetingArrow();
    }

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDragStarted: 거리 기반 타겟팅 시작"));

    // 드래그로 카드 한 장이 중앙으로 빠졌거나 숨겨졌으므로, 남은 카드들이 빈자리를 메우며 모이도록 부채꼴을 재계산한다.
    UpdateCardLayout();
}

void UCNF_DungeonWidget::HandleCardDragEnded()
{
    bIsCardDragging = false;
    HideTargetingArrow();

    // 🎯 적을 조준한 채 마우스 릴리즈했으나 CardDropZone 경계 밖인 경우에도 안전하게 타겟 시전 보장!
    if (ActiveTargetingCard.IsValid() && CurrentDragTarget != nullptr)
    {
        UCNF_CardWidget* DroppedCard = ActiveTargetingCard.Get();
        ActiveTargetingCard = nullptr;
        UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 타겟 락온 상태 드롭 감지 ➔ 시전 연계 (Target=%s)"),
            *CurrentDragTarget->GetName());
        HandleCardDroppedInZone(DroppedCard, FVector2D::ZeroVector);
        return;
    }

    if (CurrentDragTarget)
    {
        CurrentDragTarget->SetEnemyHighlight(false);
        CurrentDragTarget = nullptr;
    }

    if (ActiveTargetingCard.IsValid())
    {
        ActiveTargetingCard->SetVisibility(ESlateVisibility::Visible);
        if (UCanvasPanelSlot* TargetCardSlot = Cast<UCanvasPanelSlot>(ActiveTargetingCard->Slot))
        {
            TargetCardSlot->SetZOrder(0);
        }
        ActiveTargetingCard->PlayReturnToHandAnimation();
        ActiveTargetingCard = nullptr;
    }

    UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] HandleCardDragEnded: 하이라이트 해제"));

    // 드래그가 끝났으므로(취소/거절로 복귀했든, 드롭되어 여전히 숨겨져 있든) 부채꼴을 다시 갱신한다.
    UpdateCardLayout();

    // 🛡️ 드래그 취소 후 오토 전투가 여전히 켜져 있다면, 잠시 후 자동 진행 재개
    if (bAutoBattleEnabled)
    {
        if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
        {
            if (BM->IsPlayerTurn())
            {
                if (UWorld* World = GetWorld())
                {
                    World->GetTimerManager().SetTimer(AutoPlayStepTimerHandle, this,
                        &UCNF_DungeonWidget::AutoPlayStep, AutoPlayBetweenCardsDelay, false);
                }
            }
        }
    }
}

void UCNF_DungeonWidget::UpdateEnemyIntentDescription()
{
    ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer());
    ACNF_BattleManager* BM = CachedBattleManager.Get();
    if (!PC || !BM)
    {
        HideEnemyIntentDescription();
        return;
    }

    
    FVector2D AbsCursorPos = FSlateApplication::Get().GetCursorPos();
    FVector2D CursorScreenPos, Dummy;
    USlateBlueprintLibrary::AbsoluteToViewport(GetWorld(), AbsCursorPos, CursorScreenPos, Dummy);

    // 콘텐츠 기준: 커서가 화면상 스프라이트 영역 안에 있는 살아있는 적 → 이 적의 정보를 표시
    ACNF_CharacterBase* NewHovered = FindEnemyUnderCursor(PC, BM, CursorScreenPos, IntentDescHoverPadding);

    // 위치 기준: 화면상 가장 왼쪽에 있는 살아있는 적 → 설명 위젯을 이 적의 왼쪽에 고정 배치
    ACNF_CharacterBase* LeftmostEnemy = nullptr;
    float MinScreenX = TNumericLimits<float>::Max();

    for (TObjectPtr<ACNF_CharacterBase>& Combatant : BM->Combatants)
    {
        ACNF_CharacterBase* Char = Combatant.Get();
        if (!Char || Char->GetTeamID() == 0 || !Char->IsAlive()) continue;

        FVector2D EnemyScreenPos;
        if (!PC->ProjectWorldLocationToScreen(Char->GetActorLocation(), EnemyScreenPos, true)) continue;

        // 화면상 가장 왼쪽 적 갱신 (위치 기준)
        if (EnemyScreenPos.X < MinScreenX)
        {
            MinScreenX = EnemyScreenPos.X;
            LeftmostEnemy = Char;
        }
    }

    if (!NewHovered)
    {
        HideEnemyIntentDescription();
        return;
    }

    // 설명 위젯 지연 생성
    if (!EnemyIntentDescription && EnemyIntentDescriptionClass)
    {
        EnemyIntentDescription = CreateWidget<UCNF_EnemyIntentDescription>(PC, EnemyIntentDescriptionClass);
        if (EnemyIntentDescription)
        {
            EnemyIntentDescription->AddToViewport(1000);
            // 오른쪽 중앙(1.0, 0.5)을 기준점으로 삼는다 → 기준 위치의 '왼쪽'에 위젯이 놓인다.
            EnemyIntentDescription->SetAlignmentInViewport(FVector2D(1.0f, 0.5f));
        }
    }

    if (!EnemyIntentDescription) return;

    // 호버 대상이 바뀌었을 때만 내용 갱신
    if (NewHovered != CurrentHoveredEnemy)
    {
        CurrentHoveredEnemy = NewHovered;
        EnemyIntentDescription->UpdateFromEnemy(NewHovered);
    }

   
    // 위치는 '가장 왼쪽 적'을 기준으로 고정한다 (어느 적을 호버해도 위젯은 항상 같은 자리에 뜬다).
    ACNF_CharacterBase* AnchorEnemy = LeftmostEnemy ? LeftmostEnemy : NewHovered;

    FVector2D AnchorViewportPos;
    const FVector AnchorWorldPos = AnchorEnemy->GetActorLocation() + FVector(0.0f, 0.0f, IntentDescHeadWorldOffsetZ);
    if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, AnchorWorldPos, AnchorViewportPos, false))
    {
        EnemyIntentDescription->SetVisibility(ESlateVisibility::HitTestInvisible);
        // 정렬(1.0,0.5)이라 기준점의 왼쪽에 놓인다. IntentDescScreenOffset로 왼쪽 간격/높이 미세조정.
        EnemyIntentDescription->SetPositionInViewport(AnchorViewportPos + IntentDescScreenOffset, false);
    }
    else
    {
        // 화면 밖으로 투영되면 숨긴다.
        EnemyIntentDescription->SetVisibility(ESlateVisibility::Collapsed);
    }
}

void UCNF_DungeonWidget::HideEnemyIntentDescription()
{
    CurrentHoveredEnemy = nullptr;
    if (EnemyIntentDescription)
    {
        EnemyIntentDescription->SetVisibility(ESlateVisibility::Collapsed);
    }
}

void UCNF_DungeonWidget::HandleCardClicked(UCNF_CardWidget* ClickedCard)
{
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

    // 오토 전투 링 회전은 아래 early-return(드래그 여부)보다 먼저 매 프레임 갱신한다.
    TickAutoBattleRing(InDeltaTime);

    if (!CachedBattleManager.IsValid())
    {
        if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
        {
            CachedBattleManager = BM;
            BM->OnBattleFinished.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleBattleFinished);
            BM->OnTurnChanged.AddUniqueDynamic(this, &UCNF_DungeonWidget::HandleTurnChanged);
            if (EndTurnButton)
            {
                EndTurnButton->SetIsEnabled(BM->bIsPlayerTurn);
            }
        }
    }

    // 카드를 드래그하지 않을 때는 커서 아래 적의 의도 설명 위젯을 갱신
    if (!bIsCardDragging)
    {
        HideTargetingArrow();
        UpdateEnemyIntentDescription();
        return;
    }

    // 드래그가 시작되면 설명 위젯은 숨겨 타겟팅 하이라이트와 겹치지 않게 함
    HideEnemyIntentDescription();

    ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer());
    if (!PC) return;

    ACNF_BattleManager* BM = CachedBattleManager.Get();
    if (!BM) return;

    // OS 커서 좌표(Slate 절대) → 뷰포트 픽셀 좌표로 변환
    FVector2D AbsCursorPos = FSlateApplication::Get().GetCursorPos();
    FVector2D CursorScreenPos, Dummy;
    USlateBlueprintLibrary::AbsoluteToViewport(GetWorld(), AbsCursorPos, CursorScreenPos, Dummy);

    // 커서가 화면상 스프라이트 영역 안에 있는 적을 타겟으로 선택 (스프라이트 스케일에 맞춰 영역도 커진다)
    ACNF_CharacterBase* NewTarget = FindEnemyUnderCursor(PC, BM, CursorScreenPos, TargetingScreenPadding);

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

    // 🎯 슬더스 스타일 3차 베지어 타겟팅 화살표 갱신
    if (bTargetingArrowVisible && ActiveTargetingCard.IsValid() && CardHandCanvas)
    {
        UpdateTargetingArrow(this, PC, AbsCursorPos, CardHandCanvas, CurrentDragTarget);
    }
    else
    {
        HideTargetingArrow();
    }
}

FReply UCNF_DungeonWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    // 🎯 슬더스 스타일 마우스 우클릭 시전 취소
    if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
    {
        if (bIsCardDragging)
        {
            if (CurrentDragTarget)
            {
                CurrentDragTarget->SetEnemyHighlight(false);
                CurrentDragTarget = nullptr;
            }
            FSlateApplication::Get().CancelDragDrop();
            HandleCardDragEnded();
            return FReply::Handled();
        }
    }
    return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UCNF_DungeonWidget::ApplySilenceToHandCards(int32 Count)
{
	if (Count <= 0 || ActiveCardWidgets.IsEmpty())
	{
		return;
	}

	TArray<UCNF_CardWidget*> AvailableCards;
	for (const TObjectPtr<UCNF_CardWidget>& CardWidget : ActiveCardWidgets)
	{
		if (CardWidget && !CardWidget->bIsSilenced)
		{
			AvailableCards.Add(CardWidget);
		}
	}

	if (AvailableCards.IsEmpty())
	{
		return;
	}

	const int32 NumToSilence = FMath::Min(Count, AvailableCards.Num());
	for (int32 i = 0; i < NumToSilence; ++i)
	{
		const int32 RandIdx = FMath::RandRange(0, AvailableCards.Num() - 1);
		UCNF_CardWidget* TargetCard = AvailableCards[RandIdx];
		AvailableCards.RemoveAt(RandIdx);

		if (TargetCard)
		{
			TargetCard->SetSilenceState(true, false);
			UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 🔇 카드(%s)에 침묵(Silence) 상태이상 부여!"), *TargetCard->CardID.ToString());
		}
	}
}

void UCNF_DungeonWidget::HandleSilencedCardPlayed(UCNF_CardWidget* PlayedCard)
{
	if (!PlayedCard || !PlayedCard->bIsSilenced)
	{
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 🔇 침묵 카드(%s) 시전 감지! ➔ 손패의 남아있는 다른 모든 침묵 카드 봉인(Lock) 연쇄 발동!"), *PlayedCard->CardID.ToString());

	for (const TObjectPtr<UCNF_CardWidget>& CardWidget : ActiveCardWidgets)
	{
		if (CardWidget && CardWidget != PlayedCard && CardWidget->bIsSilenced)
		{
			CardWidget->SetSilenceState(true, true); // bIsSilenced = true, bIsSilenceLocked = true
			UE_LOG(LogCNF, Log, TEXT("[DungeonWidget] 🔒 손패 카드(%s) 침묵 연쇄 봉인 완료 (이번 턴 시전 불가)"), *CardWidget->CardID.ToString());
		}
	}
}
