// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_Codex.generated.h"

class UButton;
class UScrollBox;
class UEditableTextBox;
class UTextBlock;
class UDataTable;
class UWidget;
class UCheckBox;
class UImage;
class UBackgroundBlur;

/**
 * 슬레이 더 스파이어 Downfall 정통 스타일 4대 도감 (카드, 유물, 포션, 몬스터) 통합 UI C++ 베이스 클래스
 */
UCLASS()
class CODENEONFORGE_API UCNF_Codex : public UCNF_PopupBaseUI, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	UCNF_Codex(const FObjectInitializer& ObjectInitializer);

public:
	virtual void ClosePopup() override;

	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;



protected:
	// ─── 0. 배경 딤 & 가우시안 블러 위젯 (BindWidgetOptional) ─────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UBackgroundBlur> BackgroundBlur_Dim;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<class UImage> Image_DimBackground;
	// ─── 1. 메인 허브 4대 카테고리 패널 카드 버튼 (BindWidgetOptional) ───────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_CategoryCards;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_CategoryRelics;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_CategoryPotions;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_CategoryMonsters;

	// ─── 2. 하단 캐릭터 통계 & 도전 이력 버튼 ─────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_CharacterStats;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_RunHistory;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_BackToHub;

	// ─── 3. 서브 탭 버튼 바인딩 (상단 탭 헤더) ───────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_TabCards;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_TabRelics;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_TabMonsters;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_TabPotions;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_Close;

	// ─── 4. 뷰 전환 패널 ─────────────────────────────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UWidget> Panel_CodexHubView;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UWidget> Panel_CodexSubView;

	// ─── 5. 컨텐츠 스크롤 박스 & 디테일 패널 ─────────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UScrollBox> ScrollBox_Content;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UEditableTextBox> SearchTextBox;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_CategoryTitle;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UCheckBox> CheckBox_ViewUpgrade;

	// ─── 6. 몬스터 도감 전용 뷰 ──────────────────────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_MonsterName;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_MonsterActions;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UImage> Image_MonsterPreview;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UScrollBox> ScrollBox_MonsterList;

	// ─── 7. 데이터테이블 에셋 지정 ──────────────────────────────────────────────────

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> CardDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> RelicDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> MonsterDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> PotionDataTable;

	/* 카드 도감 전시용 위젯 클래스 (WBP_CardWidget) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<class UCNF_CardWidget> CardWidgetClass;

	// ─── 8. 카드 도감 전용 그리드 레이아웃 설정 ───────────────────────────────────

	/* 카드 도감 내 카드 축소 배율 (기본 0.78: 210x300 크기의 카드를 약 164x234로 축소하여 3개 행이 하단에 잘리지 않고 온전히 화면에 표시됨) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|CardLayout", meta = (ClampMin = "0.4", ClampMax = "1.5"))
	float CardScaleInCodex = 0.78f;

	/* 한 줄(Row)에 배치할 카드 개수 (기본 6장. 0 이하일 경우 CardGridWrapSize 수동 지정값 사용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|CardLayout", meta = (ClampMin = "1", ClampMax = "12"))
	int32 CardsPerRow = 6;

	/* 카드 그리드 내부 간격 (가로, 세로) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|CardLayout")
	FVector2D CardGridInnerPadding = FVector2D(16.f, 14.f);

	/* 각 카드 슬롯 외부 여백 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|CardLayout")
	FMargin CardSlotPadding = FMargin(4.f);

	/* 카드 그리드 Wrap 가로 크기 (CardsPerRow <= 0 일 때 수동 지정용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|CardLayout")
	float CardGridWrapSize = 1700.f;

private:
	enum class ECodexViewMode : uint8
	{
		Hub,
		Cards,
		Relics,
		Potions,
		Monsters
	};

	ECodexViewMode CurrentViewMode = ECodexViewMode::Hub;
	FString CurrentFilterText;
	FName SelectedMonsterRowName;
	bool bIsResettingFilter = false;

	// ─── 이벤트 핸들러 ─────────────────────────────────────────────────────────────

	UFUNCTION()
	void OnCategoryCardsClicked();

	UFUNCTION()
	void OnCategoryRelicsClicked();

	UFUNCTION()
	void OnCategoryPotionsClicked();

	UFUNCTION()
	void OnCategoryMonstersClicked();

	UFUNCTION()
	void OnBackToHubClicked();

	UFUNCTION()
	void OnTabCardsClicked();

	UFUNCTION()
	void OnTabRelicsClicked();

	UFUNCTION()
	void OnTabMonstersClicked();

	UFUNCTION()
	void OnTabPotionsClicked();

	UFUNCTION()
	void OnCloseClicked();

	UFUNCTION()
	void OnSearchTextChanged(const FText& Text);

	UFUNCTION()
	void OnUpgradeCheckStateChanged(bool bIsChecked);

	// ─── 내부 갱신 함수 ──────────────────────────────────────────────────────────

	void SwitchViewMode(ECodexViewMode NewMode);
	void PopulateCards(const FString& FilterText = TEXT(""));
	void PopulateRelics(const FString& FilterText = TEXT(""));
	void PopulatePotions(const FString& FilterText = TEXT(""));
	void PopulateMonsters(const FString& FilterText = TEXT(""));
	void RefreshCurrentView();
};
