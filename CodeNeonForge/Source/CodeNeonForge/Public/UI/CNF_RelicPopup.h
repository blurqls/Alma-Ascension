// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "CNF_RelicPopup.generated.h"


class UTextBlock;
class UButton;
class UImage;
class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRelicPopupConfirmed);

UCLASS()
class CODENEONFORGE_API UCNF_RelicPopup : public UCNF_PopupBaseUI
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
	//유물 이름
	UPROPERTY(meta = (BindWidget, OptionalWidget= true))
	TObjectPtr<UTextBlock> Text_RelicName;
	
	//유물 설명 텍스트 
	UPROPERTY(meta = (BindWidget,OptionalWidget= true))
	TObjectPtr<UTextBlock> Text_RelicDescr;
	
	//유물 이미지
	UPROPERTY(meta = (BindWidget,OptionalWidget= true))
	TObjectPtr<UImage> Img_RelicIcon;
	
	//확인 버튼
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> Btn_Confirm;
	
	//유물 데이터 에셋
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> RelicDataTable;
	
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Relic")
	FOnRelicPopupConfirmed OnRelicPopupConfirmed;
	
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void ShowRelic(FName RelicID);
	
private:
	UFUNCTION()
	void OnConfirmButtonClicked();
	
	
		
	
};
