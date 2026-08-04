// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CNF_DungeonHUD.generated.h"

class UCNF_DungeonWidget;

/**
 *
 */
UCLASS()
class CODENEONFORGE_API ACNF_DungeonHUD : public AHUD
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCNF_DungeonWidget> DungeonWidgetClass;

	UPROPERTY()
	TObjectPtr<UCNF_DungeonWidget> DungeonWidgetInstance;
};
