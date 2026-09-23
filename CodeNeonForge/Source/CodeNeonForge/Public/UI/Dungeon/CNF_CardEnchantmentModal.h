// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Data/CNF_CardDataRow.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_CardEnchantmentModal.generated.h"

class UTextBlock;
class UButton;
class UScrollBox;
class UWrapBox;
class UWidget;
class UNamedSlot;
class UDataTable;
class UCNF_CardWidget;
class UImage;
class UBackgroundBlur;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCardEnchanted, int32, DeckIndex, FName, CardID, ECNF_CardEnchantment, Enchantment);

/**
 * 이벤트 룸 등에서 지정된 카드 마법 부여(인챈트) 2단계 모달 UI:
 * 1단계: 덱 카드 그리드 목록 뷰 (지정 마법 부여 가능한 카드를 골라 클릭)
 * 2단계: 지정된 마법 부여 속성 적용 프리뷰 및 확정 오버레이
 */
UCLASS()
class CODENEONFORGE_API UCNF_CardEnchantmentModal : public UCNF_PopupBaseUI, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	UCNF_CardEnchantmentModal(const FObjectInitializer& ObjectInitializer);

	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

protected:
	// ─── 0. 배경 딤 & 블러 (BindWidgetOptional) ──────────────────────────────────
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UImage> Image_DimBackground;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UBackgroundBlur> BackgroundBlur_Dim;

	// ─── 1단계: 덱 카드 목록 뷰 ───────────────────────────────────────────────────

	/* 1단계 덱 목록 메인 패널 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UWidget> Panel_DeckView;

	/* 모달 제목 텍스트 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_ModalTitle;

	/* 덱 카드 나열 스크롤 박스 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UScrollBox> ScrollBox_DeckCards;

	/* 덱 카드 그리드 배치용 랩 박스 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UWrapBox> WrapBox_DeckCards;

	/* 1단계 닫기/취소 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Cancel;

	// ─── 2단계: ⭐️ 마법 부여 프리뷰 및 확정 오버레이 ─────────────────────────────

	/* 2단계 오버레이 전체 위젯 (기본 Collapsed) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ConfirmOverlay;

	/* 마법 부여 전 원본 카드 슬롯 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UNamedSlot> NamedSlot_OriginalCard;

	/* 마법 부여 후 예상 카드 슬롯 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UNamedSlot> NamedSlot_EnchantedPreviewCard;

	/* 2단계 중앙 화살표 이미지 (OptionalBindWidget) */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UImage> Image_Arrow;

	/* 마법 부여 확정 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_ConfirmEnchant;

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
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CardEnchantment|Layout", meta = (ClampMin = "0.4", ClampMax = "1.5"))
	float CardScaleInDeckView = 0.78f;

	/* 각 카드 슬롯 외부 여백 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CardEnchantment|Layout")
	FMargin CardSlotPadding = FMargin(8.f, 10.f);

	/* 덱 뷰에 동적으로 생성된 카드 위젯 목록 (델리게이트 언바인딩 및 GC 보호) */
	UPROPERTY()
	TArray<TObjectPtr<UCNF_CardWidget>> SpawnedCardWidgets;

public:
	// ─── 델리게이트 & 선택 상태 ───────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Enchantment")
	FOnCardEnchanted OnCardEnchanted;

	UPROPERTY(BlueprintReadOnly, Category = "Enchantment")
	int32 SelectedDeckIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "Enchantment")
	FName SelectedCardID = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Enchantment")
	ECNF_CardEnchantment SelectedEnchantment = ECNF_CardEnchantment::None;

	/* 이벤트 등에서 지정된 확정 마법 부여 속성 */
	UPROPERTY(BlueprintReadOnly, Category = "Enchantment")
	ECNF_CardEnchantment FixedEnchantment = ECNF_CardEnchantment::None;

public:
	// ─── 상호작용 인터페이스 ─────────────────────────────────────────────────────

	/* 이벤트 룸에서 특정 마법 부여(예: 독소) 지정 주입 시 설정하는 함수 */
	UFUNCTION(BlueprintCallable, Category = "Enchantment")
	void SetFixedEnchantment(ECNF_CardEnchantment InFixedEnc);

	/* 덱 카드 목록 로딩 */
	UFUNCTION(BlueprintCallable, Category = "Enchantment")
	void RefreshDeckList();

	/* 1단계: 덱 카드를 클릭하여 2단계 마법 부여 선택 창 진입 */
	UFUNCTION(BlueprintCallable, Category = "Enchantment")
	void SelectCardForEnchantment(int32 DeckIndex, FName InCardID);

	/* 2단계: 다시 고르기 (1단계 덱 목록 복귀) */
	UFUNCTION(BlueprintCallable, Category = "Enchantment")
	void CancelCardSelection();

	/* 2단계: 마법 부여 확정 실행 */
	UFUNCTION(BlueprintCallable, Category = "Enchantment")
	void ConfirmEnchantment();

private:
	UFUNCTION()
	void HandleCardWidgetClicked(UCNF_CardWidget* ClickedCard);

	/* 취소 버튼(및 1단계 Escape) 처리: 확정 때와 동일하게 OnCardEnchanted를 브로드캐스트해
	 * 호출측(EventManager)이 콜백 대기 상태로 멈추지 않고 "인챈트 없음"으로 흐름을 이어가게 한다. */
	UFUNCTION()
	void HandleCancelButtonClicked();

	void UpdatePreviewCards();

	/* 🛡️ 더블 클릭 및 다중 브로드캐스트 방어 플래그 */
	bool bIsProcessing = false;
};
