// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_NodeSelectUI.h"
#include "UI/Dungeon/CNF_MapNodeButton.h"
#include "UI/Dungeon/CNF_DungeonWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Character/CNF_PlayerController.h"
#include "Core/CNF_NodeManager.h"
#include "Core/CNF_GameMode.h"
#include "Input/Reply.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Styling/SlateTypes.h"
#include "Styling/SlateBrush.h"
#include "Kismet/GameplayStatics.h"
#include "CodeNeonForge.h"

void UCNF_NodeSelectUI::NativeConstruct()
{
	Super::NativeConstruct();

	// ESC 입력을 받으려면 이 위젯이 키보드 포커스를 가질 수 있어야 한다.
	SetIsFocusable(true);

	if (Btn_CloseMap)
	{
		Btn_CloseMap->OnClicked.AddUniqueDynamic(this, &UCNF_NodeSelectUI::HandleCloseButtonClicked);
	}

	// ScrollBox가 스크롤 중 위/아래 가장자리에 자동으로 그려주는 그림자(더 스크롤할 내용이
	// 있다는 표시)를 제거한다. 디자이너에서 Style > Widget Style > Top/Bottom Shadow Brush의
	// Draw As를 개별로 바꿔도 되지만, 여기서 확실히 꺼둔다.
	if (MapScrollBox)
	{
		FScrollBoxStyle BoxStyle = MapScrollBox->GetWidgetStyle();
		BoxStyle.TopShadowBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
		BoxStyle.BottomShadowBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
		BoxStyle.LeftShadowBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
		BoxStyle.RightShadowBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
		MapScrollBox->SetWidgetStyle(BoxStyle);

		// 좌클릭 드래그로도 스크롤 가능하게 한다(일정 거리 이상 움직여야 드래그로 인식되므로,
		// 제자리 클릭은 그대로 노드 버튼 클릭으로 통과된다). 우클릭 드래그도 함께 지원.
		MapScrollBox->SetIsTouchScrollingEnabled(true);
		MapScrollBox->SetAllowRightClickDragScrolling(true);
	}

	// 스테이지 시작 직후(1층 전투 중) 등 아직 선택할 게 없을 때는 숨겨져 있다가,
	// HandleAwaitingMapSelection이 호출될 때만 화면에 나타난다.
	SetVisibility(ESlateVisibility::Collapsed);
}

void UCNF_NodeSelectUI::NativeDestruct()
{
	if (Btn_CloseMap)
	{
		Btn_CloseMap->OnClicked.RemoveAll(this);
	}

	for (const TObjectPtr<UCNF_MapNodeButton>& NodeBtn : AllNodeButtons)
	{
		if (NodeBtn)
		{
			NodeBtn->OnMapNodeClicked.RemoveAll(this);
		}
	}
	AllNodeButtons.Empty();

	Super::NativeDestruct();
}

void UCNF_NodeSelectUI::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (MapScrollBox)
	{
		if (bIsDragScrollingMap)
		{
			// 드래그 중엔 오프셋이 마우스를 1:1로 그대로 따라가므로, 그 변화율을 매 틱 속도로
			// 샘플링해둔다 - 마우스를 놓는 순간 이 값이 관성의 초기 속도가 된다.
			if (InDeltaTime > KINDA_SMALL_NUMBER)
			{
				const float CurrentOffset = MapScrollBox->GetScrollOffset();
				MapScrollVelocity = (CurrentOffset - MapScrollVelocitySampleOffset) / InDeltaTime;
				MapScrollVelocitySampleOffset = CurrentOffset;
			}
		}
		else if (bIsMapInertiaScrolling)
		{
			const float NewOffset = FMath::Clamp(
				MapScrollBox->GetScrollOffset() + MapScrollVelocity * InDeltaTime,
				0.f, MapScrollBox->GetScrollOffsetOfEnd());
			MapScrollBox->SetScrollOffset(NewOffset);

			// 마찰로 속도를 지수적으로 감쇠시키다가, 충분히 느려지거나 스크롤 끝(위/아래)에
			// 닿으면 관성을 멈춘다.
			MapScrollVelocity *= FMath::Exp(-MapScrollInertiaFriction * InDeltaTime);
			const bool bHitBoundary = FMath::IsNearlyEqual(NewOffset, 0.f) || FMath::IsNearlyEqual(NewOffset, MapScrollBox->GetScrollOffsetOfEnd());
			if (FMath::Abs(MapScrollVelocity) <= MapScrollInertiaStopThreshold || bHitBoundary)
			{
				bIsMapInertiaScrolling = false;
				MapScrollVelocity = 0.f;
			}
		}
	}

	if (!bIsFadingOutOnSelect)
	{
		return;
	}

	FadeOutElapsed += InDeltaTime;

	if (FadeOutElapsed >= MapFadeOutDuration)
	{
		// 페이드 완료 - 실제로 숨기고 다음에 다시 뜰 때를 위해 불투명도를 원상 복구한다.
		// bLocalAwaitingSelection은 HandleMapNodeClicked에서 이미 false로 바뀐 뒤라
		// HideMapView가 거부하지 않고 정상적으로 닫아준다.
		bIsFadingOutOnSelect = false;
		SetRenderOpacity(1.f);
		HideMapView();
		return;
	}

	const float Alpha = 1.f - FMath::Clamp(FadeOutElapsed / MapFadeOutDuration, 0.f, 1.f);
	SetRenderOpacity(Alpha);
}

