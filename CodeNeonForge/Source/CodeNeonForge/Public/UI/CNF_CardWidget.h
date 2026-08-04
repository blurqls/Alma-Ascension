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

	// 카드 정보 표시용 텍스트
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_Cost;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* Txt_Name;
};
