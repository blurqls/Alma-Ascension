// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CNF_RelicSlotWidget.generated.h"

class UImage;
class UTexture2D;

/**
 * 성유물 한 개짜리 칸. 아이콘 하나를 표시하고, 마우스를 올리면
 * 이름 + 설명이 엔진 기본 툴팁으로 뜬다. (개수 고정 없이 RelicBar가 동적으로 생성)
 */
UCLASS()
class CODENEONFORGE_API UCNF_RelicSlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/* 슬롯 내용 채우기. 아이콘을 붙이고, 이름/설명을 툴팁으로 세팅한다. */
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void SetupSlot(FName InRelicID, UTexture2D* InIcon, const FText& InName, const FText& InDescription);

protected:
	/* 성유물 아이콘 (WBP에서 이 이름으로 배치). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Icon;

private:
	FName RelicID = NAME_None;
};
