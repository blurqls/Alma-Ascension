// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "Core/CNF_BattleManager.h"
#include "UI/Dungeon/CNF_CardListPopupUI.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_DungeonWidget.generated.h"


class UCanvasPanel;
class UDragDropOperation;
class UDataTable;
class UButton;
class UCNF_CardDropZone;
class UCNF_CardWidget;
class UCNF_DeckComponent;
class UCNF_EnemyIntentDescription;
class UTextBlock;
class ACNF_CharacterBase;
class ACNF_NodeManager;
class UCNF_GameInstance;
class UCNF_DungeonStatusBar;
class UPanelWidget;
class UPanelSlot;
class FViewport;
class UTexture2D;
struct FOnAttributeChangeData;

/* 오토 전투 "두뇌"가 내리는 한 번의 판단 결과. */
USTRUCT(BlueprintType)
struct FCNF_AutoPlayDecision
{
	GENERATED_BODY()

	/* false 면 더 낼 카드가 없다는 뜻 → 이번 턴 종료. */
	UPROPERTY(BlueprintReadWrite, Category = "Auto Battle")
	bool bShouldPlay = false;

	/* 낼 카드의 ActiveCardWidgets 인덱스. */
	UPROPERTY(BlueprintReadWrite, Category = "Auto Battle")
	int32 CardWidgetIndex = -1;

	/* 타겟 캐릭터. nullptr 이면 기본 타겟(GetDefaultEnemyTarget) 자동 사용. */
	UPROPERTY(BlueprintReadWrite, Category = "Auto Battle")
	TObjectPtr<ACNF_CharacterBase> Target = nullptr;
};

/**
 *
 */
