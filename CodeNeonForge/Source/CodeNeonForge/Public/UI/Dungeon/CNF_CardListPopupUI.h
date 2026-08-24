// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "CNF_CardListPopupUI.generated.h"

class UTextBlock;
class UButton;
class UScrollBox;
class UWrapBox;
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

/**
 * 슬레이 더 스파이어 정통 덱/버림더미/소멸 덱/마스터 덱 전체 조회 팝업 UI
 */
UCLASS()
class CODENEONFORGE_API UCNF_CardListPopupUI : public UCNF_PopupBaseUI
{
	GENERATED_BODY()

public:
	UCNF_CardListPopupUI(const FObjectInitializer& ObjectInitializer);

	/* 특정 모드로 카드 목록 조회를 팝업에 주입 */
	UFUNCTION(BlueprintCallable, Category = "CardList")
	void SetupCardListView(ECNF_CardListViewMode InMode, const TArray<FName>& InCardIDs, UDataTable* InCardDataTable);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	/* 팝업 제목 텍스트 (예: "전체 마스터 덱", "버림 카드 목록") */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_Title;

	/* 카드 수 표시 텍스트 (예: "(15장)") */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_CardCount;

	/* 카드들이 정렬되어 나열되는 ScrollBox 또는 WrapBox */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UScrollBox> ScrollBox_CardList;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UWrapBox> WrapBox_CardList;

	/* 닫기 버튼 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_Close;

	/* 그리드에 생성될 카드 위젯 클래스 (WBP_Card) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UCNF_CardWidget> CardWidgetClass;

private:
	UFUNCTION()
	void OnCloseButtonClicked();

	void PopulateCardGrid(const TArray<FName>& CardIDs, UDataTable* CardDataTable);

	ECNF_CardListViewMode CachedMode = ECNF_CardListViewMode::MasterDeck;
	TArray<FName> CachedCardIDs;

	UPROPERTY()
	TObjectPtr<UDataTable> CachedCardDataTable = nullptr;
};
