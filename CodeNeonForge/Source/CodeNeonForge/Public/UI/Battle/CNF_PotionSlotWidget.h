// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_PotionSlotWidget.generated.h"

class UButton;
class UImage;
class UTexture2D;

/**
 * 포션 한 칸. 아이콘 표시 + 클릭 시 해당 슬롯의 포션을 사용한다.
 * 빈 슬롯이면 아이콘을 숨기고 버튼을 비활성화한다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_PotionSlotWidget : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	/* 슬롯 내용 채우기. PotionID가 None이면 빈 슬롯(아이콘 숨김, 클릭 무시)으로 표시. */
	UFUNCTION(BlueprintCallable, Category = "Potion")
	void SetupSlot(int32 InSlotIndex, FName InPotionID, UTexture2D* InIcon);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/* 클릭용 버튼 (WBP에서 이 이름으로 배치). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Potion;

	/* 포션 아이콘 (WBP에서 이 이름으로 배치). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Icon;

	UFUNCTION()
	void OnSlotClicked();

private:
	int32 SlotIndex = -1;
	FName PotionID = NAME_None;
};
