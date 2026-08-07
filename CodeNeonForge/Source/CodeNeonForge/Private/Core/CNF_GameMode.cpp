// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_GameMode.h"
#include "CodeNeonForge.h"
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

	UE_LOG(LogCNF, Log, TEXT("[GameMode] BeginPlay: 던전 레벨 진입"));

	// 전투 맵 진입 시 BattleManager 동적 스폰
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	BattleManagerInstance = GetWorld()->SpawnActor<ACNF_BattleManager>(
		ACNF_BattleManager::StaticClass(), SpawnParams);

	if (BattleManagerInstance)
	{
		BattleManagerInstance->OnBattleFinished.AddDynamic(this, &ACNF_GameMode::HandleBattleFinished);
		UE_LOG(LogCNF, Log, TEXT("[GameMode] BattleManager 스폰 성공: %s"), *BattleManagerInstance->GetName());
	}
	else
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] BattleManager 스폰 실패!"));
	}
}

void ACNF_GameMode::HandleBattleFinished(bool bIsPlayerVictory, FCNF_BattleReward RewardData)
{
	if (bBattleFinishedHandled)
	{
		return;
	}
	bBattleFinishedHandled = true;

	UE_LOG(LogCNF, Log, TEXT("[GameMode] 전투 종료: %s (Gold=%d, 카드후보=%d장, 물약=%s)"),
		bIsPlayerVictory ? TEXT("승리") : TEXT("패배"),
		RewardData.GoldReward,
		RewardData.CardDraftOptions.Num(),
		RewardData.bHasPotionReward ? TEXT("있음") : TEXT("없음"));

	UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance());
	if (!GI)
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] HandleBattleFinished: GameInstance 캐스트 실패"));
		return;
	}

	if (!bIsPlayerVictory)
	{
		// 패배: 세션 리셋 후 로비 복귀
		UE_LOG(LogCNF, Log, TEXT("[GameMode] 패배 처리: 세션 리셋 후 로비(%s)로 이동"), *LobbyLevelName.ToString());
		GI->ResetSession();
		TransitionToLevel(LobbyLevelName);
		return;
	}

	// 승리: 층 증가
	GI->CurrentBabelFloor++;
	UE_LOG(LogCNF, Log, TEXT("[GameMode] 승리: BabelFloor=%d / %d"), GI->CurrentBabelFloor, MaxBabelFloor);

	if (GI->CurrentBabelFloor > MaxBabelFloor)
	{
		// 던전 클리어: 진화된 덱 저장 후 세션 리셋
		FString DeckNameStr = TEXT("Deck");
		if (GI->DeckList.IsValidIndex(GI->SelectedDeckIndex))
		{
			DeckNameStr = GI->DeckList[GI->SelectedDeckIndex].DeckName.ToString();
		}
		const FName PresetName = FName(*FString::Printf(TEXT("%s_Clear"), *DeckNameStr));
		UE_LOG(LogCNF, Log, TEXT("[GameMode] 던전 클리어! 덱 저장: %s"), *PresetName.ToString());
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