void UCNF_NodeSelectUI::BeginFadeOutAndHide()
{
	// 전투 카메라가 검게 페이드아웃되는 속도와 맞춰야, 지도가 다 사라지는 순간 화면이 이미
	// 새까매져 있어서 그 사이(몹이 아직 스폰되지 않은 배틀 카메라 화면)가 비치지 않는다.
	if (ACNF_GameMode* GM = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(this)))
	{
		MapFadeOutDuration = GM->BattleCameraFadeOutTime;
	}

	if (MapFadeOutDuration <= 0.f)
	{
		// 페이드 시간이 0 이하면 바로 숨긴다(기존 동작과 동일).
		HideMapView();
		return;
	}

	FadeOutElapsed = 0.f;
	bIsFadingOutOnSelect = true;
}

FReply UCNF_NodeSelectUI::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && GetVisibility() != ESlateVisibility::Collapsed)
	{
		UE_LOG(LogCNF, Log, TEXT("[NodeSelectUI] ESC 입력 → 지도 닫기"));
		HideMapView();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UCNF_NodeSelectUI::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 노드 버튼 위에서 누르면 버튼이 먼저 마우스다운을 가로채 캡처하므로 여기까지 버블링되지
	// 않는다 - 즉 이 핸들러는 버튼이 없는 빈 지도 영역(배경)을 눌렀을 때만 호출된다.
	if (MapScrollBox && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bIsDragScrollingMap = true;
		DragScrollStartScreenPos = InMouseEvent.GetScreenSpacePosition();
		DragScrollStartOffset = MapScrollBox->GetScrollOffset();

		// 새로 드래그를 시작하면 이전 관성은 즉시 멈추고 속도 측정을 다시 시작한다.
		bIsMapInertiaScrolling = false;
		MapScrollVelocity = 0.f;
		MapScrollVelocitySampleOffset = DragScrollStartOffset;

		return FReply::Handled().CaptureMouse(TakeWidget());
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UCNF_NodeSelectUI::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDragScrollingMap && MapScrollBox)
	{
		const FVector2D Delta = InMouseEvent.GetScreenSpacePosition() - DragScrollStartScreenPos;
		const float AxisDelta = (MapScrollBox->GetOrientation() == Orient_Horizontal) ? Delta.X : Delta.Y;

		// 마우스를 아래로 내리면(Delta 양수) 지도는 위로 밀려 올라가야(스크롤 오프셋 감소) 손으로
		// 미는 느낌이 나므로 부호를 반대로 뺀다.
		MapScrollBox->SetScrollOffset(DragScrollStartOffset - AxisDelta);
		return FReply::Handled();
	}

	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UCNF_NodeSelectUI::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDragScrollingMap && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bIsDragScrollingMap = false;

		// 놓는 순간 남아있던 속도가 충분하면 그대로 미끄러지는 관성 스크롤을 시작한다.
		bIsMapInertiaScrolling = FMath::Abs(MapScrollVelocity) > MapScrollInertiaStopThreshold;

		return FReply::Handled().ReleaseMouseCapture();
	}

	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

void UCNF_NodeSelectUI::HandleStageMapReady(TArray<FCNF_MapRow> Map)
{
	UE_LOG(LogCNF, Log, TEXT("[NodeSelectUI] HandleStageMapReady: %d개 행 수신, 지도 다시 그림"), Map.Num());

	// 새 스테이지의 새 지도이므로, 아직 아무것도 선택 대기 중이 아닌 상태로 리셋한다.
	bLocalAwaitingSelection = false;

	CachedMap = MoveTemp(Map);
	RebuildMapVisual();

	// 지도 자체는 새로 그렸지만 화면 표시 여부는 HandleAwaitingMapSelection이 결정한다
	// (1층 진입 직후엔 곧바로 전투가 시작되므로 아직 고를 게 없다).
}

