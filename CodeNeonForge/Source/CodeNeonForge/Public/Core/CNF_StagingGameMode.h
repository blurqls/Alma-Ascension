// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CNF_StagingGameMode.generated.h"

/**
 * 스테이징 레벨 전용 게임모드
 */
UCLASS()
class CODENEONFORGE_API ACNF_StagingGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACNF_StagingGameMode();

protected:
	virtual void BeginPlay() override;
};
