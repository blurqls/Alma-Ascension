// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CNF_HallWidget.generated.h"

class UButton;
/**
 * Hall(마을/스테이징 허브) 레벨 전용 위젯
 */
UCLASS()
class CODENEONFORGE_API UCNF_HallWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCNF_HallWidget(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> CharacterSelectUIClass;

protected:
	// ---------------------------------------------------
	// UI 위젯 바인딩 (UMG의 이름과 변수명이 정확히 일치해야 함)
	// ---------------------------------------------------

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_DungeonStart;

	// 세이브 데이터 전체 초기화 버튼 (테스트/디버그용, 없어도 무방하므로 Optional)
	UPROPERTY(meta = (BindWidgetOptional))
	UButton* Btn_ResetSave;

private:
	// ---------------------------------------------------
	// 버튼 클릭 이벤트 처리 함수
	// ---------------------------------------------------

	UFUNCTION()
	void OnDungeonStartClicked();

	UFUNCTION()
	void OnResetSaveClicked();
};