void UCNF_NodeSelectUI::HandleAwaitingMapSelection()
{
	UE_LOG(LogCNF, Log, TEXT("[NodeSelectUI] HandleAwaitingMapSelection: 지도 표시 및 선택 가능 노드 갱신"));

	bLocalAwaitingSelection = true;
	ShowMapView();
}

void UCNF_NodeSelectUI::ToggleMapView()
{
	if (GetVisibility() == ESlateVisibility::Collapsed)
	{
		UE_LOG(LogCNF, Log, TEXT("[NodeSelectUI] ToggleMapView: 보기 전용으로 지도 표시"));
		ShowMapView();
	}
	else
	{
		UE_LOG(LogCNF, Log, TEXT("[NodeSelectUI] ToggleMapView: 지도 숨김"));
		HideMapView();
	}
}

void UCNF_NodeSelectUI::ShowMapView()
{
	// 혹시 직전에 페이드아웃 도중이었다면(예: 선택 직후 아주 빠르게 다시 열린 경우) 취소하고
	// 불투명도를 원상 복구한다 - 안 그러면 반쯤 투명한 채로 다시 표시될 수 있다.
	bIsFadingOutOnSelect = false;
	SetRenderOpacity(1.f);

	// 🛡️ 지도가 다시 표시될 때 이전 선택 시 비활성화되었던 노드 버튼 위젯 자체의 활성 상태를 복원
	for (const TObjectPtr<UCNF_MapNodeButton>& NodeBtn : AllNodeButtons)
	{
		if (NodeBtn)
		{
			NodeBtn->SetIsEnabled(true);
		}
	}

	SetVisibility(ESlateVisibility::Visible);
	RefreshSelectableState();

	// 던전 UI(WBP_DungeonUI)에 내장된 상단 상태바를 이 지도 화면으로 잠깐 빌려온다 - ShopUI 등과
	// 동일한 패턴(Borrow/Reclaim)으로, 이 위젯은 던전 위젯보다 높은 ZOrder(50)로 떠서 그 안의
	// 상태바를 가려버리므로 상태바를 실제로 이 화면 쪽에 옮겨 붙여 위에 그대로 보이게 한다.
	if (UCNF_DungeonWidget* DungeonWidget = UCNF_DungeonWidget::GetActiveInstance())
	{
		DungeonWidget->BorrowStatusBar(this);
	}

	// 반드시 다음 노드를 골라야 하는 상태(스테이지/층 클리어 직후 자동으로 뜬 경우)에서는
	// 닫기 버튼을 비활성화해, 아무것도 못 고른 채 닫아버려서 진행이 막히는 일을 막는다.
	// Btn_Map으로 연 "보기 전용" 지도에서는 정상적으로 활성화된다. 비활성 상태를 눈으로도 바로
	// 알 수 있도록 이때만 투명도를 50%로 낮추고, 보기 전용일 때는 그대로(100%) 둔다.
	if (Btn_CloseMap)
	{
		Btn_CloseMap->SetIsEnabled(!bLocalAwaitingSelection);
		Btn_CloseMap->SetRenderOpacity(bLocalAwaitingSelection ? 0.5f : 1.0f);
	}

	// ESC로 닫을 수 있으려면 키보드 포커스를 여기로 가져와야 한다.
	SetKeyboardFocus();

	// 🛡️ 모달/보상창 종료 후 지도 화면에서 마우스 커서와 입력 모드가 정상 작동하도록 GameAndUI 모드 보장
	if (APlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}

	// 지도가 화면보다 길어서 스크롤박스로 감싸져 있다면, 매번 맨 위(마지막 층)부터 보이는 대신
	// 플레이어가 지금 있는 위치가 바로 보이도록 스크롤을 옮겨준다.
	// Collapsed → Visible로 막 전환된 직후라 이 위젯의 지오메트리가 아직 이번 프레임에는
	// 갱신되지 않았을 수 있다 - 그 상태에서 바로 ScrollWidgetIntoView를 호출하면 스크롤박스가
	// 낡은(0에 가까운) 크기 기준으로 위치를 계산해 엉뚱한 곳으로 스크롤되거나 안 움직일 수 있다.
	// 한 틱 뒤로 미뤄서 레이아웃이 갱신된 뒤에 스크롤하도록 한다.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UCNF_NodeSelectUI::ScrollToCurrentNode));
	}
	else
	{
		ScrollToCurrentNode();
	}
}

