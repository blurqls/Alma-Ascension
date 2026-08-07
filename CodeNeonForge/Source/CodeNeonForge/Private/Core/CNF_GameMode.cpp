// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_GameMode.h"
#include "CodeNeonForge.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
#include "Character/CNF_AIController.h"
#include "Data/CNF_MonsterDataRow.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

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

		// TEMP/DEBUG: 실제 전투 트리거(방 진입 등)가 아직 없으므로,
		// 모든 캐릭터의 BeginPlay(DeckComponent 덱 주입 포함)가 끝난 뒤 실행되도록
		// 한 프레임 이상 지연시켜 강제로 전투를 개시한다.
		GetWorldTimerManager().SetTimer(
			DebugStartBattleTimerHandle,
			this,
			&ACNF_GameMode::Debug_ForceStartBattle,
			0.2f,
			false);
	}
	else
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] BattleManager 스폰 실패!"));
	}

	// TODO:: 임시 코드 추후 삭제 예정, 임시로 작성한 몹과 조우 추가
	SpawnTestMonsterEncounter();
}

void ACNF_GameMode::SpawnTestMonsterEncounter()
{
	if (!HasAuthority() || !TestMonsterDataTable || !TestMonsterClass)
	{
		return;
	}

	const FCNF_MonsterDataRow* Row = TestMonsterDataTable->FindRow<FCNF_MonsterDataRow>(
		TestMonsterRowName, TEXT("SpawnTestMonsterEncounter"));
	if (!Row)
	{
		return;
	}

	// TODO:: 몹 스폰 좌표가 없어서 고정좌표 사용, 추후 변경 필요
	const FVector SpawnLocation(300.0f, 0.0f, 100.0f);

	ACNF_CharacterBase* SpawnedMonster = GetWorld()->SpawnActor<ACNF_CharacterBase>(
		TestMonsterClass, SpawnLocation, FRotator::ZeroRotator);
	if (!SpawnedMonster)
	{
		return;
	}

	ACNF_AIController* AIController = Cast<ACNF_AIController>(SpawnedMonster->GetController());
	if (!AIController)
	{
		AIController = GetWorld()->SpawnActor<ACNF_AIController>();
		AIController->Possess(SpawnedMonster);
	}

	SpawnedMonster->InitializeFromMonsterData(*Row);
}

// ─────────────────────────────────────────────────────────────────────────────
// Debug_ForceStartBattle (TEMP)
// 실제 전투 트리거가 준비되기 전까지, 던전 진입 시 레벨의 모든 캐릭터를
// BattleManager에 강제로 등록하고 StartBattle()을 호출해 플레이어 턴까지 세팅한다.
// 실제 트리거(방 진입/몬스터 조우 등)가 구현되면 이 함수와 호출부를 제거할 것.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::Debug_ForceStartBattle()
{
	if (!BattleManagerInstance)
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameMode] Debug_ForceStartBattle 스킵: BattleManagerInstance가 null"));
		return;
	}

	TArray<AActor*> FoundCharacters;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACNF_CharacterBase::StaticClass(), FoundCharacters);

	for (AActor* Actor : FoundCharacters)
	{
		if (ACNF_CharacterBase* Character = Cast<ACNF_CharacterBase>(Actor))
		{
			BattleManagerInstance->RegisterCombatant(Character);
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[GameMode] Debug_ForceStartBattle: 캐릭터 %d명 등록 완료 → 전투 강제 개시"),
		FoundCharacters.Num());

	BattleManagerInstance->StartBattle();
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
