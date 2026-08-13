// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "CNF_Codex.generated.h"

class UButton;
class UScrollBox;
class UEditableTextBox;
class UTextBlock;
class UDataTable;

/**
 * 도감(Codex) UI C++ 베이스 클래스
 * 카드, 성유물, 몬스터, 물약 등 데이터테이블 정보를 읽어와 시각적으로 그리드 전시합니다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_Codex : public UCNF_PopupBaseUI
{
	GENERATED_BODY()

public:
	UCNF_Codex(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeConstruct() override;

protected:
	// ─── 탭 버튼 바인딩 ─────────────────────────────────────────────────────────────

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_TabCards;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_TabRelics;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_TabMonsters;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_TabPotions;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Close;

	// ─── 컨텐츠 박스 바인딩 ─────────────────────────────────────────────────────────

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> ScrollBox_Content;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UEditableTextBox> SearchTextBox;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_CategoryTitle;

	// ─── 데이터테이블 에셋 지정 ──────────────────────────────────────────────────────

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

	/* 서브 항목 위젯 클래스 (선택 사항) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> CodexItemWidgetClass;

private:
	enum class ECodexTab : uint8
	{
		Cards,
		Relics,
		Monsters,
		Potions
	};

	ECodexTab CurrentTab = ECodexTab::Cards;
	FString CurrentFilterText;

	// ─── 탭 이벤트 핸들러 ──────────────────────────────────────────────────────────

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

	// ─── 내부 갱신 함수 ──────────────────────────────────────────────────────────

	void PopulateCards(const FString& FilterText = TEXT(""));
	void PopulateRelics(const FString& FilterText = TEXT(""));
	void PopulateMonsters(const FString& FilterText = TEXT(""));
	void PopulatePotions(const FString& FilterText = TEXT(""));
	void RefreshCurrentTab();
};