void UCNF_NodeSelectUI::HideMapView()
{
	// 반드시 다음 노드를 골라야 하는 상태에서는 닫기를 거부한다 - ESC, Btn_CloseMap, Btn_Map
	// 재클릭 등 모든 닫기 경로가 이 함수를 거치므로 여기 한 곳만 막으면 전부 막힌다.
	// HandleMapNodeClicked는 실제 선택을 확정해 bLocalAwaitingSelection을 false로 바꾼 뒤
	// 이 함수를 호출하므로 정상적으로 닫힌다.
	if (bLocalAwaitingSelection)
	{
		UE_LOG(LogCNF, Verbose, TEXT("[NodeSelectUI] HideMapView: 선택 대기 중이라 닫기 무시"));
		return;
	}

	if (UCNF_DungeonWidget* DungeonWidget = UCNF_DungeonWidget::GetActiveInstance())
	{
		DungeonWidget->ReclaimStatusBar(this);
	}

	SetVisibility(ESlateVisibility::Collapsed);
}

void UCNF_NodeSelectUI::RebuildMapVisual()
{
	if (!MapCanvas || !MapNodeButtonClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[NodeSelectUI] RebuildMapVisual 스킵: MapCanvas=%s, MapNodeButtonClass=%s"),
			MapCanvas ? TEXT("OK") : TEXT("null"), MapNodeButtonClass ? TEXT("OK") : TEXT("null"));
		return;
	}

	MapCanvas->ClearChildren();
	for (const TObjectPtr<UCNF_MapNodeButton>& NodeBtn : AllNodeButtons)
	{
		if (NodeBtn)
		{
			NodeBtn->OnMapNodeClicked.RemoveAll(this);
		}
	}
	AllNodeButtons.Empty();

	const int32 RowCount = CachedMap.Num();

	// 노드 레이아웃만 고려했을 때 필요한 최소 높이.
	const float LayoutHeight = FMath::Max(0, RowCount - 1) * RowSpacing + NodeSize.Y;

	// 배경 이미지 비율이 지정돼 있으면, 기준 폭(ReferenceWidth)에서 그 비율대로 나오는 높이와
	// 노드 레이아웃 최소 높이 중 더 큰 값을 실제 높이로 쓴다. 이러면 배경 이미지가 원본 비율에
	// 최대한 가깝게(크롭 최소화) 보이면서도, 노드가 배치될 공간은 항상 확보된다.
	float TotalHeight = LayoutHeight;
	if (BackgroundImageAspectRatio > 0.f && ReferenceWidth > 0.f)
	{
		TotalHeight = FMath::Max(LayoutHeight, ReferenceWidth * BackgroundImageAspectRatio);
	}

	// MapSizeBox가 있으면(스크롤 가능한 레이아웃) 행 수/배경 비율에 맞춰 매번 높이를 다시
	// 계산해준다. CanvasPanel은 절대 좌표로 배치된 자식들의 범위를 스스로 보고하지 않으므로,
	// 이걸 해주지 않으면 스크롤박스가 콘텐츠 크기를 몰라 스크롤이 생기지 않는다.
	if (MapSizeBox)
	{
		MapSizeBox->SetHeightOverride(TotalHeight);
	}

	// 위/아래 여백을 뺀 "실제 노드가 차지할 수 있는" 높이. 디자이너 쪽 패딩은 코드가 모르므로
	// 무시하고, 오직 이 값(TopPadding/BottomPadding)만으로 여백을 계산한다.
	const float UsableHeight = FMath::Max(NodeSize.Y, TotalHeight - TopPadding - BottomPadding);

	// 배경 비율 때문에 TotalHeight가 노드 레이아웃 최소 높이보다 커졌다면, 노드 간격도 그만큼
	// 늘려서 여백을 뺀 높이를 끝까지 채운다 - 그렇지 않으면 배경 위쪽에 노드가 하나도 없는 빈
	// 공간이 남아버린다.
	const float EffectiveRowSpacing = (RowCount > 1) ? (UsableHeight - NodeSize.Y) / (RowCount - 1) : RowSpacing;

	// 1. 각 노드 버튼을 먼저 생성/배치한다. 연결선은 모든 노드의 위치가 정해진 뒤(2단계에서) 그린다.
	TMap<int64, FVector2D> NodePositions;

	// 각 노드가 실제로 그려진 크기(보스는 더 큼). 연결선을 노드 크기만큼 안쪽에서 잘라내는 데 쓴다.
	TMap<int64, FVector2D> NodeVisualSizes;

	for (int32 Row = 0; Row < RowCount; ++Row)
	{
		const TArray<FCNF_MapNode>& Nodes = CachedMap[Row].Nodes;

		// 이 행의 노드들이 쓸 X좌표를 한 번에 계산(ColumnIndex별 랜덤 간격 반영). BaseY는 행 전체가
		// 공유하는 기준 높이이고, 노드마다 RowYRandomRange만큼의 세로 편차를 추가로 더한다.
		const TArray<float> ColumnX = CalculateRowColumnPositions(Row, RowCount, Nodes.Num());
		const float BaseY = -BottomPadding - (float)Row * EffectiveRowSpacing;

		// 1층(시작 노드)과 마지막 층(보스 노드)은 ColumnSpacingRandomRange와 동일하게 흔들지 않는다.
		const bool bIsFirstOrLastRow = (Row == 0) || (Row == RowCount - 1);

		for (const FCNF_MapNode& Node : Nodes)
		{
			const float X = ColumnX.IsValidIndex(Node.ColumnIndex) ? ColumnX[Node.ColumnIndex] : 0.f;
			const float YJitter = bIsFirstOrLastRow ? 0.f : FMath::RandRange(RowYRandomRange.X, RowYRandomRange.Y);
			const FVector2D Pos(X, BaseY + YJitter);
			const int64 NodeKey = (int64)Row * 10000 + Node.ColumnIndex;
			NodePositions.Add(NodeKey, Pos);

			UCNF_MapNodeButton* Button = CreateWidget<UCNF_MapNodeButton>(GetOwningPlayer(), MapNodeButtonClass);
			if (!Button)
			{
				UE_LOG(LogCNF, Warning, TEXT("[NodeSelectUI] RebuildMapVisual: 노드 버튼 생성 실패 (Row=%d, Col=%d)"), Row, Node.ColumnIndex);
				continue;
			}

			Button->OnMapNodeClicked.AddUniqueDynamic(this, &UCNF_NodeSelectUI::HandleMapNodeClicked);

			const TObjectPtr<UTexture2D>* IconPtr = NodeTypeIcons.Find(Node.NodeType);
			Button->SetupNode(Row, Node.ColumnIndex, Node.NodeType, IconPtr ? IconPtr->Get() : nullptr, /*bSelectable=*/false, /*bIsCurrent=*/false);

			// 보스 노드만 NodeSize의 BossNodeSizeMultiplier배로 키운다. Alignment가 (0.5, 0.5)라
			// 중심(Pos)은 그대로 유지된 채 사방으로 고르게 확대된다.
			const FVector2D ButtonSize = (Node.NodeType == ECNF_NodeType::Boss) ? NodeSize * BossNodeSizeMultiplier : NodeSize;
			NodeVisualSizes.Add(NodeKey, ButtonSize);

			if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(MapCanvas->AddChild(Button)))
			{
				CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f));
				CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
				CanvasSlot->SetPosition(Pos);
				CanvasSlot->SetSize(ButtonSize);
				CanvasSlot->SetZOrder(10); // 연결선(ZOrder 0)보다 위에 그려지도록
			}

			AllNodeButtons.Add(Button);
		}
	}

	// 연결선에 쓸 브러시는 연결선 개수만큼 반복 생성할 필요 없이 한 번만 만들어 매번 복사해 쓴다.
	// Tiling을 Horizontal로 켜야 텍스처가 원본 해상도 그대로 반복되어(점선 텍스처라면 점선 간격이
	// 조각 길이와 무관하게 항상 일정하게 유지된다), SetBrushFromTexture처럼 통째로 늘어나 보이지
	// 않는다.
	FSlateBrush ConnectorBrush;
	if (ConnectionLineTexture)
	{
		ConnectorBrush.SetResourceObject(ConnectionLineTexture);
		ConnectorBrush.ImageSize = FVector2D(ConnectionLineTexture->GetSizeX(), ConnectionLineTexture->GetSizeY());
		ConnectorBrush.DrawAs = ESlateBrushDrawType::Image;
		ConnectorBrush.Tiling = ESlateBrushTileType::Horizontal;
	}

	// 2. 연결선 그리기: 각 노드의 NextColumnIndices를 따라 다음 행 노드까지 곡선을 그린다.
	for (int32 Row = 0; Row < RowCount - 1; ++Row)
	{
		for (const FCNF_MapNode& Node : CachedMap[Row].Nodes)
		{
			const int64 FromKey = (int64)Row * 10000 + Node.ColumnIndex;
			const FVector2D* FromPos = NodePositions.Find(FromKey);
			if (!FromPos)
			{
				continue;
			}

			for (int32 NextCol : Node.NextColumnIndices)
			{
				const int64 ToKey = (int64)(Row + 1) * 10000 + NextCol;
				const FVector2D* ToPos = NodePositions.Find(ToKey);
				if (!ToPos)
				{
					continue;
				}

				// 선이 두 노드의 아이콘 영역 위로 겹쳐 보이지 않도록, 각 노드 크기의 절반(+여유
				// ConnectionLineNodeGap)만큼 양 끝을 안쪽으로 잘라낸다(곡선을 따라 잰 길이 기준).
				// 노드 크기(보스는 더 큼)를 정확히 반영해야 커진 보스 노드 주변에서도 선이 안 보인다.
				const FVector2D* FromSizePtr = NodeVisualSizes.Find(FromKey);
				const FVector2D* ToSizePtr = NodeVisualSizes.Find(ToKey);
				const float FromTrim = (FromSizePtr ? FromSizePtr->GetMax() : NodeSize.GetMax()) / 2.f + ConnectionLineNodeGap;
				const float ToTrim = (ToSizePtr ? ToSizePtr->GetMax() : NodeSize.GetMax()) / 2.f + ConnectionLineNodeGap;

				DrawConnectorCurve(*FromPos, *ToPos, FromTrim, ToTrim, ConnectorBrush);
			}
		}
	}

	RefreshSelectableState();
}

