// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_CardListPopupUI.generated.h"

class UTextBlock;
class UButton;
class UImage;
class UScrollBox;
class UWrapBox;
class UCheckBox;
class UWidget;
class UDataTable;
class UCNF_CardWidget;

UENUM(BlueprintType)
enum class ECNF_CardListViewMode : uint8
{
	MasterDeck  UMETA(DisplayName = "전체 마스터 덱"),
	DrawPile    UMETA(DisplayName = "뽑을 카드 더미"),
	DiscardPile UMETA(DisplayName = "버린 카드 더미"),
	ExhaustPile UMETA(DisplayName = "소멸 카드 더미")
};

UENUM(BlueprintType)
enum class ECNF_CardSortMode : uint8
{
	AcquiredOrder UMETA(DisplayName = "획득순"),
	Type          UMETA(DisplayName = "카드 유형"),
	Cost          UMETA(DisplayName = "비용"),
	Name          UMETA(DisplayName = "이름순")
};

/**
 * 슬레이 더 스파이어 정통 덱/버림더미/소멸 덱/마스터 덱 전체 조회 팝업 UI
 */
UCLASS()
class CODENEONFORGE_API UCNF_CardListPopupUI : public UCNF_PopupBaseUI, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	UCNF_CardListPopupUI(const FObjectInitializer& ObjectInitializer);

	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

	/* 특정 모드로 카드 목록 조회를 팝업에 주입 */
	UFUNCTION(BlueprintCallable, Category = "CardList")
	void SetupCardListView(ECNF_CardListViewMode InMode, const TArray<FName>& InCardIDs, UDataTable* InCardDataTable);

	/* 현재 팝업의 조회 모드 반환 */
	UFUNCTION(BlueprintPure, Category = "CardList")
	ECNF_CardListViewMode GetCurrentViewMode() const { return CachedMode; }

	virtual void ClosePopup() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	/* 팝업 전체 배경 딤 이미지 (전투 씬/손패/오브 차단용 어두운 오버레이) */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UImage> BackgroundDim;

	/* 팝업 제목 텍스트 (예: "전체 마스터 덱", "버림 카드 목록") */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_Title;

	/* 카드 수 표시 텍스트 (예: "(15장)") */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_CardCount;

	/* 카드들이 정렬되어 나열되는 ScrollBox 및 WrapBox */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UScrollBox> ScrollBox_CardList;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UWrapBox> WrapBox_CardList;

	/* 닫기 (뒤로가기) 버튼 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_Close;

	// --- 1. 상단 정렬 버튼 4종 (획득순, 카드 유형, 비용, 이름순) ---
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_SortAcquired;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_SortType;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_SortCost;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_SortName;

	// --- 2. 하단 강화 상태 보기 체크박스 & 설명 텍스트 ---
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UCheckBox> CheckBox_ViewUpgrade;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_FooterDesc;

	// --- 3. 카드 클릭 시 확대 상세보기 인스펙트 모달 오버레이 (Screenshot 2 연동) ---
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UWidget> Overlay_CardDetailInspect;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UCNF_CardWidget> CardWidget_DetailFocus;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UCheckBox> CheckBox_DetailViewUpgrade;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_NavPrev;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_NavNext;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_CloseDetailInspect;

	/* 그리드에 생성될 카드 위젯 클래스 (WBP_CardWidget) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UCNF_CardWidget> CardWidgetClass;

	// ─── 레이아웃 설정 ──────────────────────────────────────────────────────────────

	/* 덱 목록 내 카드 축소 배율 (기본 0.78f: 210x300 크기의 카드를 약 164x234로 축소하여 5열 그리드 및 스크롤 박스에서 테두리/여백 잘림 없이 온전히 표시) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CardList|Layout", meta = (ClampMin = "0.4", ClampMax = "1.5"))
	float CardScaleInGrid = 0.78f;

	/* 각 카드 슬롯 외부 여백 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CardList|Layout")
	FMargin CardSlotPadding = FMargin(8.f, 10.f);

private:
	UFUNCTION()
	void OnCloseButtonClicked();

	UFUNCTION()
	void OnSortAcquiredClicked();

	UFUNCTION()
	void OnSortTypeClicked();

	UFUNCTION()
	void OnSortCostClicked();

	UFUNCTION()
	void OnSortNameClicked();

	UFUNCTION()
	void OnUpgradeCheckStateChanged(bool bIsChecked);

	UFUNCTION()
	void OnCardWidgetClickedInGrid(UCNF_CardWidget* ClickedCard);

	UFUNCTION()
	void OnNavPrevClicked();

	UFUNCTION()
	void OnNavNextClicked();

	UFUNCTION()
	void OnCloseDetailInspectClicked();

	void SortAndRefreshGrid();
	void OpenDetailInspectView(int32 Index);
	void PopulateCardGrid(const TArray<FName>& CardIDs, UDataTable* CardDataTable);

	ECNF_CardListViewMode CachedMode = ECNF_CardListViewMode::MasterDeck;
	ECNF_CardSortMode CurrentSortMode = ECNF_CardSortMode::AcquiredOrder;
	bool bSortAscending = true;
	bool bViewUpgraded = false;

	int32 FocusedCardIndex = 0;
	TArray<FName> CachedCardIDs;
	TArray<FName> CurrentlyDisplayedCardIDs;

	UPROPERTY()
	TObjectPtr<UDataTable> CachedCardDataTable = nullptr;
};
