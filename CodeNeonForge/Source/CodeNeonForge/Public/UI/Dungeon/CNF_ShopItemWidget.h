// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_ShopItemWidget.generated.h"

class UButton;
class UTextBlock;
class UImage;
class UCNF_ShopUI;

UENUM(BlueprintType)
enum class ECNF_ShopItemType : uint8
{
	Card,
	Relic,
	Potion
};

/**
 * 상점 개별 상품(카드, 성유물, 물약) 및 가격표 UI C++ 베이스 클래스
 */
UCLASS()
class CODENEONFORGE_API UCNF_ShopItemWidget : public UCNF_WidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	// ─── UI BindWidget 매핑 ───────────────────────────────────────────────────

	/* 가격 표시 및 구매 클릭 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_BuyItem;

	/* 가격 텍스트 (예: "50 G") */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_Price;

	/* 품절 시 표시되는 덮개 이미지 (기본 Collapsed) */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UImage> Image_SoldOut;

	/* 성유물/물약/카드 아이콘 이미지 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UImage> ItemImage;

	/* 상품 이름 텍스트 (예: "슬래시", "강철 유물", "체력 물약") */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_ItemName;

	/* 상품 설명 텍스트 (예: "적에게 8 대미지", "전투 시작 시 방어도 +5") */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_Description;

public:
	// ─── 데이터 프로퍼티 ───────────────────────────────────────────────────────

	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	ECNF_ShopItemType ItemType = ECNF_ShopItemType::Card;

	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	FName ItemID = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	int32 Price = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	bool bIsSoldOut = false;

	// ─── 초기화 및 구매 인터페이스 ─────────────────────────────────────────────

	UFUNCTION(BlueprintCallable, Category = "Shop")
	void SetupCardItem(FName InCardID, int32 InPrice, UTexture2D* InIcon, FText InName, FText InDesc, UCNF_ShopUI* InParentShop);

	UFUNCTION(BlueprintCallable, Category = "Shop")
	void SetupRelicItem(FName InRelicID, int32 InPrice, UTexture2D* InIcon, FText InName, FText InDesc, UCNF_ShopUI* InParentShop);

	UFUNCTION(BlueprintCallable, Category = "Shop")
	void SetupPotionItem(FName InPotionID, int32 InPrice, UTexture2D* InIcon, FText InName, FText InDesc, UCNF_ShopUI* InParentShop);

	UFUNCTION(BlueprintCallable, Category = "Shop")
	void SetSoldOut(bool bSoldOut);

	/* 구매 실패 피드백 메시지 표시 및 복구 타이머 가동 */
	void ShowFeedbackMessage(const FText& MessageText, const FLinearColor& TextColor = FLinearColor(1.0f, 0.2f, 0.2f, 1.0f));

	/* 가격 텍스트 및 버튼 활성화 복구 */
	UFUNCTION()
	void ResetPriceText();

private:
	UPROPERTY()
	TWeakObjectPtr<UCNF_ShopUI> ParentShopUI;

	UFUNCTION()
	void OnBuyButtonClicked();

	FTimerHandle FeedbackTimerHandle;
};
