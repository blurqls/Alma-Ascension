// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CNF_LoadingScreenWidget.generated.h"

class UImage;
class UProgressBar;
class UCNF_LoadingScreenDataAsset;

/* 레벨 전환 로딩 화면. WBP 없이 생성되면 배경 이미지 + 하단 로딩바 레이아웃을 코드로 만든다. */
UCLASS()
class CODENEONFORGE_API UCNF_LoadingScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/* 배경(랜덤 1장)과 로딩바 색을 적용한다. Data가 없으면 검은 배경. */
	void ApplyData(const UCNF_LoadingScreenDataAsset* Data);

	void SetProgress(float InProgress);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> BackgroundImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> LoadingBar;

private:
	void BuildDefaultLayout();
};
