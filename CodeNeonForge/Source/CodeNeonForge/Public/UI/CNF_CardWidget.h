// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "Data/CNF_CardDataRow.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_CardWidget.generated.h"

/**
 * 
 */
class UTextBlock;
class USizeBox;
class UDataTable;
class UImage;
class UCNF_CardWidget;

/* 좌클릭 감지 시 브로드캐스트. 전투 손패에서는 아무도 구독하지 않아 기존 드래그 동작에 영향 없음.
   카드 보상 드래프트처럼 "클릭 = 선택"인 화면에서 구독해서 사용한다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardWidgetClicked, UCNF_CardWidget*, ClickedCard);

/* 드래그 시작 / 취소 시 브로드캐스트. DungeonWidget이 구독해 거리 기반 타겟팅을 켜고 끈다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardDragStarted, UCNF_CardWidget*, DraggedCard);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCardDragEnded);

/* 마우스 호버 시작/종료 시 브로드캐스트. DungeonWidget이 구독해 주변 카드를 밀어내는 재배치를 트리거한다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardHoverStarted, UCNF_CardWidget*, HoveredCard);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardHoverEnded, UCNF_CardWidget*, HoveredCard);

UCLASS()
class CODENEONFORGE_API UCNF_CardWidget : public UCNF_WidgetBase, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardWidgetClicked OnCardWidgetClicked;

	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardDragStarted OnCardDragStarted;

	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardDragEnded OnCardDragEnded;

	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardHoverStarted OnCardHoverStarted;

	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardHoverEnded OnCardHoverEnded;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// 마우스 호버 및 클릭 이벤트 오버라이드
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// 드롭존 밖에서 취소되지도, RefreshHandUI로 갱신되지도 않은 채 일정 시간이 지나면(예: 서버가
	// 카드 사용을 거절한 경우) 카드가 손패에서 영원히 사라져 보이지 않도록 강제로 다시 표시한다.
	void RestoreVisibilityFailsafe();

	// 드래그 시작 시 켠 위 타이머 핸들
	FTimerHandle DragVisibilityFailsafeHandle;

	// 현재 드래그 중 마우스 커서를 따라다니는 드래그 비주얼(고스트) 위젯. 안전장치 타이머가
	// 발동했을 때(=사용자가 아직 마우스를 놓지 않아 드래그가 계속 진행 중일 수 있는 상황) 이
	// 고스트를 강제로 숨기기 위해 참조를 들고 있는다. 드래그가 정상 종료되면 비워진다.
	UPROPERTY()
	TWeakObjectPtr<UCNF_CardWidget> ActiveDragVisualWidget;

public:
	// 부채꼴 배치가 이 카드가 도달해야 할 목표 위치/회전. DungeonWidget::UpdateCardLayout()이
	// 매번 호출해 목표만 갱신하고, 실제 이동은 NativeTick의 보간이 담당한다.
	UFUNCTION(BlueprintCallable, Category = "Card|Layout")
	void SetLayoutTarget(FVector2D InTranslation, float InRotationAngle);

	// 손패에 처음 등장할 때: 화면 아래(패 더미 위치)에서 목표 자리로 미끄러지듯 등장.
	// InStaggerDelay 만큼 대기했다가 움직이기 시작해, 여러 장을 순서대로 나오게 만들 수 있다.
	UFUNCTION(BlueprintCallable, Category = "Card|Layout")
	void PlayDrawInAnimation(float InStaggerDelay);

	// 드래그 취소 또는 카드 사용 거절로 손패에 복귀할 때. 살짝 어긋난 지점에서 시작해 제자리로
	// 부드럽게 되돌아가며(settle) 다시 나타나는 연출.
	UFUNCTION(BlueprintCallable, Category = "Card|Layout")
	void PlayReturnToHandAnimation();

	// 오토 전투: 카드를 InLocalDelta(로컬 렌더 좌표) 만큼 목표로 부드럽게 이동시켜, 실제 드래그처럼
	// 드롭존까지 날아가는 연출을 만든다. 실제 이동은 NativeTick의 기존 부채꼴 보간이 담당한다.
	UFUNCTION(BlueprintCallable, Category = "Card|Layout")
	void PlayAutoPlayFlyTo(FVector2D InLocalDelta);

	// 카드 사용 확정 시 DungeonWidget이 "놓은 자리"에 만드는 임시 복제본(고스트) 전용 연출:
	// InLocalDelta(드롭존 방향) 쪽으로 빨려들어가듯 이동하며 작아지고 페이드아웃되어 사라진다.
	// 실제 이동/축소/페이드는 기존 NativeTick 보간이 처리한다.
	UFUNCTION(BlueprintCallable, Category = "Card|Layout")
	void PlayUsedEffect(FVector2D InLocalDelta);

	// RefreshHandUI가 위젯을 재사용(다른 카드 내용으로 교체)할 때, 이전에 드래그로 숨겨져 있었을
	// 수도 있는 상태(숨김/타이머/불투명도)를 안전하게 초기화한다.
	UFUNCTION(BlueprintCallable, Category = "Card|Layout")
	void ResetDragVisualState();

	/* 외부 UI(상점 구매 버튼 등)에서 카드 클릭 이벤트를 직접 트리거 */
	UFUNCTION(BlueprintCallable, Category = "Card")
	void TriggerCardClicked();

	/* ⚡️ 카드 UI 재갱신 더티 플래그 마킹 (다음 틱에서 1회만 UpdateCardUI 실행) */
	UFUNCTION(BlueprintCallable, Category = "Card|UI")
	void MarkCardUIDirty();

