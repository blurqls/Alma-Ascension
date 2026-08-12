// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CNF_HallPlayerController.generated.h"

/**
 * Hall(마을/스테이징 허브) 레벨 전용 플레이어 컨트롤러
 * - WASD/Space로 캐릭터를 직접 조작하므로 게임 전용 입력 모드로 고정
 */
UCLASS()
class CODENEONFORGE_API ACNF_HallPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
};
