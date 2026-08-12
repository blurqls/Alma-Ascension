// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_GameMode.h"
#include "CodeNeonForge.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
#include "Character/CNF_AIController.h"
#include "Data/CNF_BattleDataRow.h"
#include "Data/CNF_MonsterDataRow.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Camera/PlayerCameraManager.h"
#include "Math/RotationMatrix.h"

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
}

// TODO:: 임시 코드 추후 삭제 예정. 플레이어 카메라 시야 방향(Yaw)에 수직인 축을 따라
// 몹을 나열하는 스폰 위치/회전을 계산한다. 몹은 카메라를 바라보도록 회전시킨다.
FTransform ACNF_GameMode::GetMonsterSpawnTransform(int32 SpawnIndex, int32 TotalMonsterCount) const
{
	FVector CameraLocation = FVector::ZeroVector;
	FRotator CameraRotation = FRotator::ZeroRotator;

	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (PC->PlayerCameraManager)
		{
			CameraLocation = PC->PlayerCameraManager->GetCameraLocation();
			CameraRotation = PC->PlayerCameraManager->GetCameraRotation();
		}
	}

	// Pitch/Roll을 제거해 수평면 기준으로만 정렬(몹이 카메라 위/아래 각도에 밀려나지 않도록).
	const FRotator FlatCameraRotation(0.0f, CameraRotation.Yaw, 0.0f);
	const FVector ForwardVector = FlatCameraRotation.Vector();
	const FVector RightVector   = FRotationMatrix(FlatCameraRotation).GetUnitAxis(EAxis::Y);

	const FVector FormationCenter = CameraLocation + ForwardVector * MonsterSpawnDistance;
	const float OffsetFromCenter = (SpawnIndex - (TotalMonsterCount - 1) * 0.5f) * MonsterSpawnSpacing;

	FVector SpawnLocation = FormationCenter + RightVector * OffsetFromCenter;
	SpawnLocation.Z = MonsterSpawnHeight;

	// 몹이 플레이어를 향하도록, 카메라 시야의 반대 방향을 바라보게 회전.
	const FRotator SpawnRotation = (-ForwardVector).Rotation();

	return FTransform(SpawnRotation, SpawnLocation);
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

	UE_LOG(LogCNF, Log, TEXT("[GameMode] Debug_ForceStartBattle: 캐릭터 %d명 등록 완료 → 몹 조우 스폰 후 전투 개시"),
		FoundCharacters.Num());

	if (TryStartBattleEvent(TestBattleID))
	{
		BattleManagerInstance->StartBattle();	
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

bool ACNF_GameMode::TryStartBattleEvent(FName BattleID)
{
	if (!HasAuthority() || !BattleManagerInstance || !BattleDataTable || !MonsterDataTable || !DefaultMonsterClass)
	{
		return false;
	}
	
	
	// BattleID에서 읽어오기
	const FCNF_BattleDataRow* BattleRow = BattleDataTable->FindRow<FCNF_BattleDataRow>(
	BattleID, TEXT("SpawnTestMonsterEncounter"));
	if (!BattleRow)
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] BattleDataRow에서 BattleID '%s' 를 찾을 수 없음"), *BattleID.ToString());
		return false;
	}
	
	// 몬스터 배치
	const int32 TotalMonsterCount = BattleRow->MonsterComposition.Num();
	int32 SpawnIndex = 0;
	for (const FName& MonsterID : BattleRow->MonsterComposition)
	{
		const FCNF_MonsterDataRow* MonsterRow = MonsterDataTable->FindRow<FCNF_MonsterDataRow>(MonsterID, TEXT("SpawnTestMonsterEncounter"));
		if (!MonsterRow)
		{
			UE_LOG(LogCNF, Warning, TEXT("[GameMode] SpawnTestMonsterEncounter: MonsterID '%s' 를 찾을 수 없음"), *MonsterID.ToString());
			++SpawnIndex;
			continue;
		}

		const FTransform SpawnTransform = GetMonsterSpawnTransform(SpawnIndex, TotalMonsterCount);
		++SpawnIndex;

		ACNF_CharacterBase* SpawnedMonster = GetWorld()->SpawnActor<ACNF_CharacterBase>(
			DefaultMonsterClass, SpawnTransform.GetLocation(), SpawnTransform.Rotator());
		if (!SpawnedMonster)
		{
			continue;
		}

		ACNF_AIController* AIController = Cast<ACNF_AIController>(SpawnedMonster->GetController());
		if (!AIController)
		{
			AIController = GetWorld()->SpawnActor<ACNF_AIController>();
			AIController->Possess(SpawnedMonster);
		}

		SpawnedMonster->InitializeFromMonsterData(*MonsterRow);
		BattleManagerInstance->RegisterCombatant(SpawnedMonster);
	}
	
	return true;
}
