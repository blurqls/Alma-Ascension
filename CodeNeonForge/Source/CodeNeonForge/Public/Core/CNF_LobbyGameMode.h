// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CNF_LobbyGameMode.generated.h"

/**
 * 로비(메인 메뉴) 레벨 전용 게임모드
 */
UCLASS()
class CODENEONFORGE_API ACNF_LobbyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACNF_LobbyGameMode();

protected:
	virtual void BeginPlay() override;

	void StartSteamLogin();

	UFUNCTION()
	void HandleSteamLoginComplete(bool bSuccess, const FString& DisplayName, const FString& ErrorMessage);
};
