// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_GameMode.h"
#include "Core/CNF_BattleManager.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
#include "Kismet/GameplayStatics.h"

ACNF_GameMode::ACNF_GameMode()
{
	DefaultPawnClass       = ACNF_CharacterBase::StaticClass();
	PlayerControllerClass  = ACNF_PlayerController::StaticClass();
	BattleManagerInstance  = nullptr;
}

void ACNF_GameMode::BeginPlay()
{
	Super::BeginPlay();

	// 전투 맵 진입 시 BattleManager 동적 스폰
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	BattleManagerInstance = GetWorld()->SpawnActor<ACNF_BattleManager>(
		ACNF_BattleManager::StaticClass(), SpawnParams);

	// TODO: UCNF_GameInstance 에서 마스터 덱·유물 리스트를 불러와 BattleManager 초기화
}

void ACNF_GameMode::TransitionToLevel(FName LevelName)
{
	// TODO: UMG 화면 페이드아웃 연출 후 OpenLevel 호출
	UGameplayStatics::OpenLevel(this, LevelName);
}