void UCNF_NodeSelectUI::DrawConnectorCurve(const FVector2D& FromPos, const FVector2D& ToPos, float FromTrim, float ToTrim, const FSlateBrush& TemplateBrush)
{
	if (!MapCanvas)
	{
		return;
	}

	// 3차 베지어로 "블루프린트 핀 와이어"와 비슷한 S자 곡선을 만든다: 시작/끝 노드에서 곧장
	// 수직으로 뻗어나간 뒤 서로를 향해 휘어지도록, 제어점을 세로 방향으로만 당긴다.
	const FVector2D Delta = ToPos - FromPos;
	const FVector2D VerticalPull(0.f, Delta.Y * ConnectionLineCurveStrength);
	const FVector2D P0 = FromPos;
	const FVector2D P1 = FromPos + VerticalPull;
	const FVector2D P2 = ToPos - VerticalPull;
	const FVector2D P3 = ToPos;

	const int32 NumSegments = FMath::Max(1, ConnectionLineCurveSegments);
	TArray<FVector2D> Points;
	Points.SetNumUninitialized(NumSegments + 1);
	for (int32 i = 0; i <= NumSegments; ++i)
	{
		const float T = (float)i / (float)NumSegments;
		const float U = 1.f - T;
		Points[i] = (U * U * U) * P0 + (3.f * U * U * T) * P1 + (3.f * U * T * T) * P2 + (T * T * T) * P3;
	}

	// 곡선을 따라 잰(직선 거리가 아닌) 누적 길이 - FromTrim/ToTrim으로 그릴 구간을 자르는 기준.
	TArray<float> CumulativeLength;
	CumulativeLength.SetNumUninitialized(NumSegments + 1);
	CumulativeLength[0] = 0.f;
	for (int32 i = 1; i <= NumSegments; ++i)
	{
		CumulativeLength[i] = CumulativeLength[i - 1] + (Points[i] - Points[i - 1]).Size();
	}
	const float TotalLength = CumulativeLength[NumSegments];
	if (TotalLength <= FromTrim + ToTrim)
	{
		// 두 노드가 너무 가까워서 잘라낼 길이가 전체 곡선 길이보다 크면 아예 그리지 않는다.
		return;
	}
	const float ToTrimStart = TotalLength - ToTrim;

	for (int32 i = 0; i < NumSegments; ++i)
	{
		// 시작/끝 노드의 트림 구간에 걸치는 조각은 건너뛴다(근사 - 정확히 자르지 않고 조각
		// 단위로만 자르지만, 조각이 충분히 짧아 시각적으로는 노드 경계에서 자연스럽게 끊긴다).
		if (CumulativeLength[i + 1] <= FromTrim || CumulativeLength[i] >= ToTrimStart)
		{
			continue;
		}

		const FVector2D& A = Points[i];
		const FVector2D& B = Points[i + 1];
		const FVector2D SegmentDelta = B - A;
		const float SegmentLength = SegmentDelta.Size();
		if (SegmentLength <= KINDA_SMALL_NUMBER)
		{
			continue;
		}
		const float AngleDegrees = FMath::RadiansToDegrees(FMath::Atan2(SegmentDelta.Y, SegmentDelta.X));

		UImage* Segment = NewObject<UImage>(this);
		if (!Segment)
		{
			continue;
		}
		Segment->SetBrush(TemplateBrush);

		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(MapCanvas->AddChild(Segment)))
		{
			CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f));
			// 정렬(0, 0.5)로 이미지의 왼쪽-중앙 지점이 A에 위치하도록 하고, 회전 피벗도 동일한
			// 지점(0, 0.5)으로 맞춰 A를 축으로 B 방향으로 회전시킨다.
			CanvasSlot->SetAlignment(FVector2D(0.f, 0.5f));
			CanvasSlot->SetPosition(A);
			CanvasSlot->SetSize(FVector2D(SegmentLength, LineThickness));
			CanvasSlot->SetZOrder(0);
		}
		Segment->SetRenderTransformPivot(FVector2D(0.f, 0.5f));
		Segment->SetRenderTransformAngle(AngleDegrees);
	}
}

