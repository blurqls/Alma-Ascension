// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CNF_HallHUD.generated.h"

class UCNF_HallWidget;
/**
 * Hall(마을/스테이징 허브) 레벨 전용 HUD
 */
UCLASS()
class CODENEONFORGE_API ACNF_HallHUD : public AHUD
{
	GENERATED_BODY()

public:
	ACNF_HallHUD();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCNF_HallWidget> HallWidgetClass;

	UPROPERTY()
	TObjectPtr<UCNF_HallWidget> HallWidgetInstance;
};


