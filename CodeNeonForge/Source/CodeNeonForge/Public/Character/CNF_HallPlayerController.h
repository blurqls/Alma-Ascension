// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CNF_HallPlayerController.generated.h"

class UUserWidget;

/**
 * Hall(마을/스테이징 허브) 레벨 전용 플레이어 컨트롤러
 * - WASD/Space로 캐릭터를 직접 조작하므로 게임 전용 입력 모드로 고정
 */
UCLASS()
class CODENEONFORGE_API ACNF_HallPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACNF_HallPlayerController();

	/* 개발자 디버그 치트 위젯 클래스 (WBP_DebugCheatMenu) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Debug")
	TSubclassOf<UUserWidget> DebugCheatMenuClass;

	/* 디버그 메뉴 토글 단축키 (기본값: F12 - 언리얼 F1 와이어프레임 뷰 모드 충돌 방지) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Debug")
	FKey DebugToggleKey = EKeys::F12;

	/* 디버그 위젯 인스턴스 */
	UPROPERTY()
	TObjectPtr<UUserWidget> DebugCheatMenuInstance;

	/* 디버그 메뉴 토글 함수 */
	UFUNCTION(BlueprintCallable, Category = "Debug")
	void ToggleDebugMenu();

	/* 캐릭터 선택 위젯 블루프린트 클래스 (WBP_CharacterSelectUI) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Lobby|UI")
	TSubclassOf<UUserWidget> CharacterSelectUIClass;

	/* 던전 입장 / 모험 시작 클릭 시 캐릭터 선택 화면(WBP_CharacterSelectUI)을 띄우는 함수 */
	UFUNCTION(BlueprintCallable, Category = "Lobby|UI")
	void OpenCharacterSelectUI();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
};