void UCNF_NodeSelectUI::RefreshSelectableState()
{
	ACNF_NodeManager* NodeManager = GetNodeManager();
	if (!NodeManager)
	{
		UE_LOG(LogCNF, Warning, TEXT("[NodeSelectUI] RefreshSelectableState: NodeManager를 찾지 못함"));
		return;
	}

	const int32 CurrentRow = NodeManager->FloorInStage - 1;
	const int32 CurrentColumn = NodeManager->CurrentMapColumn;

	FCNF_MapNode CurrentNode;
	const bool bHasCurrentNode = NodeManager->FindMapNode(CurrentRow, CurrentColumn, CurrentNode);

	// 실제로 선택 대기 신호를 받은 상태일 때만 클릭 가능하게 한다. Btn_Map으로 "보기 전용"으로
	// 띄운 경우(예: 전투/이벤트 진행 중)에는 연결된 노드라도 눌러봤자 서버에서 거절되므로,
	// 애초에 잠긴 것처럼 보여서 혼동을 주지 않는다.
	const bool bCanSelectNow = bLocalAwaitingSelection;

	for (UCNF_MapNodeButton* Button : AllNodeButtons)
	{
		if (!Button)
		{
			continue;
		}

		Button->SetIsEnabled(true);

		const bool bIsCurrentPosition = (Button->RowIndex == CurrentRow && Button->ColumnIndex == CurrentColumn);
		const bool bIsSelectable = bCanSelectNow && !bIsCurrentPosition && bHasCurrentNode
			&& Button->RowIndex == CurrentRow + 1
			&& CurrentNode.NextColumnIndices.Contains(Button->ColumnIndex);

		// CurrentNodeEffectImage(현재 위치 강조)는 던전 위젯에서 "지도 보기"로 열람만 하는
		// 상태(bLocalAwaitingSelection == false)에서만 켠다. 스테이지 클리어 직후처럼 다음 노드를
		// 골라야 하는 상황에서는 이 강조를 끄고 SelectableNodeEffectImage(선택 가능 노드 강조)만 보여준다.
		const bool bShowCurrentEffect = bIsCurrentPosition && !bLocalAwaitingSelection;

		const TObjectPtr<UTexture2D>* IconPtr = NodeTypeIcons.Find(Button->NodeType);
		Button->SetupNode(Button->RowIndex, Button->ColumnIndex, Button->NodeType, IconPtr ? IconPtr->Get() : nullptr, bIsSelectable, bShowCurrentEffect);
	}
}