private:
	// 호버 확대/들어올림/그리기 순서를 즉시(보간 없이) 평상시 상태로 되돌린다.
	// 드래그 중엔 MouseLeave가 발생하지 않을 수 있어, 손패 복귀/재사용 시점에 안전하게 호출한다.
	// bResetZOrder=false: NativeConstruct처럼 캔버스 슬롯이 아직 Slate 패널에 붙기 전에는 SetZOrder가 엔진 ensure(SConstraintCanvas)를 터뜨린다.
	void ResetHoverVisualState(bool bResetZOrder = true);

	/* ⚡️ ASC 어트리뷰트 바인딩 및 이벤트 드리븐 갱신 관리 */
	void BindOwnerAttributes();
	void UnbindOwnerAttributes();
	void HandleOwnerAttributeChanged(const struct FOnAttributeChangeData& ChangeData);

	/* 어트리뷰트 변동 감지용 델리게이트 핸들 */
	FDelegateHandle StrengthChangedHandle;
	FDelegateHandle DexterityChangedHandle;
	FDelegateHandle BlockChangedHandle;
	FDelegateHandle WeakChangedHandle;
	FDelegateHandle ManaChangedHandle;
	FDelegateHandle HealthChangedHandle;

	TWeakObjectPtr<class UAbilitySystemComponent> BoundASC;
	bool bCardUIDirty = false;

protected:
	// --- 부채꼴 배치 보간용 상태 (NativeTick에서 Current를 Target으로 서서히 보간) ---
	FVector2D CurrentTranslation = FVector2D::ZeroVector;
	float CurrentRotationAngle = 0.f;
	float CurrentOpacity = 1.f;

	FVector2D TargetTranslation = FVector2D::ZeroVector;
	float TargetRotationAngle = 0.f;
	float TargetOpacity = 1.f;

	// 0보다 크면 아직 등장 대기 중 (이 시간 동안은 스폰 지점에 고정되고 보간을 시작하지 않는다)
	float RevealDelayRemaining = 0.f;

	// 보간 속도 (클수록 목표에 빨리 도달)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Layout")
	float LayoutInterpSpeed = 12.0f;

	// 카드 등장 시 시작하는 스폰 지점 (앵커 기준 오프셋, 화면 아래쪽 = 패 더미 위치를 흉내)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Layout")
	FVector2D DrawInSpawnOffset = FVector2D(0.f, 320.f);

	// 손패 복귀(취소/거절) 시 살짝 어긋나게 시작할 오프셋
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Layout")
	FVector2D ReturnSettleOffset = FVector2D(0.f, 40.f);

	// --- 호버 시 CardVisualRoot 확대/들어올림 보간용 상태 (NativeTick에서 별도로 보간) ---
	FVector2D VisualRootCurrentScale = FVector2D(1.f, 1.f);
	FVector2D VisualRootTargetScale = FVector2D(1.f, 1.f);
	FVector2D VisualRootCurrentTranslation = FVector2D::ZeroVector;
	FVector2D VisualRootTargetTranslation = FVector2D::ZeroVector;

	// 호버 보간 속도 (클수록 목표에 빨리 도달)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Hover")
	float HoverInterpSpeed = 14.0f;

	// 호버 시 CardVisualRoot 확대 배율
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Hover")
	FVector2D HoverScale = FVector2D(1.15f, 1.15f);

	// 호버 시 CardVisualRoot가 위로 들어올려지는 오프셋
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Hover")
	FVector2D HoverLiftOffset = FVector2D(0.f, -30.f);

