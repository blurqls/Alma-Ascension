// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CNF_CardWidget.generated.h"

/**
 * 
 */
class UTextBlock;
class USizeBox;
class UDataTable;
class UImage;
class UCNF_CardWidget;

/* 좌클릭 감지 시 브로드캐스트. 전투 손패에서는 아무도 구독하지 않아 기존 드래그 동작에 영향 없음.
   카드 보상 드래프트처럼 "클릭 = 선택"인 화면에서 구독해서 사용한다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardWidgetClicked, UCNF_CardWidget*, ClickedCard);

/* 드래그 시작 / 취소 시 브로드캐스트. DungeonWidget이 구독해 거리 기반 타겟팅을 켜고 끈다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardDragStarted, UCNF_CardWidget*, DraggedCard);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCardDragEnded);

UCLASS()
class CODENEONFORGE_API UCNF_CardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardWidgetClicked OnCardWidgetClicked;

	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardDragStarted OnCardDragStarted;

	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardDragEnded OnCardDragEnded;

protected:
	// 마우스 호버 및 클릭 이벤트 오버라이드
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

protected:
	// 호버 애니메이션을 적용할 내부 시각적 루트 컨테이너
	UPROPERTY(meta = (BindWidget))
	USizeBox* CardVisualRoot;

public:
	UPROPERTY(BlueprintReadWrite, Category = "Card")
	FName CardID;

	UPROPERTY(BlueprintReadWrite, Category = "Card")
	int32 HandIndex;

	// 데이터 테이블을 받아와서 UI를 갱신하는 함수
	UFUNCTION(BlueprintCallable, Category = "Card")
	void UpdateCardUI(UDataTable* CardDataTable);

protected:
	// 드래그 시 데이터 유지
	UPROPERTY()
	UDataTable* CachedCardDataTable = nullptr;

protected:
	// 카드에 들어갈 텍스트
	UPROPERTY(meta = (BindWidget))
	UTextBlock* CardNameText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* EnergyCostText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* DescriptionText;
	
	//카드에 들어갈 이미지
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* CardBackgroundImage;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* CardImage;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* EnergyCostImage;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* DescriptionImage;
	
	UPROPERTY(meta = (BindWidgetOptional))
	UImage* CardNameImage;
};
