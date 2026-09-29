// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_EventChoiceButton.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEventChoicePicked, int32, ChoiceIndex);

UCLASS()
class CODENEONFORGE_API UCNF_EventChoiceButton : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable)
	FOnEventChoicePicked OnEventChoicePicked;

	// 이 버튼이 몇 번째 선택지인지 (EventRoomUI가 생성 직후 세팅)
	UPROPERTY(BlueprintReadOnly)
	int32 ChoiceIndex = 0;

	void SetChoiceText(const FText& InText);
	void SetChoiceDescription(const FText& InText);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	UButton* ChoiceButton;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* ChoiceNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* ChoiceDescriptionText;

private:
	UFUNCTION()
	void HandleClicked();
};
