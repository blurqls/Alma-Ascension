// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/CNF_RelicDataRow.h"
#include "CNF_RelicBarWidget.generated.h"

class UWrapBox;
class UCNF_RelicSlotWidget;
class UCNF_RelicComponent;

/**
 * 보유 성유물을 나열하는 바. 플레이어의 RelicComponent를 읽어
 * 보유 개수만큼 RelicSlotWidget을 동적으로 생성해 채운다.
 * 성유물 획득 델리게이트(OnRelicObtained)에 바인딩해 자동 갱신한다. (개수 고정 없음)
 */
UCLASS()
class CODENEONFORGE_API UCNF_RelicBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/* RelicComponent의 현재 보유 목록으로 슬롯을 전부 다시 그린다. */
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void RefreshRelics();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/* 슬롯들이 담기는 컨테이너. WBP에서 이 이름으로 WrapBox를 배치한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWrapBox> Box_Relics;

	/* 슬롯 하나를 만들 때 사용할 위젯 클래스(WBP_RelicSlot을 지정). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	TSubclassOf<UCNF_RelicSlotWidget> RelicSlotClass;

	/* 성유물을 얻으면 컴포넌트가 브로드캐스트 → 바를 자동 갱신. */
	UFUNCTION()
	void HandleRelicObtained(FCNF_RelicItem NewRelic);

private:
	UCNF_RelicComponent* GetRelicComponent() const;

	UPROPERTY()
	TWeakObjectPtr<UCNF_RelicComponent> CachedRelicComp;
};