TArray<float> UCNF_NodeSelectUI::CalculateRowColumnPositions(int32 RowIndex, int32 RowCount, int32 NodesInRow) const
{
	TArray<float> ColumnX;
	ColumnX.SetNum(FMath::Max(0, NodesInRow));

	if (NodesInRow <= 0)
	{
		return ColumnX;
	}

	// 1층(시작 노드)과 마지막 층(보스 노드)은 보통 노드가 하나뿐이라 흔들 이유가 없다 -
	// 랜덤 없이 항상 중앙(ColumnSpacing 간격 그대로)에 고정한다.
	const bool bIsFirstOrLastRow = (RowIndex == 0) || (RowIndex == RowCount - 1);

	// 노드 사이 간격을 누적해가며 각 컬럼의 X좌표를 구한다. 마지막 층/1층이 아니면 매 간격마다
	// ColumnSpacingRandomRange 범위의 랜덤 편차를 더해 노드들이 일직선이 아니게 만든다.
	float RunningX = 0.f;
	for (int32 Col = 0; Col < NodesInRow; ++Col)
	{
		if (Col > 0)
		{
			const float Jitter = bIsFirstOrLastRow ? 0.f : FMath::RandRange(ColumnSpacingRandomRange.X, ColumnSpacingRandomRange.Y);
			RunningX += ColumnSpacing + Jitter;
		}
		ColumnX[Col] = RunningX;
	}

	// 누적으로 구한 좌표는 왼쪽 끝이 0이므로, 전체 폭의 중앙이 0이 되도록(기존처럼 행 중심이
	// 캔버스 중앙에 오도록) 다시 이동시킨다.
	const float Center = (ColumnX[0] + ColumnX[NodesInRow - 1]) / 2.0f;
	for (float& X : ColumnX)
	{
		X -= Center;
	}

	return ColumnX;
}

