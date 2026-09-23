// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_CardRewardDraft.generated.h"

class UTextBlock;
class UButton;
class UPanelWidget;
class UDataTable;
class UCNF_GameInstance;
class UCNF_CardWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardRewardSelected, FName, ChosenCardID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCardRewardSkipped);

/**
 * 전투 승리 시 3장의 카드 중 1장을 선택해 덱에 추가하는 카드 보상 드래프트 UI 베이스 클래스
 */
UCLASS()
class CODENEONFORGE_API UCNF_CardRewardDraft : public UCNF_PopupBaseUI, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	UCNF_CardRewardDraft(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	// ─── UI 위젯 바인딩 ─────────────────────────────────────────────────────────────

	/* 보상 안내 제목 텍스트 (예: "카드 보상을 선택하세요") */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_Title;

	/* 보상 카드 3장이 가로로 나열되는 수평 컨테이너 (Horizontal Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> CardDraftContainer;

	/* 카드 보상 건너뛰기 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Skip;

	// ─── 데이터 & 위젯 클래스 지정 ──────────────────────────────────────────────────

	/* 카드 데이터테이블 에셋 (DT_CardData) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> CardDataTable;

	/* 개별 보상 카드에 사용될 카드 위젯 클래스 (WBP_CardWidget) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> CardWidgetClass;

public:
	// ─── 델리게이트 이벤트 ─────────────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Reward")
	FOnCardRewardSelected OnCardRewardSelected;

	UPROPERTY(BlueprintAssignable, Category = "Reward")
	FOnCardRewardSkipped OnCardRewardSkipped;

public:
	// ─── 카드 보상 드래프트 인터페이스 ─────────────────────────────────────────────

	/* 보상 후보 카드 ID 3장을 화면에 표시 */
	UFUNCTION(BlueprintCallable, Category = "Reward")
	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

	void SetupRewardCards(const TArray<FName>& InCardOptions);

	/* 특정 카드를 선택했을 때 호출되는 함수 */
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void SelectCard(FName ChosenCardID);

	/* ESC 또는 닫기로 팝업 종료 시 미선택 상태면 스킵 이벤트 브로드캐스트 */
	virtual void ClosePopup() override;

private:
	UFUNCTION()
	void OnSkipButtonClicked();

	/* SetupRewardCards 로 생성된 각 카드 위젯의 OnCardWidgetClicked 구독 콜백. 클릭=선택으로 처리. */
	UFUNCTION()
	void HandleCardWidgetClicked(UCNF_CardWidget* ClickedCard);

	UCNF_GameInstance* GetCNFGameInstance() const;

	/* 중복 클릭(광클) 방어 플래그 */
	bool bIsProcessingSelection = false;

	UPROPERTY()
	TArray<TObjectPtr<class UCNF_CardWidget>> SpawnedCardWidgets;
};
