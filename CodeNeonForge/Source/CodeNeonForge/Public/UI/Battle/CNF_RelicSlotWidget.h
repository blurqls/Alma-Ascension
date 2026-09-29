// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_RelicSlotWidget.generated.h"

class UImage;
class UTexture2D;
class UCNF_RelicBarWidget;

/**
 * 성유물 한 개짜리 칸. 아이콘 하나를 표시하고, 마우스를 올리면
 * 소속 RelicBar에게 요청해 적 의도 설명과 같은 방식의 떠다니는 설명 패널을 띄운다.
 * (개수 고정 없이 RelicBar가 동적으로 생성)
 */
UCLASS()
class CODENEONFORGE_API UCNF_RelicSlotWidget : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	/* 슬롯 내용 채우기. 아이콘을 붙이고, 이름/설명을 hover 패널용으로 캐싱한다. */
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void SetupSlot(FName InRelicID, UTexture2D* InIcon, const FText& InName, const FText& InDescription);

	/* 이 슬롯을 만든 RelicBar를 등록한다(hover 시 설명 패널 표시를 위임). */
	void SetOwnerBar(UCNF_RelicBarWidget* InBar);

protected:
	/* 마우스가 슬롯 위에 올라오면 설명 패널을 띄우고, 벗어나면 숨긴다. */
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	/* 성유물 아이콘 (WBP에서 이 이름으로 배치). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Icon;

private:
	FName RelicID = NAME_None;

	/* hover 설명 패널에 넘길 캐시 값. */
	FText CachedName;
	FText CachedDescription;

	UPROPERTY()
	TObjectPtr<UTexture2D> CachedIcon = nullptr;

	/* 이 슬롯을 소유한 바(설명 패널 표시/숨김을 위임). */
	TWeakObjectPtr<UCNF_RelicBarWidget> OwnerBar;
};
