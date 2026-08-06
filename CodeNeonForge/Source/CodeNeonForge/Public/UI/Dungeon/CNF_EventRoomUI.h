// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/CNF_EventDataRow.h"
#include "CNF_EventRoomUI.generated.h"

class UImage;
class UTextBlock;
class UVerticalBox;
class UCNF_EventChoiceButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEventChoiceSelected, int32, ChoiceIndex);

UCLASS()
class CODENEONFORGE_API UCNF_EventRoomUI : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Event")
	void InitializeEvent(const FCNF_EventDataRow& EventRow);

	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnEventChoiceSelected OnEventChoiceSelected;

protected:
	UPROPERTY(meta = (BindWidget))
	UImage* EventBackgroundImage;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* EventNameTextBlock;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* EventDescriptionTextBlock;

	UPROPERTY(meta = (BindWidgetOptional))
	UVerticalBox* ButtonBox;

	UPROPERTY(EditDefaultsOnly, Category = "Event")
	TSubclassOf<UCNF_EventChoiceButton> ChoiceButtonClass;

private:
	UFUNCTION()
	void HandleChoiceButtonClicked(int32 ChoiceIndex);
};