UCLASS()
class CODENEONFORGE_API UCNF_DungeonWidget : public UCNF_WidgetBase, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	UCNF_DungeonWidget(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

	// 카드들의 곡선 배치를 갱신하는 함수
	UFUNCTION(BlueprintCallable, Category = "Card UI")
	void UpdateCardLayout();

	// 덱에서 새 카드를 1장 뽑아서 핸드에 추가하는 함수. InStaggerOrder는 이번에 한꺼번에 새로
	// 추가되는 카드들 중 몇 번째인지(0부터) - 슬라이드-인 등장 애니메이션의 지연 시간 계산에 쓰인다.
	UFUNCTION(BlueprintCallable, Category = "Card UI")
	void DrawCardFromDeck(FName InCardID, int32 InHandIndex, UDataTable* InCardDataTable, int32 InStaggerOrder = 0);

	UFUNCTION(BlueprintCallable, Category = "Card UI")
	void RefreshHandUI();

	/* 🔇 손패의 카드 중 Count 개를 무작위로 선택하여 침묵(Silence) 상태이상 부여 */
	UFUNCTION(BlueprintCallable, Category = "Card UI|Silence")
	void ApplySilenceToHandCards(int32 Count);

	/* 🔇 침묵 카드 시전 시 호출 ➔ 손패의 남아있는 다른 모든 침묵 카드를 이번 턴 시전 불가(Silence Locked) 상태로 봉인! */
	UFUNCTION(BlueprintCallable, Category = "Card UI|Silence")
	void HandleSilencedCardPlayed(UCNF_CardWidget* PlayedCard);

	/* 활성화된 던전 위젯 싱글톤/활성 인스턴스 반환 */
	static UCNF_DungeonWidget* GetActiveInstance();

	/* 덱 팝업 등 전체화면 모달 오픈 시 전투 손패 및 전투 관련 HUD를 일괄 숨김/복원 */
	UFUNCTION(BlueprintCallable, Category = "Card UI|Visibility")
	void SetCombatHUDVisibility(bool bVisible);

	/* 덱/버린 카드/소멸 덱/마스터 덱 전체 조회 팝업 조율 헬퍼 함수 */
	UFUNCTION(BlueprintCallable, Category = "Card UI|Popup")
	void OpenCardListPopup(ECNF_CardListViewMode ViewMode);

	UFUNCTION(BlueprintCallable, Category = "Card UI|Popup")
	void OpenMasterDeckView();

	UFUNCTION(BlueprintCallable, Category = "Card UI|Popup")
	void OpenDrawPileView();

	UFUNCTION(BlueprintCallable, Category = "Card UI|Popup")
	void OpenDiscardPileView();

	UFUNCTION(BlueprintCallable, Category = "Card UI|Popup")
	void OpenExhaustPileView();

	/* WBP_DungeonUI 디자이너 안에 "StatusBar"라는 이름으로 직접 배치해둔 상단 상태바 위젯 참조.
	   DungeonHUD가 더 이상 이 위젯을 별도로 생성/AddToViewport 하지 않고, 이 던전 위젯이 만들어진
	   직후 이 getter로 참조만 가져가 자신에게 필요한 델리게이트(OnMapButtonClicked)를 구독한다. */
	UFUNCTION(BlueprintPure, Category = "UI")
	UCNF_DungeonStatusBar* GetStatusBar() const { return StatusBar; }

	/* 상단 상태바를 이 던전 위젯에서 떼어내 화면 최상단에 독립적인 뷰포트 오버레이로 띄운다
	   (StatusBar->AddToViewport). 상점/휴식터/이벤트/지도 선택 화면처럼 이 던전 위젯보다 높은
	   ZOrder로 뜨는 다른 화면이 열려서 상태바가 가려질 때 사용한다. 새 인스턴스를 만드는 게 아니라
	   기존 인스턴스를 실제로 옮기는 것이라 골드/층수 등 표시 상태가 그대로 유지된다.
	   HostWidget 쪽 위젯 트리 안에 자식으로 끼워 넣지 않는 이유: 그렇게 하면 그 화면이 자기
	   콘텐츠를 다시 그리며 패널을 ClearChildren() 할 때 상태바까지 같이 지워져 "잠깐 보였다 바로
	   사라지는" 문제가 있었다(실제로 발생). HostWidget은 "지금 빌려간 주체"로 기억해두는 데도
	   쓰인다 - ReclaimStatusBar(HostWidget)가 호출될 때 그 시점의 실제 주체와 다르면(예: A가
	   빌리고 미처 반납하기 전에 B가 가져갔는데 A의 늦은 반납 호출이 뒤따라오는 경우) 무시해서,
	   늦게 들어온 반납이 다른 화면이 쓰고 있는 상태바를 가로채가지 않게 한다. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void BorrowStatusBar(UUserWidget* HostWidget);

	/* BorrowStatusBar로 옮겨졌던 상태바를 원래 있던 자리(이 던전 위젯 안)로 되돌린다. HostWidget이
	   현재 실제로 빌려간 주체와 다르면(다른 화면이 그 사이 다시 빌려갔으면) 아무 일도 하지 않는다 -
	   BorrowStatusBar 주석 참고. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ReclaimStatusBar(UUserWidget* HostWidget);

	// ─── 오토 전투 (Auto-Battle) ─────────────────────────────────────────────
	// 카드를 알아서 골라 드롭존으로 날려 사용하고, 더 낼 카드가 없으면 자동으로 턴을 넘긴다.

	/* 오토 전투 On/Off 설정. 켜는 순간 내 턴이면 즉시 자동 진행을 시작한다. */
	UFUNCTION(BlueprintCallable, Category = "Auto Battle")
	void SetAutoBattleEnabled(bool bEnabled);

	/* 오토 전투 On/Off 토글 (AutoBattleButton 클릭 시 호출). */
	UFUNCTION(BlueprintCallable, Category = "Auto Battle")
	void ToggleAutoBattle() { SetAutoBattleEnabled(!bAutoBattleEnabled); }

	UFUNCTION(BlueprintPure, Category = "Auto Battle")
	bool IsAutoBattleEnabled() const { return bAutoBattleEnabled; }

	/* 이 카드 위젯을 지금 낼 수 있는지(마나 충분 + 시전 가능 + 침묵 봉인 아님) 판정. */
	UFUNCTION(BlueprintPure, Category = "Auto Battle")
	bool CanAutoPlayCard(UCNF_CardWidget* CardWidget) const;

	/* 이 카드 위젯의 현재 유효 코스트(강화/인챈트/동적 할인 반영). */
	UFUNCTION(BlueprintPure, Category = "Auto Battle")
	int32 GetCardEffectiveCost(UCNF_CardWidget* CardWidget) const;

	/* 오토 전투 상태가 바뀔 때 호출 (버튼 하이라이트/텍스트 등 UI 연출을 WBP에서 처리). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Auto Battle")
	void OnAutoBattleToggled(bool bEnabled);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

protected:

	// ─── 전투 카메라와 맞춘 레터박스 세이프 에어리어 ───────────────────────────────
	// 전투 카메라(ACNF_BattleCamera)는 화면이 MaxAspectRatio(기본 21:9)보다 넓어지면 그 이상을
	// 레터박스(검은 바)로 잘라낸다. 이 UI가 화면 전체 너비로 계속 늘어나 버리면 카메라가 실제로
	// 비추는 영역과 UI 영역이 어긋나므로, 이 위젯도 뷰포트 안에서 딱 그 비율까지만 차지하도록
	// SetDesiredSizeInViewport/SetPositionInViewport로 스스로를 중앙 정렬해 잘라준다(위젯 트리
	// 구조는 그대로 두고 "뷰포트 슬롯에서 차지하는 영역"만 좁히는 방식이라, 안쪽 자식들의
	// Anchors/퍼센트 배치는 그 좁아진 영역 기준으로 자동 재배치된다).

	// 레벨에서 ACNF_BattleCamera를 찾지 못했을 때(에디터 단독 미리보기 등) 대신 쓸 기본 최대
	// 비율. 실제로 카메라를 찾으면 그 카메라의 MaxAspectRatio가 우선 적용된다.
	UPROPERTY(EditDefaultsOnly, Category = "UI|Safe Area")
	float FallbackMaxAspectRatio = 21.f / 9.f;

	// 현재 뷰포트 크기/전투 카메라의 MaxAspectRatio를 기준으로, 이 위젯이 뷰포트 안에서 실제로
	// 차지할 영역(중앙 정렬, 최대 21:9)을 계산해 적용한다. NativeConstruct와 뷰포트 크기가 바뀔
	// 때(창 크기 변경/전체화면 전환/해상도 변경)마다 호출된다.
	void ApplyLetterboxSafeArea();

	void HandleViewportResized(FViewport* Viewport, uint32 Unused);


	// 덱 이벤트 수신용 래퍼 함수 (델리게이트의 매개변수 FName과 맞춰줍니다)
	UFUNCTION()
	void OnCardStateChanged(FName CardID);

	// 턴 넘기기 버튼 클릭 시 서버에 턴 종료 요청을 보내는 핸들러
	UFUNCTION()
	void OnEndTurnButtonClicked();

	// 턴 변경(플레이어 ↔ 몬스터) 시 턴 종료 버튼 활성화/비활성화 및 손패 UI 동기화
	UFUNCTION()
	void HandleTurnChanged(bool bIsPlayerTurn, int32 RoundNumber);

	// CardDropZone::OnCardDroppedInZone 구독 콜백. 실제 카드 사용(서버 RPC, 손패 갱신) 처리.
	// DropScreenPosition은 실제로 마우스를 놓은 화면 좌표(오토플레이처럼 실제 드롭이 없었던 경우엔
	// 드롭존 중앙으로 대체) - 사용 확정 이펙트가 "놓은 자리에서부터" 날아가도록 하는 데 쓰인다.
	UFUNCTION()
	void HandleCardDroppedInZone(class UCNF_CardWidget* DroppedCard, FVector2D DropScreenPosition);

	/* PendingPlayedEffectTimerHandle 만료 시 호출 - 미뤄뒀던 실제 손패 갱신(RefreshHandUI)을 실행한다. */
	UFUNCTION()
	void CommitDeferredHandRefresh();

	/* PendingPlayConfirmTimeoutHandle 만료 시 호출 - 서버 확인이 끝내 오지 않은(예: 카드 사용 거절)
	   pending 추적을 스스로 정리한다. */
	UFUNCTION()
	void ClearPendingPlayedCard();

	// 카드 드래그 시작 시 호출 → 거리 기반 타겟팅 활성화
	UFUNCTION()
	void HandleCardDragStarted(class UCNF_CardWidget* DraggedCard);

	// 카드 드래그 취소/완료 시 호출 → 하이라이트 해제
	UFUNCTION()
	void HandleCardDragEnded();

	// 카드 클릭 시 호출 → 적 툴팁 숨김
	UFUNCTION()
	void HandleCardClicked(class UCNF_CardWidget* ClickedCard);

	// 카드 호버 시작/종료 시 호출 → 주변 카드를 밀어내거나 제자리로 되돌리도록 부채꼴 재계산
	UFUNCTION()
	void HandleCardHoverStarted(class UCNF_CardWidget* HoveredCard);

	UFUNCTION()
	void HandleCardHoverEnded(class UCNF_CardWidget* HoveredCard);

	// ─── 오토 전투 내부 구현 ─────────────────────────────────────────────────

	/* ★★★ 오토 전투 "두뇌" ★★★
	   지금 낼 카드 한 장을 결정해 반환한다. 오토 전투의 카드 선택 전략을 바꾸려면 "이 함수 하나만"
	   갈아끼우면 된다(공격 우선/콤보 우선 등). 기본 구현(A안)은 "지금 낼 수 있는 카드 중 코스트가
	   가장 높은 카드"를 고르고, 없으면 턴 종료를 반환한다.
	   판정/코스트 헬퍼로 CanAutoPlayCard(), GetCardEffectiveCost() 를 그대로 재사용할 수 있다. */
	virtual FCNF_AutoPlayDecision DecideNextAutoPlay() const;

	/* 오토 전투 한 스텝: 두뇌에게 물어보고, 낼 카드가 있으면 드롭존으로 날린 뒤 실제 사용을 예약한다. */
	UFUNCTION()
	void AutoPlayStep();

	/* 날리는 연출이 끝난 카드를 실제로 사용(HandleCardDroppedInZone)하고 다음 스텝을 예약한다. */
	UFUNCTION()
	void AutoPlayCommitPendingCard();

	/* 진행 중인 오토 전투 타이머를 모두 정리한다. */
	void StopAutoPlayTimers();

	/* 카드 위젯을 현재 위치에서 드롭존 중앙까지 옮기기 위한 로컬 렌더 좌표 델타 계산. */
	FVector2D ComputeAutoPlayFlyDelta(UCNF_CardWidget* CardWidget) const;

	/* 플레이어 폰의 DeckComponent (없으면 nullptr). */
	UCNF_DeckComponent* GetPlayerDeck() const;

	/* 플레이어의 현재 마나(코스트). */
	float GetCurrentMana() const;

	/* 오토 전투 활성화 여부. */
	UPROPERTY(BlueprintReadOnly, Category = "Auto Battle")
	bool bAutoBattleEnabled = false;

	/* 카드가 드롭존까지 날아가는 연출 시간(초). 이 시간이 지나면 실제 사용 처리. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Battle")
	float AutoPlayCardFlyDuration = 0.28f;

	/* 카드 한 장을 사용한 뒤 다음 카드를 판단하기까지의 텀(초). 눈으로 따라갈 수 있는 속도. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Battle")
	float AutoPlayBetweenCardsDelay = 0.4f;

	/* 무한 루프 안전장치: 한 턴에 오토로 낼 수 있는 최대 카드 수. 초과 시 강제로 턴 종료. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Battle")
	int32 AutoPlayMaxCardsPerTurn = 50;

	/* 이번 턴에 오토로 사용한 카드 수(안전장치용). 내 턴 시작 시 0으로 리셋. */
	int32 AutoPlayCardsThisTurn = 0;

	/* 날리는 연출 중인, 곧 사용될 카드. */
	UPROPERTY()
	TWeakObjectPtr<UCNF_CardWidget> AutoPlayPendingCard;

	FTimerHandle AutoPlayStepTimerHandle;
	FTimerHandle AutoPlayCommitTimerHandle;

	// ─── 카드 사용 확정 이펙트 ───────────────────────────────────────────────
	// RefreshHandUI는 손패 슬롯을 인덱스 기준으로 재사용(다른 카드 내용으로 relabel)하기 때문에,
	// 서버 확인 직후 곧바로 RefreshHandUI를 부르면 "방금 사용한 카드"의 위젯이 다른 카드로
	// 바뀌어버린 채로 이펙트가 재생될 수 있다. 그래서 확인된 순간 이펙트만 먼저 재생하고,
	// 그 이펙트가 끝난 뒤에야 실제 RefreshHandUI(relabel/제거)를 실행한다.

	/* 카드 사용 확정 이펙트(PlayUsedEffect) 재생 시간(초). 이 시간만큼 RefreshHandUI를 미룬다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Play")
	float CardUsedEffectDuration = 0.35f;

	/* HandleCardDroppedInZone에서 서버 확인을 기다리기 시작한 뒤 이 시간(초)이 지나도 확인이 없으면
	   (서버가 카드 사용을 거절한 경우) pending 추적을 스스로 정리한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Play")
	float PendingPlayConfirmTimeout = 2.0f;

	/* 방금 드롭존에 드롭해 서버 확인을 기다리는 중인 카드. */
	UPROPERTY()
	TWeakObjectPtr<UCNF_CardWidget> PendingPlayedCardWidget;

	/* 위 카드의 CardID. OnCardStateChanged가 알려주는 CardID와 비교해 "내가 방금 드롭한 그 카드"의
	   확인이 맞는지 판별하는 용도. */
	FName PendingPlayedCardID = NAME_None;

	/* 실제로 마우스를 놓은 화면(절대) 좌표. 사용 확정 시 생성하는 이펙트 고스트가 이 위치에서부터
	   드롭존 중앙으로 날아가게 하는 데 쓰인다. */
	FVector2D PendingPlayedDropPosition = FVector2D::ZeroVector;

	FTimerHandle PendingPlayedEffectTimerHandle;
	FTimerHandle PendingPlayConfirmTimeoutHandle;

	/* 사용 확정 이펙트 전용으로 임시 생성되는 카드 복제본("고스트"). 실제 손패 위젯(RefreshHandUI가
	   관리)과는 완전히 분리된 별도 위젯이라, 부채꼴 재배치 등 손패 로직에 전혀 영향을 주지 않는다.
	   이펙트가 끝나면(CommitDeferredHandRefresh) 제거된다. */
	UPROPERTY()
	TWeakObjectPtr<UCNF_CardWidget> PendingPlayedEffectGhost;

	/* PendingPlayedDropPosition(놓은 자리)에서 CardDropZone 중앙까지의 로컬 렌더 좌표 델타.
	   고스트 위젯은 갓 생성되어 자체 지오메트리가 아직 없을 수 있으므로, 대신 이미 유효한
	   CardHandCanvas/CardDropZone의 지오메트리로 계산한다(같은 캔버스 자식이라 좌표계가 동일). */
	FVector2D ComputeDropToZoneCenterLocalDelta(const FVector2D& DropAbsolutePosition) const;

	/* 오토 전투 토글 버튼 (WBP에 "AutoBattleButton" 이름으로 배치하면 자동 바인딩). */
	UPROPERTY(meta = (BindWidgetOptional))
	class UButton* AutoBattleButton;

	/* 오토 전투 회전 링 이미지 (WBP에 "AutoBattleRing" 이름으로 배치하면 자동 바인딩).
	   오토 전투가 켜져 있는 동안 NativeTick에서 매 프레임 회전하고, 꺼지면 0도로 정지한다.
	   안쪽 고정 코어(교차 검)는 별도 Image 위젯으로 두면 함께 돌지 않고 고정된다.
	   ⚠️ RenderTransform Pivot을 (0.5, 0.5)로 두어야 중심축으로 회전한다(기본값). */
	UPROPERTY(meta = (BindWidgetOptional))
	class UImage* AutoBattleRing;

	/* 오토 전투 링 회전 속도(초당 도). 양수=시계방향(이미지 화살표 방향과 일치). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Auto Battle")
	float AutoBattleRingSpinSpeed = 180.f;

	/* 현재 누적된 링 회전 각도(도). NativeTick이 갱신. */
	float AutoBattleRingAngle = 0.f;

	UFUNCTION()
	void OnAutoBattleButtonClicked();

	/* 매 프레임 링 회전 갱신(NativeTick에서 호출). 오토 전투 ON이면 회전, OFF면 0도 정지. */
	void TickAutoBattleRing(float InDeltaTime);

	// 전투 종료 시 호출 엘리트/보스 승리면 릴릭 팝업을 띄우게 하는 쪽입니당
	UFUNCTION()
	void HandleBattleFinished(bool bIsPlayerVictory, FCNF_BattleReward RewardData);


	// 매 프레임 커서-적 화면 거리로 드래그 타겟 갱신
	virtual void NativeTick(const FGeometry& AllottedGeometry, float InDeltaTime) override;

	// 플레이어 마나(코스트) 어트리뷰트 변경 시 호출되어 CostText를 갱신
	void HandleManaAttributeChanged(const FOnAttributeChangeData& Data);

	// CostText에 실제로 값을 세팅. 델리게이트가 이미 새 값을 넘겨주므로 재조회 없이 바로 사용.
	void SetCostText(float ManaValue);

	// 드래그 중 하이라이트된 현재 타겟 적
	UPROPERTY()
	TObjectPtr<ACNF_CharacterBase> CurrentDragTarget;

	// ─── 적 의도 설명 위젯 (커서 아래 적을 감지해 머리 위에 표시) ───

	// 커서를 적 몸통 위에 올렸을 때 띄울 의도 설명 위젯 클래스 (에디터에서 WBP 지정)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	TSubclassOf<UCNF_EnemyIntentDescription> EnemyIntentDescriptionClass;

	// 지연 생성되는 설명 위젯 런타임 인스턴스
	UPROPERTY()
	TObjectPtr<UCNF_EnemyIntentDescription> EnemyIntentDescription;

	// 현재 마우스가 위에 올라가 있는 적 (없으면 nullptr)
	UPROPERTY()
	TObjectPtr<ACNF_CharacterBase> CurrentHoveredEnemy;

	// 적 몸통 호버 판정용 화면 거리(뷰포트 픽셀). 커서와 적의 화면 거리가 이 값 이하면 호버로 인식.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	float IntentDescHoverRadius = 90.0f;

	// 설명 위젯을 적 머리 위로 올릴 월드 높이(언리얼 유닛). 적 위치(캡슐 중심) 기준 +Z.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	float IntentDescHeadWorldOffsetZ = 180.0f;

	// 머리 위 투영 지점에서 화면상 미세 조정 오프셋(뷰포트 픽셀). 음수 Y면 위로.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	FVector2D IntentDescScreenOffset = FVector2D(0.0f, -10.0f);

	// 드래그 중이 아닐 때 커서 아래 적을 찾아 의도 설명 위젯을 표시/갱신한다.
	void UpdateEnemyIntentDescription();

	// 설명 위젯을 숨기고 현재 호버 대상을 초기화한다.
	void HideEnemyIntentDescription();

	// 캐싱된 BattleManager
	UPROPERTY()
	TWeakObjectPtr<ACNF_BattleManager> CachedBattleManager;

	// 카드 드래그가 진행 중인지 여부
	bool bIsCardDragging = false;

	// 현재 마우스 호버 중인 카드 (없으면 nullptr). 부채꼴 재계산 시 주변 카드를 밀어낼 기준으로 사용.
	UPROPERTY()
	TObjectPtr<UCNF_CardWidget> CurrentHoveredCard;

	// 호버 중인 카드의 바로 옆 칸이 밀려나는 거리(픽셀). 더 먼 카드일수록 거리에 반비례해 약하게 밀린다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	float HoverNeighborPushDistance = 45.0f;

	// 화면 하단에 위치할 카드가 담기는 컨테이너 (UMG 디자이너에서 동일한 이름으로 생성 필수)
	UPROPERTY(meta = (BindWidget))
	UCanvasPanel* CardHandCanvas;

	// 턴 넘기기 버튼 (UMG 디자이너에서 동일한 이름으로 생성 필수)
	UPROPERTY(meta = (BindWidget))
	UButton* EndTurnButton;

	// 카드를 여기에 드롭해야만 실제로 사용됨(화면 전체가 아닌 전용 구역). UMG 디자이너에서
	// 원하는 위치/크기로 배치하고 이름을 동일하게 맞출 것.
	UPROPERTY(meta = (BindWidget))
	UCNF_CardDropZone* CardDropZone;

	// 상단 상태바(지도 보기/설정/마스터덱 버튼 + 층수/골드/체력 표시) 위젯. 코드로 생성하지 않고
	// WBP_DungeonUI 디자이너 안에 "StatusBar"라는 이름으로 직접 배치해야 한다(선택 바인딩이라
	// 없어도 컴파일은 되지만, 없으면 지도 버튼으로 노드맵을 열 수 없다).
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCNF_DungeonStatusBar> StatusBar;

	// BorrowStatusBar가 처음 호출될 때 StatusBar의 그 당시 부모 패널을 기억해둔다 - ReclaimStatusBar가
	// 되돌릴 "원래 자리". RemoveFromParent 이후엔 GetParent()로 다시 알아낼 수 없어서 미리 캐싱해야 한다.
	UPROPERTY()
	TWeakObjectPtr<UPanelWidget> StatusBarHomeParent;

	// 지금 상태바를 빌려간 화면(가장 최근에 BorrowStatusBar를 호출한 쪽). ReclaimStatusBar가 이
	// 값과 호출자가 다르면 무시한다 - 늦게 들어온 반납 호출이 그 사이 새로 빌려간 다른 화면에서
	// 상태바를 가로채가는 것을 막기 위함(예: 페이드아웃 애니메이션 때문에 반납이 지연되는 동안
	// 다음 화면이 먼저 열리는 경우).
	UPROPERTY()
	TWeakObjectPtr<UUserWidget> StatusBarCurrentBorrower;

	// StatusBar를 화면 상단에 가로로 꽉 채워 붙이는 앵커/정렬을 적용한다. ReclaimStatusBar로
	// WBP_DungeonUI 안의 원래 슬롯(CanvasPanelSlot/OverlaySlot)에 되돌릴 때 재사용.
	void DockStatusBarToTop(UPanelSlot* TargetSlot) const;

	// BorrowStatusBar가 StatusBar를 뷰포트에 띄울 때 쓰는 ZOrder. 상점(10)/휴식터(10)/이벤트(10)/
	// 지도 선택(50)보다 높아야 그 위에 보인다.
	static constexpr int32 ZOrder_BorrowedStatusBar = 200;

	// 덱에 남은 카드 숫자 텍스트
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* DeckCountText;

	// 묘지에 쌓여 다음 덱 소진 시 덱으로 다시 셔플되어 돌아올 카드 수를 표시.
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* DeckReturnCountText;

	// 남은 마나(코스트)를 표시할 텍스트. UMG 디자이너에서 이름을 "CostText"로 맞춰서 배치.
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* CostText;

	/* 카드 전체 목록 팝업 UI 클래스 (에디터에서 WBP_CardListPopupUI 지정) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	TSubclassOf<class UCNF_CardListPopupUI> CardListPopupClass;

	/* 덱/버린 카드/소멸 덱/마스터 덱 조회 클릭 버튼들 (옵션) */
	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Btn_DrawPile;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Btn_DiscardPile;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Btn_MasterDeck;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Btn_ExhaustPile;


	// 동적으로 생성할 카드 위젯의 블루프린트 클래스 (에디터에서 WBP_Card 지정 필요)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	TSubclassOf<class UCNF_CardWidget> CardWidgetClass;


	// --- 곡선 배치 수학 연산을 위한 세팅 값 ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	float CardSpacing = 120.0f;     // 카드 간의 가로 간격

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	float CurveStrength = 15.0f;    // 굴곡 강도 (양 끝으로 갈수록 Y축으로 내려가는 정도)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	float RotationStrength = 6.0f;  // 카드 회전 강도 (각도)

	// 드래그 타겟팅 판정 반경 (뷰포트 픽셀). 커서와 적의 화면 거리가 이 값 이하면 타겟으로 인식.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	float TargetingRadius = 150.0f;

	// 카드가 여러 장 한꺼번에 등장할 때 각 장 사이에 줄 지연 시간(초). 값이 클수록 한 장씩 나오는
	// 느낌이 뚜렷해진다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	float CardDrawStaggerDelay = 0.12f;

	// 손패에 보이는 카드 한 장의 크기(가로, 세로 픽셀). WBP_Card 내부를 직접 열어 고치지 않아도
	// 여기서 한 번에 조절할 수 있다 - 새로 뽑히는 카드와 사용 확정 이펙트 고스트 모두 이 크기로
	// 생성된다(UCNF_CardWidget::SetCardVisualSize가 BaseCardVisualSize 대비 비율만큼 카드
	// 전체를 RenderScale로 확대/축소). 기본값은 UCNF_CardWidget 자체의 기본 크기와 동일.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	FVector2D HandCardSize = FVector2D(150.f, 300.f);

	// 현재 손패 순서(DeckComponent::Hand)에 대응하는 카드 위젯들. RefreshHandUI가 매번 전부
	// 파괴/재생성하지 않고 이 배열을 기준으로 재사용/추가/제거를 판단해, 카드 한 장을 사용해도
	// 나머지 카드들이 새로 등장 애니메이션을 타지 않고 자연스럽게 자리를 당겨 채우도록 한다.
	UPROPERTY()
	TArray<TObjectPtr<UCNF_CardWidget>> ActiveCardWidgets;

	// 화면 하단 카드의 Y축 기본 오프셋 보정 (음수일수록 위로 올라와 하단 잘림 방지)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Settings")
	float HandBaseYOffset = -25.0f;

public:
	// ─── 슬더스 스타일 타겟팅 화살표 설정 (Targeting Arrow Settings) ───

	/* 화살촉(머리) 텍스처 에셋 (미지정 시 /Game/Art/Icons/Arrow 기본 사용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow")
	TObjectPtr<class UTexture2D> ArrowHeadTexture;

	/* 화살표 몸통 점(도트) 텍스처 에셋 (미지정 시 /Game/Art/Icons/Widget/AutoBattle_Ring 기본 사용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow")
	TObjectPtr<class UTexture2D> ArrowDotTexture;

	/* 기본 조준 시 화살표 색상 (사이버 네온 시안) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow")
	FLinearColor ArrowDefaultColor = FLinearColor(0.0f, 0.85f, 1.0f, 1.0f);

	/* 적 몬스터 조준(락온) 시 화살표 색상 (네온 레드/오렌지) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow")
	FLinearColor ArrowLockedOnColor = FLinearColor(1.0f, 0.22f, 0.08f, 1.0f);

	/* 베지어 곡선을 구성하는 도트 세그먼트 개수 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow", meta = (ClampMin = "4", ClampMax = "32"))
	int32 NumArrowSegments = 14;

	/* 시작점(카드) 근처 최소 도트 크기 (픽셀) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow", meta = (ClampMin = "2.0", ClampMax = "64.0"))
	float ArrowMinDotSize = 8.0f;

	/* 끝점(화살촉) 근처 최대 도트 크기 (픽셀) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow", meta = (ClampMin = "4.0", ClampMax = "128.0"))
	float ArrowMaxDotSize = 24.0f;

	/* 기본 조준 시 화살촉 크기 (픽셀) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow", meta = (ClampMin = "10.0", ClampMax = "256.0"))
	float ArrowHeadSize = 38.0f;

	/* 적 조준(락온) 시 화살촉 크기 (픽셀) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow", meta = (ClampMin = "10.0", ClampMax = "256.0"))
	float ArrowHeadLockedOnSize = 46.0f;

	/* 베지어 곡선 최소 아치 높이 (픽셀) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow", meta = (ClampMin = "50.0", ClampMax = "800.0"))
	float ArrowArcHeightMin = 150.0f;

	/* 베지어 곡선 최대 아치 높이 (픽셀) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow", meta = (ClampMin = "100.0", ClampMax = "1200.0"))
	float ArrowArcHeightMax = 420.0f;

	/* 타겟 조준 시 화살표 끝을 적 중심에 강제로 고정(스냅)할지 여부. false(기본값)면 마우스 커서를 부드럽게 계속 추적하여 멈추는 이질감을 제거합니다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow")
	bool bSnapArrowToTarget = false;

	/* 타겟 조준 시 적 중심으로 부드럽게 끌어당기는 자석 강도 (0.0 = 마우스 커서 100% 추적, 1.0 = 적 중심 완전 고정) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card UI|Targeting Arrow", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ArrowMagnetStrength = 0.0f;

private:
	/* ⭐️ 마나 어트리뷰트 변동 델리게이트 바인딩 핸들 (NativeDestruct 수명 주기 안전 언바인딩용) */
	FDelegateHandle ManaAttributeDelegateHandle;

	/* 현재 활성화된 인스턴스 약참조 */
	static TWeakObjectPtr<UCNF_DungeonWidget> ActiveDungeonWidgetInstance;
};
