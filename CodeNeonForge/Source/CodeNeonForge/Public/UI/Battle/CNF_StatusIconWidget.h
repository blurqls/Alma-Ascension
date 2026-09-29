// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_StatusIconWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;

UCLASS()
class CODENEONFORGE_API UCNF_StatusIconWidget : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "StatusIcon")
	void SetupIcon(UTexture2D* IconTexture, int32 Value, bool bShowValue);

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ValueText;
};
