// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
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
struct FSlateBrush;

/**
 * 스테이지 전체 노드맵을 지도 형태로 보여주는 UI (Slay the Spire류 던전 지도).
 * - ACNF_NodeManager::OnStageMapReady 로 지도 구조(행/노드/연결)를 받으면 전체를 다시 그린다.
 * - ACNF_NodeManager::OnAwaitingMapSelection 신호를 받으면 화면에 표시되고, 현재 위치와
 *   연결된 다음 행의 노드만 활성화(선택 가능)로 강조한다.
 * - 노드를 클릭하면 PlayerController::Server_SelectDungeonNode 로 서버에 알리고 화면을 숨긴다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_NodeSelectUI : public UCNF_WidgetBase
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
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// ESC로 지도를 닫기 위해 키 입력을 감지한다 (지도가 표시 중일 때만 SetKeyboardFocus로 포커스를 받음).
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	// 좌클릭 드래그로 MapScrollBox를 스크롤한다. 노드 버튼은 자신의 마우스다운을 먼저 가로채
	// 캡처하므로, 버튼이 없는 빈 지도 영역(배경)에서 드래그를 시작할 때만 동작한다.
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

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

	// 보스 노드의 크기를 NodeSize의 몇 배로 키울지. 1.0이면 다른 노드와 동일한 크기.
	// 중심(Position)은 그대로 유지되므로(Alignment 0.5,0.5) 커진 만큼 사방으로 고르게 확대된다.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float BossNodeSizeMultiplier = 2.f;

	// 같은 행 안에서 노드 사이의 가로 간격(픽셀).
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float ColumnSpacing = 140.f;

	// 행(층) 사이의 세로 간격(픽셀). 1층이 화면 맨 아래, 마지막 층이 맨 위에 오도록 쌓인다.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float RowSpacing = 150.f;

	// 연결선의 두께(픽셀).
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float LineThickness = 4.f;

	// 연결선 양 끝을 노드 아이콘 영역 바깥까지 추가로 더 잘라낼 여백(픽셀). 선은 기본적으로
	// 두 노드의 중심(center-to-center)이 아니라, 각 노드 크기의 절반만큼 안쪽으로 들어간
	// 지점부터 시작/끝나도록 잘려서 그려지는데(그래야 노드 위에 선이 겹쳐 보이지 않음),
	// 그 위에 여유를 더 두고 싶으면 이 값을 키운다. 보스 노드처럼 커진 노드는 자동으로 그만큼
	// 더 많이 잘려난다(각 노드 실제 크기 기준으로 계산하기 때문).
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float ConnectionLineNodeGap = 8.f;

	// 연결선을 직선이 아니라 부드러운 곡선(3차 베지어)으로 그릴 때, 시작/끝 노드에서 얼마나
	// "수직으로 뻗어나간 뒤 휘어지는" 느낌을 줄지 (0 = 완전 직선, 1 = 두 노드의 세로 간격만큼
	// 수직으로 쭉 뻗은 뒤 휘어짐 - 블루프린트 핀 와이어와 비슷한 S자 곡선). 보통 0.4~0.7 사이가
	// 자연스럽다.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ConnectionLineCurveStrength = 0.5f;

	// 곡선 하나를 몇 개의 짧은 직선 조각으로 근사해서 그릴지. 많을수록 부드럽지만 위젯 수가
	// 늘어난다(노드맵 하나당 연결선 개수 * 이 값 만큼 UImage가 생성됨). 12~16 정도면 충분히
	// 매끄럽게 보인다.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout", meta = (ClampMin = "1"))
	int32 ConnectionLineCurveSegments = 12;

	// 배경 지도 이미지의 원본 세로/가로 비율 (Height ÷ Width). 예: 1440x2560 이미지면
	// 2560/1440 ≈ 1.778. 0 이하로 두면 무시하고 기존처럼 순수 노드 레이아웃 높이만 사용한다.
	// 지정하면 이 비율로 계산된 높이와 노드 레이아웃 최소 높이 중 더 큰 값을 실제 높이로 쓰고,
	// 그 높이에 맞춰 노드 간격도 함께 늘려서 배경 위쪽에 노드 없는 빈 공간이 남지 않게 한다.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float BackgroundImageAspectRatio = 0.f;

	// 배경 비율로 높이를 역산할 때 기준으로 삼을 가로 폭(픽셀). 실제 런타임 해상도와 다를 수
	// 있지만, Scale Box의 Scale To Fill이 그 차이를 알아서 흡수(크롭)해준다. 보통 주력
	// 디자인 해상도(예: 1920)로 설정.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float ReferenceWidth = 1920.f;

	// 노드가 배경 이미지 맨 위/아래 가장자리를 침범하지 않도록 남겨둘 여백(픽셀). 디자이너에서
	// MapCanvas 자체에 패딩을 주는 방식은 코드가 그 값을 몰라서 노드가 그대로 뚫고 나온다 -
	// 대신 여기 값을 지정하면 노드 배치 계산 자체가 이 여백을 피해서 그 안쪽에만 쌓인다.
	// MapCanvas는 디자이너에서 패딩 없이 Scale Box와 동일한 전체 영역을 채우도록(Anchors Fill)
	// 두고, 여백은 이 값으로만 조절할 것.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float TopPadding = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float BottomPadding = 0.f;

	// 같은 행(층) 안에서 노드 사이 가로 간격(ColumnSpacing)에 더해줄 랜덤 편차의 최소/최대값
	// (픽셀, X=최소 Y=최대). 예: (-30, 30)이면 노드 사이 간격이 매번 다시 그려질 때마다
	// ColumnSpacing-30 ~ ColumnSpacing+30 사이에서 랜덤하게 정해져 노드들이 일직선이 아니라
	// 자연스럽게 들쭉날쭉 배치된다. 1층(시작 노드)과 마지막 층(보스 노드)은 보통 노드가
	// 하나뿐이라 흔들 필요가 없어 랜덤을 적용하지 않고 항상 중앙에 고정한다.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	FVector2D ColumnSpacingRandomRange = FVector2D(-30.f, 30.f);

	// 노드 하나하나의 세로(Y) 위치에 더해줄 랜덤 편차의 최소/최대값(픽셀, X=최소 Y=최대). 같은
	// 행 안에서도 노드마다 위아래로 살짝씩 어긋나 보이게 된다. 1층(시작 노드)과 마지막 층(보스
	// 노드)은 ColumnSpacingRandomRange와 마찬가지로 흔들지 않고 항상 정확한 행 높이에 고정한다.
	// 너무 큰 값을 넣으면 위/아래 행 노드와 세로로 겹쳐 보일 수 있으니, RowSpacing에서 NodeSize.Y를
	// 뺀 여유 폭을 넘지 않는 선에서 조절할 것.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	FVector2D RowYRandomRange = FVector2D(-20.f, 20.f);

	// 노드를 선택해 다음 스테이지로 넘어갈 때, 지도를 즉시 꺼버리지 않고 이 시간(초) 동안
	// 서서히 투명해지며 사라지게 한다(RenderOpacity 1→0). ACNF_GameMode::BattleCameraFadeOutTime을
	// 찾으면 그 값으로 덮어써서 전투 카메라가 검게 페이드아웃되는 속도와 맞춘다 - 그래야 지도가
	// 다 사라지는 순간 화면이 이미 새까매져 있어서, 그 사이에 몹 없이 캐릭터만 있는 배틀 카메라
	// 화면이 잠깐 비치는 것을 막을 수 있다. 값을 못 찾으면(GameMode가 없는 등) 이 기본값을 쓴다.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Layout")
	float MapFadeOutDuration = 0.3f;

	// 좌클릭 드래그를 놓은 직후, 드래그 중 속도가 남아있으면 그 방향으로 계속 미끄러지다가
	// 서서히 멈추는 "관성 스크롤" 연출에 쓰이는 값들.

	// 관성 감속 계수(초당 비율). 클수록 더 빨리 멈춘다.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Scroll", meta = (ClampMin = "0.0"))
	float MapScrollInertiaFriction = 3.0f;

	// 관성 속도가 이 값(초당 픽셀) 밑으로 떨어지면 완전히 멈춘 것으로 간주한다.
	UPROPERTY(EditDefaultsOnly, Category = "Node|Scroll", meta = (ClampMin = "0.0"))
	float MapScrollInertiaStopThreshold = 10.0f;

private:
	// true인 동안 NativeTick이 매 프레임 RenderOpacity를 서서히 낮추다가, MapFadeOutDuration이
	// 다 지나면 실제로 지도를 숨긴다(HideMapView). 노드 선택으로 다음 스테이지에 진입할 때만
	// 쓰인다 - ESC/Btn_CloseMap/Btn_Map 재클릭으로 닫을 때는 즉시 닫히는 기존 동작을 유지한다.
	bool bIsFadingOutOnSelect = false;
	float FadeOutElapsed = 0.f;

	// 노드를 선택해 지도를 닫을 때 호출. 즉시 숨기는 대신 페이드아웃을 시작한다(실제 숨김은
	// NativeTick이 페이드가 끝난 시점에 HideMapView를 호출해 처리).
	void BeginFadeOutAndHide();

	// 마지막으로 받은 지도 데이터. 선택 가능 상태를 다시 계산할 때(재생성 없이) 재사용.
	TArray<FCNF_MapRow> CachedMap;

	// NodeManager::bAwaitingMapSelection은 서버 전용(리플리케이트 안 됨)이라 클라이언트 UI가
	// 직접 읽을 수 없다. 대신 실제로 선택 대기 신호(OnAwaitingMapSelection)를 받았는지를 이
	// 로컬 플래그로 따로 추적해, Btn_Map으로 연 "보기 전용" 상태와 구분한다.
	bool bLocalAwaitingSelection = false;

	// RebuildMapVisual로 생성한 모든 노드 버튼. RefreshSelectableState에서 순회하며 상태만 갱신.
	UPROPERTY()
	TArray<TObjectPtr<UCNF_MapNodeButton>> AllNodeButtons;

	// 좌클릭 드래그로 MapScrollBox를 스크롤하는 중인지 여부 (NativeOnMouseButtonDown/Move/Up 참고).
	bool bIsDragScrollingMap = false;

	// 드래그 시작 시점의 마우스 화면 좌표와 MapScrollBox의 스크롤 오프셋 - 드래그 중 이동량만큼
	// 그대로 오프셋에 반영해 "맵을 손으로 미는" 느낌을 준다.
	FVector2D DragScrollStartScreenPos = FVector2D::ZeroVector;
	float DragScrollStartOffset = 0.f;

	// 드래그 중 매 틱(NativeTick)마다 스크롤 오프셋 변화량으로부터 계산되는 순간 속도(초당 픽셀).
	// 드래그를 놓는 순간 이 값을 관성 속도의 초깃값으로 사용한다.
	float MapScrollVelocity = 0.f;

	// 위 속도 계산을 위해 직전 틱의 스크롤 오프셋을 기억해둔다(드래그 중에만 갱신).
	float MapScrollVelocitySampleOffset = 0.f;

	// 드래그를 놓은 뒤, 남은 속도로 계속 미끄러지며 감속 중인지 여부. true인 동안 NativeTick이
	// 매 프레임 MapScrollVelocity만큼 오프셋을 이동시키고 마찰로 속도를 줄여나간다.
	bool bIsMapInertiaScrolling = false;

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

	// 한 행(RowIndex) 안에 있는 NodesInRow개 노드 각각이 사용할 X좌표를 한 번에 계산해 배열로
	// 반환한다(배열 인덱스 = ColumnIndex). 1층(RowIndex==0)과 마지막 층(RowIndex==RowCount-1)은
	// 랜덤을 적용하지 않고 항상 중앙 정렬하며, 그 외 행은 ColumnSpacingRandomRange 범위의 랜덤
	// 편차를 노드 사이 간격마다 더한 뒤 전체를 다시 중앙 기준으로 맞춘다.
	TArray<float> CalculateRowColumnPositions(int32 RowIndex, int32 RowCount, int32 NodesInRow) const;

	// AllNodeButtons에서 RowIndex/ColumnIndex가 일치하는 버튼을 찾는다(없으면 nullptr).
	UCNF_MapNodeButton* FindNodeButton(int32 RowIndex, int32 ColumnIndex) const;

	// FromPos~ToPos를 잇는 연결선을 직선이 아니라 3차 베지어 곡선으로 근사해 그린다.
	// ConnectionLineCurveSegments개의 짧은 회전된 이미지 조각을 이어붙이는 방식. FromTrim/ToTrim은
	// 각 끝을 노드 아이콘 영역만큼 안쪽으로 잘라내기 위한 거리(곡선을 따라 잰 길이 기준)이다.
	// TemplateBrush는 매번 새로 만들지 않도록 RebuildMapVisual에서 한 번만 만들어 넘겨준다
	// (ConnectionLineTexture가 없으면 빈 FSlateBrush를 넘기면 됨 - 그러면 기본 흰 사각형으로 표시됨).
	void DrawConnectorCurve(const FVector2D& FromPos, const FVector2D& ToPos, float FromTrim, float ToTrim, const FSlateBrush& TemplateBrush);

	// MapScrollBox가 있으면, 플레이어가 현재 위치한 노드가 보이도록 스크롤을 이동시킨다.
	void ScrollToCurrentNode();

	UFUNCTION()
	void HandleMapNodeClicked(UCNF_MapNodeButton* ClickedNode);

	// Btn_CloseMap 클릭 콜백. HideMapView()를 호출해 ESC/Btn_Map과 동일하게 지도를 닫는다.
	UFUNCTION()
	void HandleCloseButtonClicked();

	ACNF_NodeManager* GetNodeManager() const;
};
