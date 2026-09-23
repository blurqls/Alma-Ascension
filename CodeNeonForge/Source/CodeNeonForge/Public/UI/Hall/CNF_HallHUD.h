// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CNF_HallHUD.generated.h"

class UUserWidget;

/**
 * Hall(마을/스테이징 허브) 레벨 전용 HUD
 * 캐릭터 선택 화면(WBP_CharacterSelectUI)을 등록해 생성/재사용을 관리한다.
 */
UCLASS()
class CODENEONFORGE_API ACNF_HallHUD : public AHUD
{
	GENERATED_BODY()

public:
	ACNF_HallHUD();

	/* 이미 생성된 인스턴스가 있으면 그대로 보여주고, 없으면 새로 만들어 뷰포트에 표시한다. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowCharacterSelectUI();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> CharacterSelectUIClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> CharacterSelectUIInstance;
};
