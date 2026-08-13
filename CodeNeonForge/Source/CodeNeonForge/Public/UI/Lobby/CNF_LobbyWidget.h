// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CNF_LobbyWidget.generated.h"

class UButton;
/**
 * 
 */
UCLASS()
class CODENEONFORGE_API UCNF_LobbyWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UCNF_LobbyWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeConstruct() override;

protected:
	// ---------------------------------------------------
	// UI 위젯 바인딩 (UMG의 이름과 변수명이 정확히 일치해야 함)
	// ---------------------------------------------------

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_GameStart;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Codex;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Character;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Setting;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Exit;
	
	// ---------------------------------------------------
	// 띄울 UI 클래스 등록 (블루프린트 디테일 패널에서 할당)
	// ---------------------------------------------------
	UPROPERTY(EditDefaultsOnly, Category = "Lobby UI")
	TSubclassOf<UUserWidget> CodexUIClass;

	UPROPERTY(EditDefaultsOnly, Category = "Lobby UI")
	TSubclassOf<UUserWidget> CharacterUIClass;

	UPROPERTY(EditDefaultsOnly, Category = "Lobby UI")
	TSubclassOf<UUserWidget> SettingUIClass;

private:
	// ---------------------------------------------------
	// 생성된 UI 인스턴스 보관용 (메모리 캐싱, 중복 생성 방지)
	// ---------------------------------------------------

	UPROPERTY()
	UUserWidget* CodexUIInstance;

	UPROPERTY()
	UUserWidget* CharacterUIInstance;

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
    void OnCharacterClicked();

    UFUNCTION()
    void OnSettingClicked();

    UFUNCTION()
    void OnExitClicked();
	
	// UI 인스턴스 생성 및 화면 출력
	void ShowUI(TSubclassOf<UUserWidget> UIClass, UUserWidget*& UIInstance);
};
