// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CNF_HallGameMode.generated.h"

/**
 * Hall(스테이징 허브) 레벨 전용 게임모드
 */
UCLASS()
class CODENEONFORGE_API ACNF_HallGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACNF_HallGameMode();

protected:
	virtual void BeginPlay() override;
};
