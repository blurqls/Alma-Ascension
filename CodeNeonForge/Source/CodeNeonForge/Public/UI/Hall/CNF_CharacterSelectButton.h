// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_CharacterSelectButton.generated.h"

class UButton;
class UImage;
class UTexture2D;
struct FCNF_CharacterDataRow;

/* 버튼 클릭 시 클릭된 캐릭터의 CharacterID(DT_CharacterData 행 이름)를 전달하며 브로드캐스트 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCharacterSelectButtonClicked, FName, CharacterID);

/**
 * DT_CharacterData의 각 행마다 UCNF_CharacterSelectUI가 동적으로 생성하는 캐릭터 선택 썸네일 버튼
 * (WBP_CharacterSelectButton). 초상화(PortraitTexture) 이미지와 선택 전/후 테두리 이미지를 표시한다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_CharacterSelectButton : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "CharacterSelect")
	FOnCharacterSelectButtonClicked OnCharacterSelectButtonClicked;

	/* DT_CharacterData 행 데이터로 이 버튼을 초기화한다 (초상화 로드 + CharacterID 저장). */
	UFUNCTION(BlueprintCallable, Category = "CharacterSelect")
	void InitializeButton(FName InCharacterID, const FCNF_CharacterDataRow& InRow);

	/* 선택됨/선택 안 됨 상태에 맞는 테두리 이미지로 갱신한다. */
	UFUNCTION(BlueprintCallable, Category = "CharacterSelect")
	void SetSelected(bool bInSelected);

	UFUNCTION(BlueprintPure, Category = "CharacterSelect")
	FName GetCharacterID() const { return CharacterID; }

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Select;

	/* 캐릭터 초상화(PortraitTexture)를 띄우는 이미지 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Portrait;

	/* 선택 전/후 상태에 따라 브러시가 바뀌는 테두리 이미지 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_SelectionBorder;

	/* 선택되지 않았을 때 테두리 텍스처 */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect")
	TObjectPtr<UTexture2D> NormalBorderTexture;

	/* 선택되었을 때 테두리 텍스처 */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect")
	TObjectPtr<UTexture2D> SelectedBorderTexture;

private:
	UFUNCTION()
	void HandleClicked();

	FName CharacterID;
	bool bIsSelected = false;
};
