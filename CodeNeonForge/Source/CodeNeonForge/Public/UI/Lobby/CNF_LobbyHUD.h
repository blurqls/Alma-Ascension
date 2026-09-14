// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CNF_LobbyHUD.generated.h"

class UCNF_LobbyWidget;
/**
 * 
 */
UCLASS()
class CODENEONFORGE_API ACNF_LobbyHUD : public AHUD
{
	GENERATED_BODY()
	
public:
	ACNF_LobbyHUD();

	static constexpr int32 ZOrder_LobbyWidget = 0;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCNF_LobbyWidget> LobbyWidgetClass;

	UPROPERTY()
	TObjectPtr<UCNF_LobbyWidget> LobbyWidgetInstance;
};
