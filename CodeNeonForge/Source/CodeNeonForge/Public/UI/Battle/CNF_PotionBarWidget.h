// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_PotionBarWidget.generated.h"

class UCNF_PotionSlotWidget;
class UCNF_PotionComponent;

/**
 * 포션 3칸을 담는 바. 플레이어의 PotionComponent를 읽어 각 칸을 채우고,
 * 포션 사용/획득 델리게이트에 바인딩해 자동 갱신한다. (고정 3칸 방식)
 */
UCLASS()
class CODENEONFORGE_API UCNF_PotionBarWidget : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	/* 3칸 슬롯을 PotionComponent의 현재 상태로 다시 채운다. */
	UFUNCTION(BlueprintCallable, Category = "Potion")
	void RefreshSlots();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// 고정 3칸. WBP에서 이 이름들로 PotionSlotWidget 3개를 배치한다.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCNF_PotionSlotWidget> PotionSlot0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCNF_PotionSlotWidget> PotionSlot1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCNF_PotionSlotWidget> PotionSlot2;

	// 포션을 쓰거나 얻으면 컴포넌트가 브로드캐스트 → 바를 자동 갱신.
	UFUNCTION()
	void HandlePotionUsed(int32 SlotIndex);

	UFUNCTION()
	void HandlePotionEquipped(int32 SlotIndex, FName PotionID);

private:
	UCNF_PotionComponent* GetPotionComponent() const;
	void EnsureComponentBound();

	UPROPERTY()
	TWeakObjectPtr<UCNF_PotionComponent> CachedPotionComp;
};
