// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CNF_LoadingScreenWidget.generated.h"

class UImage;
class UProgressBar;
class UCNF_LoadingScreenDataAsset;
class UTexture2D;

/* 레벨 전환 로딩 화면. WBP 없이 생성되면 배경 이미지 + 하단 로딩바 레이아웃을 코드로 만든다. */
UCLASS()
class CODENEONFORGE_API UCNF_LoadingScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/* 배경 텍스처를 적용한다(null이면 그대로). 로딩바 색은 기본 레이아웃일 때만 적용 - WBP는 자체 스타일 유지. */
	void ApplyData(const UCNF_LoadingScreenDataAsset* Data, UTexture2D* Background);

	void SetProgress(float InProgress);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> BackgroundImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> LoadingBar;

private:
	void BuildDefaultLayout();

	bool bUsesDefaultLayout = false;
};
