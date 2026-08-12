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

UCLASS()
class CODENEONFORGE_API UCNF_CardWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	// 마우스 호버 및 클릭 이벤트 오버라이드
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;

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
