// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "CNF_ShopUI.generated.h"

class UTextBlock;
class UButton;
class UPanelWidget;
class UDataTable;
class UCNF_GameInstance;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShopClosed);

UENUM(BlueprintType)
enum class ECNF_ShopPurchaseResult : uint8
{
	Success,
	NotEnoughGold,
	PotionSlotsFull,
	AlreadySoldOut,
	Failed
};

/**
 * 던전 상점(Shop) UI C++ 베이스 클래스
 * CNF_PopupBaseUI를 상속받아 ESC 닫기를 지원하며,
 * 판매 카드, 성유물, 물약 목록 생성 및 골드 기반 구매, 카드 제거 서비스를 제공합니다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_ShopUI : public UCNF_PopupBaseUI
{
	GENERATED_BODY()

public:
	UCNF_ShopUI(const FObjectInitializer& ObjectInitializer);

	/* 뷰포트 Z-Order 명명 상수 */
	static constexpr int32 ZOrder_ShopStatusBar = 100;
	static constexpr int32 ZOrder_ShopSubModal  = 15;

	UPROPERTY(BlueprintAssignable, Category = "Shop|Delegates")
	FOnShopClosed OnShopClosed;

	virtual void ClosePopup() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	// ─── UI 위젯 바인딩 ─────────────────────────────────────────────────────────────

	/* 현재 소지 골드 표시 텍스트 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_PlayerGold;

	/* 상단 던전 상태 바 위젯 (WBP_DungeonStatusBar) 바인딩 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<class UCNF_DungeonStatusBar> WBP_DungeonStatusBar;

	/* 던전 상태 바 클래스 (WBP_DungeonStatusBar) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop|UI")
	TSubclassOf<class UCNF_DungeonStatusBar> DungeonStatusBarClass;

	/* 판매 카드 목록 컨테이너 (Horizontal Box 또는 Scroll Box 자유롭게 사용 가능) */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UPanelWidget> CardContainer;

	/* 판매 성유물 목록 컨테이너 (Horizontal Box 또는 Scroll Box 자유롭게 사용 가능) */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UPanelWidget> RelicContainer;

	/* 판매 물약 목록 컨테이너 (Horizontal Box 또는 Scroll Box 자유롭게 사용 가능) */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UPanelWidget> PotionContainer;

	/* 카드 제거 서비스 버튼 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_CardRemoval;

	/* 카드 제거 비용 표시 텍스트 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_CardRemovalCost;

	/* 상점 닫기 / 나가기 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Close;

	// ─── 데이터테이블 에셋 지정 ──────────────────────────────────────────────────────

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> CardDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> RelicDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> PotionDataTable;

	/* 개별 상품 위젯 클래스 (WBP_ShopItem) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop|UI")
	TSubclassOf<UUserWidget> ShopItemWidgetClass;

	/* 카드 위젯 클래스 (WBP_CardWidget) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop|UI")
	TSubclassOf<UUserWidget> CardWidgetClass;

	/* 카드 제거 모달 위젯 클래스 (WBP_CardRemovalModal) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop|UI")
	TSubclassOf<UUserWidget> CardRemovalModalClass;

	// ─── 상점 기본 설정 ──────────────────────────────────────────────────────────────



	/* 판매할 카드 수량 (기본값: 5장) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop")
	int32 CardStockCount = 5;

	/* 판매할 성유물 수량 (기본값: 3개) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop")
	int32 RelicStockCount = 3;

	/* 상점 내 카드 축소 배율 (기본값: 0.78f - 210x300 크기 카드를 약 164x234로 축소하여 하단 가격 버튼과 함께 배치 시 상하단/여백 잘림 없이 완벽히 표시) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Layout", meta = (ClampMin = "0.4", ClampMax = "1.5"))
	float CardScaleInShop = 0.78f;

public:
	/* 카드 희귀도별 가격 계산 함수 */
	UFUNCTION(BlueprintPure, Category = "Shop")
	int32 CalculateCardPrice(ECNF_CardRarity Rarity) const;

	/* 성유물 가격 계산 함수 */
	UFUNCTION(BlueprintPure, Category = "Shop")
	int32 CalculateRelicPrice(bool bIsRare) const;

public:
	// ─── 구매 & 상점 조작 인터페이스 (블루프린트 호출 가능) ───────────────────────────

	/* 카드 구매 처리 */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	ECNF_ShopPurchaseResult TryPurchaseCard(FName CardID, int32 Price);

	/* 성유물 구매 처리 */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	ECNF_ShopPurchaseResult TryPurchaseRelic(FName RelicID, int32 Price);

	/* 물약 구매 처리 */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	ECNF_ShopPurchaseResult TryPurchasePotion(FName PotionID, int32 Price);

	/* 골드 UI 텍스트 갱신 */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void RefreshGoldUI();

	/* 상점 상품 무작위 생성 */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void GenerateShopStock();

private:
	UFUNCTION()
	void OnCloseClicked();

	UFUNCTION()
	void OnCardRemovalClicked();

	UFUNCTION()
	void HandleCardRemovalCompleted(FName RemovedCardID);

	UFUNCTION()
	void HandleShopCardClicked(class UCNF_CardWidget* ClickedCard);

	UFUNCTION()
	void OnShopCardButtonClicked();

	UCNF_GameInstance* GetCNFGameInstance() const;

private:
	struct FCNF_ShopCardEntry
	{
		FName CardID = NAME_None;
		int32 Price = 0;
		TWeakObjectPtr<class UCNF_CardWidget> CardWidget;
		TWeakObjectPtr<UButton> BuyButton;
		TWeakObjectPtr<UTextBlock> PriceText;
		bool bSoldOut = false;
		FTimerHandle FeedbackTimerHandle;
	};

	TArray<FCNF_ShopCardEntry> ActiveCardEntries;

	/* 🛡️ 상점 구매 및 카드 제거 연타 방어용 디바운싱 플래그 */
	bool bIsProcessingPurchase = false;

	/* 🛡️ 카드 제거 서브 모달 인스턴스 (수명주기 동기화 및 고아 위젯 방어) */
	UPROPERTY()
	TObjectPtr<class UCNF_CardRemovalModal> ActiveRemovalModal;
};
