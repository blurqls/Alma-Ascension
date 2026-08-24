// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_NodeSelectUI.h"
#include "UI/Dungeon/CNF_MapNodeButton.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Character/CNF_PlayerController.h"
#include "Core/CNF_NodeManager.h"
#include "Input/Reply.h"
#include "CodeNeonForge.h"

void UCNF_NodeSelectUI::NativeConstruct()
{
	Super::NativeConstruct();

	// ESC 입력을 받으려면 이 위젯이 키보드 포커스를 가질 수 있어야 한다.
	SetIsFocusable(true);

	// 스테이지 시작 직후(1층 전투 중) 등 아직 선택할 게 없을 때는 숨겨져 있다가,
	// HandleAwaitingMapSelection이 호출될 때만 화면에 나타난다.
	SetVisibility(ESlateVisibility::Collapsed);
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
	SetVisibility(ESlateVisibility::Visible);
	RefreshSelectableState();

	// ESC로 닫을 수 있으려면 키보드 포커스를 여기로 가져와야 한다.
	SetKeyboardFocus();
}

void UCNF_NodeSelectUI::HideMapView()
{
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
	AllNodeButtons.Empty();

	const int32 RowCount = CachedMap.Num();

	// 1. 각 노드 버튼을 먼저 생성/배치한다. 연결선은 모든 노드의 위치가 정해진 뒤(2단계에서) 그린다.
	TMap<int64, FVector2D> NodePositions;

	for (int32 Row = 0; Row < RowCount; ++Row)
	{
		const TArray<FCNF_MapNode>& Nodes = CachedMap[Row].Nodes;
		for (const FCNF_MapNode& Node : Nodes)
		{
			const FVector2D Pos = CalculateNodePosition(Row, Node.ColumnIndex, Nodes.Num());
			NodePositions.Add((int64)Row * 10000 + Node.ColumnIndex, Pos);

			UCNF_MapNodeButton* Button = CreateWidget<UCNF_MapNodeButton>(GetOwningPlayer(), MapNodeButtonClass);
			if (!Button)
			{
				UE_LOG(LogCNF, Warning, TEXT("[NodeSelectUI] RebuildMapVisual: 노드 버튼 생성 실패 (Row=%d, Col=%d)"), Row, Node.ColumnIndex);
				continue;
			}

			Button->OnMapNodeClicked.AddUniqueDynamic(this, &UCNF_NodeSelectUI::HandleMapNodeClicked);

			const TObjectPtr<UTexture2D>* IconPtr = NodeTypeIcons.Find(Node.NodeType);
			Button->SetupNode(Row, Node.ColumnIndex, Node.NodeType, IconPtr ? IconPtr->Get() : nullptr, /*bSelectable=*/false, /*bIsCurrent=*/false);

			if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(MapCanvas->AddChild(Button)))
			{
				CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f));
				CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
				CanvasSlot->SetPosition(Pos);
				CanvasSlot->SetSize(NodeSize);
				CanvasSlot->SetZOrder(10); // 연결선(ZOrder 0)보다 위에 그려지도록
			}

			AllNodeButtons.Add(Button);
		}
	}

	// 2. 연결선 그리기: 각 노드의 NextColumnIndices를 따라 다음 행 노드 위치까지 회전된 이미지를 배치.
	for (int32 Row = 0; Row < RowCount - 1; ++Row)
	{
		for (const FCNF_MapNode& Node : CachedMap[Row].Nodes)
		{
			const FVector2D* FromPos = NodePositions.Find((int64)Row * 10000 + Node.ColumnIndex);
			if (!FromPos)
			{
				continue;
			}

			for (int32 NextCol : Node.NextColumnIndices)
			{
				const FVector2D* ToPos = NodePositions.Find((int64)(Row + 1) * 10000 + NextCol);
				if (!ToPos)
				{
					continue;
				}

				UImage* Line = NewObject<UImage>(this);
				if (!Line)
				{
					continue;
				}
				if (ConnectionLineTexture)
				{
					Line->SetBrushFromTexture(ConnectionLineTexture);
				}

				const FVector2D Delta = *ToPos - *FromPos;
				const float Distance = Delta.Size();
				const float AngleDegrees = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));

				if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(MapCanvas->AddChild(Line)))
				{
					CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f));
					// 정렬(0, 0.5)로 이미지의 왼쪽-중앙 지점이 FromPos에 위치하도록 하고,
					// 회전 피벗도 동일한 지점(0, 0.5)으로 맞춰 FromPos를 축으로 ToPos 방향으로 회전시킨다.
					CanvasSlot->SetAlignment(FVector2D(0.f, 0.5f));
					CanvasSlot->SetPosition(*FromPos);
					CanvasSlot->SetSize(FVector2D(Distance, LineThickness));
					CanvasSlot->SetZOrder(0);
				}
				Line->SetRenderTransformPivot(FVector2D(0.f, 0.5f));
				Line->SetRenderTransformAngle(AngleDegrees);
			}
		}
	}

	RefreshSelectableState();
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

		const bool bIsCurrent = (Button->RowIndex == CurrentRow && Button->ColumnIndex == CurrentColumn);
		const bool bIsSelectable = bCanSelectNow && !bIsCurrent && bHasCurrentNode
			&& Button->RowIndex == CurrentRow + 1
			&& CurrentNode.NextColumnIndices.Contains(Button->ColumnIndex);

		const TObjectPtr<UTexture2D>* IconPtr = NodeTypeIcons.Find(Button->NodeType);
		Button->SetupNode(Button->RowIndex, Button->ColumnIndex, Button->NodeType, IconPtr ? IconPtr->Get() : nullptr, bIsSelectable, bIsCurrent);
	}
}

FVector2D UCNF_NodeSelectUI::CalculateNodePosition(int32 RowIndex, int32 ColumnIndex, int32 NodesInRow) const
{
	const float CenterOffset = (NodesInRow - 1) / 2.0f;
	const float X = (ColumnIndex - CenterOffset) * ColumnSpacing;

	// 앵커/정렬이 캔버스 하단 기준(0.5, 1.0)이므로, 위로 올라갈수록(RowIndex가 클수록) Y가 더
	// 음수가 되어야 화면상 더 위에 그려진다. 1층(행 0)은 Y=0으로 앵커 바로 위에 위치한다.
	const float Y = -(float)RowIndex * RowSpacing;

	return FVector2D(X, Y);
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

	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		PC->Server_SelectDungeonNode(ClickedNode->ColumnIndex);
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[NodeSelectUI] HandleMapNodeClicked: GetOwningPlayer() 캐스트 실패 - 서버 요청 불가"));
	}

	// 선택 즉시 지도를 숨긴다. 다음 스테이지에서 지도가 새로 만들어지면 HandleStageMapReady가,
	// 다음 선택 대기 시점이 오면 HandleAwaitingMapSelection이 다시 띄운다.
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
