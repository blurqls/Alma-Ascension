// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CNF_LobbyWidget.generated.h"

class UButton;
class UImage;

/**
 * 
 */
UCLASS()
class CODENEONFORGE_API UCNF_LobbyWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UCNF_LobbyWidget(const FObjectInitializer& ObjectInitializer);

	static constexpr int32 ZOrder_LobbyModal = 10;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	// ---------------------------------------------------
	// UI 위젯 바인딩 (UMG의 이름과 변수명이 정확히 일치해야 함)
	// ---------------------------------------------------

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_GameStart;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Codex;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Setting;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Exit;

	// ---------------------------------------------------
	// 버튼 밑줄 이미지 (WBP_MainLobbyUI에서 이름이 일치하면 자동 바인딩)
	// ---------------------------------------------------
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Line_GameStart;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Line_Codex;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Line_Setting;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Line_Exit;
	
	// ---------------------------------------------------
	// 띄울 UI 클래스 등록 (블루프린트 디테일 패널에서 할당)
	// ---------------------------------------------------
	UPROPERTY(EditDefaultsOnly, Category = "Lobby UI")
	TSubclassOf<UUserWidget> CodexUIClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "Lobby UI")
	TSubclassOf<UUserWidget> SettingUIClass;

private:
	// ---------------------------------------------------
	// 생성된 UI 인스턴스 보관용 (메모리 캐싱, 중복 생성 방지)
	// ---------------------------------------------------

	UPROPERTY()
	UUserWidget* CodexUIInstance;
	
	UPROPERTY()
	UUserWidget* SettingUIInstance;
	
    // ---------------------------------------------------
    // 버튼 클릭 이벤트 처리 함수
    // ---------------------------------------------------
    
    UFUNCTION()
    void OnGameStartClicked();

    UFUNCTION()
    void OnCodexClicked();
	
    UFUNCTION()
    void OnSettingClicked();

    UFUNCTION()
    void OnExitClicked();

	// ---------------------------------------------------
	// 버튼 마우스 호버 / 언호버 이벤트 처리 함수 (밑줄 표시/숨김)
	// ---------------------------------------------------

	UFUNCTION()
	void OnGameStartHovered();
	UFUNCTION()
	void OnGameStartUnhovered();

	UFUNCTION()
	void OnCodexHovered();
	UFUNCTION()
	void OnCodexUnhovered();

	UFUNCTION()
	void OnSettingHovered();
	UFUNCTION()
	void OnSettingUnhovered();

	UFUNCTION()
	void OnExitHovered();
	UFUNCTION()
	void OnExitUnhovered();

	/* 버튼 하위 트리의 밑줄용 UImage 자동 검색 헬퍼 */
	UImage* FindChildUnderlineImage(UButton* TargetButton) const;
	
	// UI 인스턴스 생성 및 화면 출력
	void ShowUI(TSubclassOf<UUserWidget> UIClass, UUserWidget*& UIInstance);
};
