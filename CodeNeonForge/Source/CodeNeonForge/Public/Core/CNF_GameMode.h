// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/CNF_BattleManager.h"
#include "CNF_GameMode.generated.h"

class ACNF_BattleManager;
class ACNF_CharacterBase;
class UDataTable;

UCLASS()
class CODENEONFORGE_API ACNF_GameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACNF_GameMode();

	/* 현재 월드에 스폰된 BattleManager 인스턴스. 전투 맵 한정. */
	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	TObjectPtr<ACNF_BattleManager> BattleManagerInstance;

	/* 바벨탑 최대 층수. 이 층을 클리어하면 던전 완료 처리. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle")
	int32 MaxBabelFloor = 10;

	/* 로비 레벨 이름. 던전 클리어/사망 후 복귀 대상. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Level")
	FName LobbyLevelName = TEXT("LobbyLevel");

	/* 선택된 노드 레벨 이름으로 전이. 페이드아웃 후 OpenLevel 호출. */
	UFUNCTION(BlueprintCallable, Category = "Level")
	void TransitionToLevel(FName LevelName);

	
	/* 배틀 이벤트를 시작하는 함수, 실패시 false를 반환 */
	bool TryStartBattleEvent(FName BattleID);
	
	
	
	// TODO:: 임시 코드 추후 삭제 예정. 실제 필드/던전 진입 트리거가 생기면 그쪽에서 BattleID를 받아와야 함.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Temp")
	FName TestBattleID = TEXT("Battle_001");

	// TODO:: 임시 코드 추후 삭제 예정. 몹 조우 구성 조회용 데이터 테이블 (FCNF_BattleDataRow).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Temp")
	TObjectPtr<UDataTable> BattleDataTable;

	// TODO:: 임시 코드 추후 삭제 예정. 몹 개별 데이터 조회용 데이터 테이블 (FCNF_MonsterDataRow).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Temp")
	TObjectPtr<UDataTable> MonsterDataTable;

	// TODO:: 임시 코드 추후 삭제 예정.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Temp")
	TSubclassOf<ACNF_CharacterBase> DefaultMonsterClass;

	// TODO:: 임시 코드 추후 삭제 예정. 몹 스폰 시 플레이어 카메라로부터의 전방 거리.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Temp")
	float MonsterSpawnDistance = 1500.0f;

	// TODO:: 임시 코드 추후 삭제 예정. 몹 사이의 가로(카메라 방향에 수직) 스폰 간격.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Temp")
	float MonsterSpawnSpacing = 1000.0f;

	// TODO:: 임시 코드 추후 삭제 예정. 몹 스폰 높이(Z).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Temp")
	float MonsterSpawnHeight = 100.0f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBattleFinished(bool bIsPlayerVictory, FCNF_BattleReward RewardData);

	/* 전투 종료 중복 처리 방지 플래그 */
	bool bBattleFinishedHandled = false;

	// ─── TEMP/DEBUG ───────────────────────────────────────────────────────────
	// 실제 전투 트리거(방 진입, 몬스터 조우 등)가 아직 준비되지 않아
	// 던전 진입 시 레벨의 모든 캐릭터를 강제로 등록하고 전투를 임의로 개시하는 테스트 훅.
	// 실제 트리거 로직이 완성되면 이 함수와 타이머 호출부를 제거할 것.
	FTimerHandle DebugStartBattleTimerHandle;

	void Debug_ForceStartBattle();

	// TODO:: 임시 코드 추후 삭제 예정. 플레이어 카메라 시야 방향에 수직인 라인 위에 몹 스폰 위치/회전을 계산.
	FTransform GetMonsterSpawnTransform(int32 SpawnIndex, int32 TotalMonsterCount) const;
};
