// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_CardUpgradeModal.generated.h"

class UTextBlock;
class UButton;
class UScrollBox;
class UWidget;
class UNamedSlot;
class UDataTable;
class UCNF_GameInstance;
class UCNF_CardWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardUpgraded, FName, UpgradedCardID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCardUpgradeCancelled);

/**
 * 슬레이 더 스파이어 정통 2단계 제련 모달 UI:
 * 1단계: 덱 카드 그리드 목록
 * 2단계: 카드 클릭 시 [Before ➔ After] 비교 미리보기 및 제련 확정 창
 */
UCLASS()
class CODENEONFORGE_API UCNF_CardUpgradeModal : public UCNF_PopupBaseUI, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	virtual void ClosePopup() override;

	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

protected:
	// ─── 1단계: 덱 카드 목록 뷰 ───────────────────────────────────────────────────

	/* 1단계 덱 목록 메인 패널 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UWidget> Panel_DeckView;

	/* 모달 제목 텍스트 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_ModalTitle;

	/* 미강화 카드들이 나열되는 스크롤 박스 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UScrollBox> ScrollBox_DeckCards;

	/* 그리드 나열용 랩 박스 (슬레이 더 스파이어 스타일 그리드 배치) */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<class UWrapBox> WrapBox_DeckCards;

	/* 1단계 닫기/취소 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Cancel;

	// ─── 2단계: ⭐️ Before & After 비교 확인 오버레이 ───────────────────────────────

	/* 2단계 확인 오버레이 전체 위젯 (기본 Collapsed) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ConfirmOverlay;

	/* 강화 전 기본 카드 슬롯 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UNamedSlot> NamedSlot_BeforeCard;

	/* 강화 후 + 카드 슬롯 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UNamedSlot> NamedSlot_AfterCard;

	/* 제련 확정 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_ConfirmUpgrade;

	/* 다시 고르기 / 뒤로가기 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_BackToGrid;

	// ─── 데이터 & 위젯 클래스 ──────────────────────────────────────────────────────

	/* 카드 데이터테이블 에셋 (DT_CardData) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> CardDataTable;

	/* 카드 슬롯 위젯 클래스 (WBP_CardWidget) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> CardWidgetClass;

	// ─── 레이아웃 설정 ──────────────────────────────────────────────────────────────

	/* 모달 내 덱 카드 축소 배율 (기본 0.78f: 210x300 크기의 카드를 약 164x234로 축소하여 스크롤 박스 및 그리드에서 테두리/여백 잘림 없이 온전히 표시) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CardUpgrade|Layout", meta = (ClampMin = "0.4", ClampMax = "1.5"))
	float CardScaleInDeckView = 0.78f;

	/* 각 카드 슬롯 외부 여백 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CardUpgrade|Layout")
	FMargin CardSlotPadding = FMargin(8.f, 10.f);

	/* 덱 뷰에 동적으로 생성된 카드 위젯 목록 (델리게이트 언바인딩 및 GC 보호) */
	UPROPERTY()
	TArray<TObjectPtr<UCNF_CardWidget>> SpawnedCardWidgets;

public:
	// ─── 델리게이트 & 선택 상태 ───────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Upgrade")
	FOnCardUpgraded OnCardUpgraded;

	UPROPERTY(BlueprintAssignable, Category = "Upgrade")
	FOnCardUpgradeCancelled OnUpgradeCancelled;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrade")
	int32 SelectedDeckIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrade")
	FName SelectedCardID = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Upgrade")
	FName UpgradedCardID = NAME_None;

public:
	// ─── 제련 상호작용 인터페이스 ─────────────────────────────────────────────────

	/* 덱 미강화 카드 목록 로딩 */
	UFUNCTION(BlueprintCallable, Category = "Upgrade")
	void RefreshDeckList();

	/* 1단계에서 카드를 클릭하여 2단계 비교 확인 창으로 진입 */
	UFUNCTION(BlueprintCallable, Category = "Upgrade")
	void SelectCardForUpgrade(int32 DeckIndex, FName InCardID);

	/* 2단계에서 '다시 고르기'를 눌러 1단계 덱 목록으로 복귀 */
	UFUNCTION(BlueprintCallable, Category = "Upgrade")
	void CancelCardSelection();

	/* 2단계에서 '제련 확정' 실행 */
	UFUNCTION(BlueprintCallable, Category = "Upgrade")
	void ConfirmCardUpgrade();

private:
	UFUNCTION()
	void HandleCardWidgetClicked(UCNF_CardWidget* ClickedCardWidget);

	UFUNCTION()
	void OnConfirmButtonClicked();

	UFUNCTION()
	void OnBackToGridButtonClicked();

	UFUNCTION()
	void OnCancelButtonClicked();

	void UpdatePreviewCards();
	UCNF_GameInstance* GetCNFGameInstance() const;

	bool bUpgraded = false;
};
