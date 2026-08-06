// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_GameMode.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_GameInstance.h"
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

	if (BattleManagerInstance)
	{
		BattleManagerInstance->OnBattleFinished.AddDynamic(this, &ACNF_GameMode::HandleBattleFinished);
	}
}

void ACNF_GameMode::HandleBattleFinished(bool bIsPlayerVictory, FCNF_BattleReward RewardData)
{
	if (bBattleFinishedHandled)
	{
		return;
	}
	bBattleFinishedHandled = true;

	UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance());
	if (!GI)
	{
		return;
	}

	if (!bIsPlayerVictory)
	{
		// 패배: 세션 리셋 후 로비 복귀
		GI->ResetSession();
		TransitionToLevel(LobbyLevelName);
		return;
	}

	// 승리: 층 증가
	GI->CurrentBabelFloor++;

	if (GI->CurrentBabelFloor > MaxBabelFloor)
	{
		// 던전 클리어: 진화된 덱 저장 후 세션 리셋
		FString DeckNameStr = TEXT("Deck");
		if (GI->DeckList.IsValidIndex(GI->SelectedDeckIndex))
		{
			DeckNameStr = GI->DeckList[GI->SelectedDeckIndex].DeckName.ToString();
		}
		const FName PresetName = FName(*FString::Printf(TEXT("%s_Clear"), *DeckNameStr));
		GI->SaveCurrentDeckAsNewPreset(PresetName);
		GI->ResetSession();
		TransitionToLevel(LobbyLevelName);
	}
	// 클리어 전: 카드 보상 UI → 다음 층 전이는 블루프린트에서 처리
}

void ACNF_GameMode::TransitionToLevel(FName LevelName)
{
	// TODO: UMG 화면 페이드아웃 연출 후 OpenLevel 호출
	UGameplayStatics::OpenLevel(this, LevelName);
}
