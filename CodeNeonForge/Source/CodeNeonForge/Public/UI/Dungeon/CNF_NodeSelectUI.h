// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/CNF_NodeTypes.h"
#include "CNF_NodeSelectUI.generated.h"

class UCanvasPanel;
class UImage;
class UTexture2D;
class UCNF_MapNodeButton;
class ACNF_NodeManager;
class UScrollBox;
class USizeBox;
class UButton;

/**
 * 스테이지 전체 노드맵을 지도 형태로 보여주는 UI (Slay the Spire류 던전 지도).
 * - ACNF_NodeManager::OnStageMapReady 로 지도 구조(행/노드/연결)를 받으면 전체를 다시 그린다.
 * - ACNF_NodeManager::OnAwaitingMapSelection 신호를 받으면 화면에 표시되고, 현재 위치와
 *   연결된 다음 행의 노드만 활성화(선택 가능)로 강조한다.
 * - 노드를 클릭하면 PlayerController::Server_SelectDungeonNode 로 서버에 알리고 화면을 숨긴다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_NodeSelectUI : public UUserWidget
{
	GENERATED_BODY()

public:
	// NodeManager::OnStageMapReady 에 바인딩. 지도 구조가 바뀔 때마다(스테이지 시작 시) 호출된다.
	UFUNCTION(BlueprintCallable, Category = "Node")
	void HandleStageMapReady(TArray<FCNF_MapRow> Map);

	// NodeManager::OnAwaitingMapSelection 에 바인딩. 화면을 띄우고 선택 가능한 노드를 갱신한다.
	UFUNCTION(BlueprintCallable, Category = "Node")
	void HandleAwaitingMapSelection();

	// Btn_Map(상단 상태바) 클릭 시 DungeonHUD가 호출. 숨겨져 있으면 "보기 전용"으로 띄우고,
	// 이미 떠있으면 다시 숨긴다(토글). 실제 선택 대기 중이 아닐 때 보면 노드는 전부 잠김으로
	// 표시되어 클릭해도 아무 일도 일어나지 않는다 - RefreshSelectableState 참고.
	UFUNCTION(BlueprintCallable, Category = "Node")
	void ToggleMapView();

protected:
	virtual void NativeConstruct() override;

	// ESC로 지도를 닫기 위해 키 입력을 감지한다 (지도가 표시 중일 때만 SetKeyboardFocus로 포커스를 받음).
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	// 노드 버튼/연결선을 배치할 캔버스. 없으면 지도를 그릴 방법이 없어 필수 바인딩으로 지정.
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> MapCanvas;

	// MapCanvas를 감싸는 스크롤박스. 지정하면 지도 전체 높이가 화면보다 길어져도 스크롤로 볼 수
	// 있다. WBP 구조: ScrollBox(MapScrollBox) > SizeBox(MapSizeBox) > CanvasPanel(MapCanvas).
	// 없으면(구버전 레이아웃) 스크롤 없이 기존처럼 고정 배치로만 동작한다.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UScrollBox> MapScrollBox;

	// MapCanvas를 감싸는 SizeBox. 행 수에 맞춰 매번 높이를 재계산해줘야 스크롤박스가 실제
	// 콘텐츠 크기를 알 수 있다(CanvasPanel 자체는 내용물 크기를 스스로 보고하지 않기 때문).
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> MapSizeBox;

	// 지도를 닫는 버튼. ESC와 동일하게 지도를 숨긴다. 키보드가 없거나 닫는 방법을 못 찾는
	// 플레이어를 위한 명시적인 UI 수단 - 없어도 ESC/Btn_Map 재클릭으로는 여전히 닫을 수 있어
	// 선택 바인딩으로 지정.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_CloseMap;

	// 노드 버튼 위젯 클래스. UCNF_MapNodeButton(또는 그 자식 WBP)을 지정.
	UPROPERTY(EditDefaultsOnly, Category = "Node")
	TSubclassOf<UCNF_MapNodeButton> MapNodeButtonClass;

	// 노드 사이를 잇는 선에 쓸 이미지 (가로로 긴 실선/점선 텍스처 권장).
	UPROPERTY(EditDefaultsOnly, Category = "Node")
	TObjectPtr<UTexture2D> ConnectionLineTexture;

	// 노드 타입별 아이콘 텍스처. Combat/Event/Shop/Campfire/Boss 를 각각 지정.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Icons")
	TMap<ECNF_NodeType, TObjectPtr<UTexture2D>> NodeTypeIcons;

	// 노드 한 칸의 크기(픽셀).
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	FVector2D NodeSize = FVector2D(72.f, 72.f);

	// 같은 행 안에서 노드 사이의 가로 간격(픽셀).
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float ColumnSpacing = 140.f;

	// 행(층) 사이의 세로 간격(픽셀). 1층이 화면 맨 아래, 마지막 층이 맨 위에 오도록 쌓인다.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float RowSpacing = 150.f;

	// 연결선의 두께(픽셀).
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float LineThickness = 4.f;

private:
	// 마지막으로 받은 지도 데이터. 선택 가능 상태를 다시 계산할 때(재생성 없이) 재사용.
	TArray<FCNF_MapRow> CachedMap;

	// NodeManager::bAwaitingMapSelection은 서버 전용(리플리케이트 안 됨)이라 클라이언트 UI가
	// 직접 읽을 수 없다. 대신 실제로 선택 대기 신호(OnAwaitingMapSelection)를 받았는지를 이
	// 로컬 플래그로 따로 추적해, Btn_Map으로 연 "보기 전용" 상태와 구분한다.
	bool bLocalAwaitingSelection = false;

	// RebuildMapVisual로 생성한 모든 노드 버튼. RefreshSelectableState에서 순회하며 상태만 갱신.
	UPROPERTY()
	TArray<TObjectPtr<UCNF_MapNodeButton>> AllNodeButtons;

	// 지도를 화면에 표시하고 키보드 포커스를 줘서 ESC 입력을 받을 수 있게 한다. Btn_CloseMap의
	// 활성/비활성도 여기서 bLocalAwaitingSelection에 맞춰 함께 갱신한다.
	void ShowMapView();

	// 지도를 숨긴다 (ESC, 노드 선택, Btn_Map 재클릭, Btn_CloseMap 등 모든 닫기 경로가 공유하는
	// 단일 진입점). bLocalAwaitingSelection이 true(반드시 다음 노드를 골라야 하는 상태)면
	// 닫기를 거부한다 - 그냥 닫아버리면 다음 노드를 고를 방법이 없어져 진행이 완전히 막히기
	// 때문이다. HandleMapNodeClicked는 실제 선택을 확정한 뒤(false로 바꾼 뒤) 호출하므로 영향 없다.
	void HideMapView();

	// CachedMap을 바탕으로 노드 버튼 + 연결선을 전부 새로 만든다.
	void RebuildMapVisual();

	// 각 노드 버튼의 활성/잠김/현재위치 상태를 다시 계산해서 반영한다(재생성 없이).
	void RefreshSelectableState();

	// RowIndex/ColumnIndex, 그 행의 전체 노드 수(NodesInRow)로부터 캔버스 상의 좌표를 계산한다.
	FVector2D CalculateNodePosition(int32 RowIndex, int32 ColumnIndex, int32 NodesInRow) const;

	// AllNodeButtons에서 RowIndex/ColumnIndex가 일치하는 버튼을 찾는다(없으면 nullptr).
	UCNF_MapNodeButton* FindNodeButton(int32 RowIndex, int32 ColumnIndex) const;

	// MapScrollBox가 있으면, 플레이어가 현재 위치한 노드가 보이도록 스크롤을 이동시킨다.
	void ScrollToCurrentNode();

	UFUNCTION()
	void HandleMapNodeClicked(UCNF_MapNodeButton* ClickedNode);

	// Btn_CloseMap 클릭 콜백. HideMapView()를 호출해 ESC/Btn_Map과 동일하게 지도를 닫는다.
	UFUNCTION()
	void HandleCloseButtonClicked();

	ACNF_NodeManager* GetNodeManager() const;
};