void UCNF_NodeSelectUI::HandleMapNodeClicked(UCNF_MapNodeButton* ClickedNode)
{
	if (!ClickedNode)
	{
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[NodeSelectUI] 노드 클릭: Row=%d Col=%d Type=%d"),
		ClickedNode->RowIndex, ClickedNode->ColumnIndex, (int32)ClickedNode->NodeType);

	// 실제로 선택 대기 중이 아니었다면(Btn_Map 보기 전용 모드) 이 버튼은 애초에 비활성화되어
	// 있어야 하지만, 방어적으로 한 번 더 막는다.
	if (!bLocalAwaitingSelection)
	{
		UE_LOG(LogCNF, Verbose, TEXT("[NodeSelectUI] HandleMapNodeClicked: 선택 대기 중이 아님(보기 전용) - 무시"));
		return;
	}

	bLocalAwaitingSelection = false;

	// 🛡️ 선택 직후 모든 노드 버튼 비활성화 (페이드아웃 도중 연타 및 호버 반응 방지)
	for (UCNF_MapNodeButton* NodeBtn : AllNodeButtons)
	{
		if (NodeBtn)
		{
			NodeBtn->SetIsEnabled(false);
		}
	}

	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		PC->Server_SelectDungeonNode(ClickedNode->ColumnIndex);
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[NodeSelectUI] HandleMapNodeClicked: GetOwningPlayer() 캐스트 실패 - 서버 요청 불가"));
	}

	// 선택 즉시 꺼버리지 않고 서서히 페이드아웃한 뒤 숨긴다(전투 카메라의 페이드아웃과 속도를
	// 맞춰서, 지도가 사라지는 순간엔 이미 화면이 새까매져 있게 하기 위함 - BeginFadeOutAndHide
	// 참고). 다음 스테이지에서 지도가 새로 만들어지면 HandleStageMapReady가, 다음 선택 대기
	// 시점이 오면 HandleAwaitingMapSelection이 다시 띄운다.
	BeginFadeOutAndHide();
}

void UCNF_NodeSelectUI::HandleCloseButtonClicked()
{
	UE_LOG(LogCNF, Log, TEXT("[NodeSelectUI] Btn_CloseMap 클릭 → 지도 닫기"));
	HideMapView();
}

ACNF_NodeManager* UCNF_NodeSelectUI::GetNodeManager() const
{
	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		return PC->GetNodeManager();
	}
	return nullptr;
}

UCNF_MapNodeButton* UCNF_NodeSelectUI::FindNodeButton(int32 RowIndex, int32 ColumnIndex) const
{
	for (UCNF_MapNodeButton* Button : AllNodeButtons)
	{
		if (Button && Button->RowIndex == RowIndex && Button->ColumnIndex == ColumnIndex)
		{
			return Button;
		}
	}
	return nullptr;
}

void UCNF_NodeSelectUI::ScrollToCurrentNode()
{
	if (!MapScrollBox)
	{
		return;
	}

	ACNF_NodeManager* NodeManager = GetNodeManager();
	if (!NodeManager)
	{
		return;
	}

	if (UCNF_MapNodeButton* CurrentButton = FindNodeButton(NodeManager->FloorInStage - 1, NodeManager->CurrentMapColumn))
	{
		MapScrollBox->ScrollWidgetIntoView(CurrentButton, true, EDescendantScrollDestination::Center);
	}
}
