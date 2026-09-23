// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_CardRemovalModal.generated.h"

class UTextBlock;
class UButton;
class UScrollBox;
class UWidget;
class UNamedSlot;
class UDataTable;
class UCNF_GameInstance;
class UCNF_CardWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardRemoved, FName, RemovedCardID);

/**
 * 슬레이 더 스파이어 정통 2단계 카드 제거(소멸) 모달 UI:
 * 1단계: 마스터 덱의 전체 카드 그리드 목록 표시
 * 2단계: 카드 클릭 시 선택 카드 미리보기 및 영구 제거 확정 창
 */
UCLASS()
class CODENEONFORGE_API UCNF_CardRemovalModal : public UCNF_PopupBaseUI, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	UCNF_CardRemovalModal(const FObjectInitializer& ObjectInitializer);

	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

protected:
	// ─── 1단계: 덱 카드 목록 뷰 ───────────────────────────────────────────────────

	/* 배경 딤 어둡기 오버레이 위젯들 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<class UImage> Image_DimBackground;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<class UBackgroundBlur> BackgroundBlur_Dim;

	/* 1단계 덱 목록 메인 패널 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UWidget> Panel_DeckView;

	/* 모달 제목 텍스트 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_ModalTitle;

	/* 전체 덱 카드들이 나열되는 스크롤 박스 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UScrollBox> ScrollBox_DeckCards;

	/* 그리드 나열용 랩 박스 (슬레이 더 스파이어 스타일 그리드 배치) */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<class UWrapBox> WrapBox_DeckCards;

	/* 1단계 닫기/취소 버튼 (선택 사항: 없어도 ESC 키로 닫힘) */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_Cancel;

	// ─── 2단계: 선택 카드 제거 확인 오버레이 ──────────────────────────────────────

	/* 2단계 확인 오버레이 전체 위젯 (기본 Collapsed) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ConfirmOverlay;

	/* 제거 대상 선택 카드 슬롯 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UNamedSlot> NamedSlot_SelectedCard;

	/* 확인 안내 텍스트 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_ConfirmPrompt;

	/* 카드 영구 제거 확정 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_ConfirmRemoval;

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
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CardRemoval|Layout", meta = (ClampMin = "0.4", ClampMax = "1.5"))
	float CardScaleInDeckView = 0.78f;

	/* 각 카드 슬롯 외부 여백 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CardRemoval|Layout")
	FMargin CardSlotPadding = FMargin(8.f, 10.f);

public:
	// ─── 델리게이트 & 선택 상태 ───────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "CardRemoval")
	FOnCardRemoved OnCardRemoved;

	UPROPERTY(BlueprintReadOnly, Category = "CardRemoval")
	int32 SelectedDeckIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "CardRemoval")
	FName SelectedCardID = NAME_None;

	/* 1단계 취소(닫기/ESC) 허용 여부. 강제 카드 제거/희생 이벤트 시 false로 설정 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CardRemoval")
	bool bAllowCancel = true;

public:
	// ─── 제거 상호작용 인터페이스 ─────────────────────────────────────────────────

	/* 마스터 덱을 순회하여 모든 카드를 스크롤박스에 생성 및 전시 */
	UFUNCTION(BlueprintCallable, Category = "CardRemoval")
	void RefreshDeckList();

	/* 덱 목록에서 특정 카드를 클릭했을 때 2단계 제거 확인 창 진입 */
	UFUNCTION(BlueprintCallable, Category = "CardRemoval")
	void SelectCardForRemoval(int32 DeckIndex, FName InCardID);

	/* 2단계에서 제거 최종 확정 (덱에서 영구 제거 및 OnCardRemoved 브로드캐스트) */
	UFUNCTION(BlueprintCallable, Category = "CardRemoval")
	void ConfirmCardRemoval();

	/* 2단계에서 '다시 고르기'를 눌러 1단계 덱 목록으로 복귀 */
	UFUNCTION(BlueprintCallable, Category = "CardRemoval")
	void CancelCardSelection();

private:
	UFUNCTION()
	void OnConfirmButtonClicked();

	UFUNCTION()
	void OnBackToGridButtonClicked();

	UFUNCTION()
	void OnCancelButtonClicked();

	UFUNCTION()
	void HandleCardWidgetClicked(UCNF_CardWidget* ClickedCard);

	void UpdatePreviewCard();
	UCNF_GameInstance* GetCNFGameInstance() const;

	UPROPERTY()
	TArray<TObjectPtr<class UCNF_CardWidget>> SpawnedCardWidgets;
};