protected:
	// 호버 애니메이션을 적용할 내부 시각적 루트 컨테이너
	UPROPERTY(meta = (BindWidget))
	USizeBox* CardVisualRoot;

	// CardVisualRoot는 내부적으로 Scale Box + 고정 크기 Size Box + Retainer Box 구조로 되어 있어
	// (WBP_CardWidget 계층 참고), CardVisualRoot 자체의 Width/Height Override는 실제 렌더 크기에
	// 전혀 영향을 주지 않는다. 그래서 크기 조절은 이 "기준(디자인) 크기" 대비 비율을 계산해 카드
	// 위젯 전체(this)를 RenderScale로 확대/축소하는 방식으로 처리한다 - CardVisualRoot 자신의
	// RenderScale은 호버 확대 효과 전용이라 건드리지 않고, this의 스케일이 그 위에 곱해진다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card|Layout")
	FVector2D BaseCardVisualSize = FVector2D(150.f, 300.f);

	// 실제로 적용하고 싶은 카드 크기. SetCardVisualSize()가 BaseCardVisualSize 대비 비율을
	// 계산해 RenderScale로 적용한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card|Layout")
	FVector2D CardVisualSize = FVector2D(150.f, 300.f);

public:
	UPROPERTY(BlueprintReadWrite, Category = "Card")
	FName CardID;

	// CardVisualSize / BaseCardVisualSize 비율(RenderScale로 적용될 값). 드래그 고스트처럼
	// 이 배율 위에 추가 연출(들어올림 등)을 곱해서 합성해야 하는 곳에서 사용한다.
	UFUNCTION(BlueprintPure, Category = "Card|Layout")
	FVector2D GetBaseScaleFactor() const;

	// CardVisualSize를 바꾸고 즉시 RenderScale에 반영한다(카드 생성 직후 외부에서 호출해
	// 크기를 조절할 때 사용. WBP_Card 내부를 직접 고칠 필요가 없다).
	UFUNCTION(BlueprintCallable, Category = "Card|Layout")
	void SetCardVisualSize(FVector2D InSize);

	UPROPERTY(BlueprintReadWrite, Category = "Card")
	int32 HandIndex;

	// 데이터 테이블을 받아와서 UI를 갱신하는 함수
	UFUNCTION(BlueprintCallable, Category = "Card")
	void UpdateCardUI(UDataTable* CardDataTable);

	/* 강화 미리보기(제련 화면 등) 모드 여부. true일 때만 변경된 수치를 초록색으로 하이라이트 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Upgrade")
	bool bIsUpgradePreview = false;

	/* 강화 미리보기 모드 설정 (true: 초록색 하이라이트, false: 일반 기본 흰색 텍스트) */
	UFUNCTION(BlueprintCallable, Category = "Card|Upgrade")
	void SetUpgradePreviewMode(bool bInPreview);

	/* 🧪 카드 인챈트(마법 부여) 미리보기용 임시 지정 속성 (None이 아니면 DT_CardData 대신 이 속성으로 UI 표기) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Enchantment")
	ECNF_CardEnchantment PreviewEnchantment = ECNF_CardEnchantment::None;

	/* 🔇 이 카드가 침묵(Silence) 상태이상에 지정되었는지 여부 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Silence")
	bool bIsSilenced = false;

	/* 🔇 다른 침묵 카드가 사용되어 이번 턴 동안 사용이 봉인(Lock)되었는지 여부 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Silence")
	bool bIsSilenceLocked = false;

	/* 🔇 침묵 상태 및 봉인 락 지정 (UI 시각적 효과 동기화) */
	UFUNCTION(BlueprintCallable, Category = "Card|Silence")
	void SetSilenceState(bool bInSilenced, bool bInSilenceLocked);

protected:
	// 드래그 시 데이터 유지 및 수치 갱신용 캐시
	UPROPERTY()
	UDataTable* CachedCardDataTable = nullptr;

	UPROPERTY()
	TWeakObjectPtr<class ACNF_BattleManager> CachedBattleManager;

protected:
	// 카드에 들어갈 텍스트
	UPROPERTY(meta = (BindWidget))
	UTextBlock* CardNameText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* EnergyCostText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* DescriptionText;

	/* ⭐️ 카드 인챈트(마법 부여) 배지 표시용 선택적 텍스트 위젯 */
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* EnchantmentText;
	
	//카드에 들어갈 이미지
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* CardBackgroundImage;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* CardImage;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* EnergyCostImage;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* DescriptionImage;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* CardNameImage;

	/* ⭐️ 카드 인챈트(마법 부여) 아이콘 이미지 표시용 선택적 위젯들 (다양한 UMG 블루프린트 이름 호환) */
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* EnchantmentIconImage;

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* Image_EnchantmentIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* Image_Enchantment;

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* Image_EnchantIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* Image_Enchant;
};
