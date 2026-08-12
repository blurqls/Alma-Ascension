// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CNF_HealthBarWidget.generated.h"

class UProgressBar;

/**
 * 캐릭터 헤드 위에 WidgetComponent로 띄우는 체력바. WBP_HealthBar에서 이 클래스를 부모로
 * 지정하고, ProgressBar를 "HealthBar" 이름으로 배치해야 BindWidget이 연결된다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_HealthBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/* 현재/최대 체력으로 게이지 비율을 갱신한다. */
	UFUNCTION(BlueprintCallable, Category = "HealthBar")
	void UpdateHealth(float CurrentHealth, float MaxHealth);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;
};
