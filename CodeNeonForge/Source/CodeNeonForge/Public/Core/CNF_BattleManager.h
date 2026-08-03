// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "CNF_BattleManager.generated.h"

class ACNF_CharacterBase;

// ─── UI 연동 델리게이트 ──────────────────────────────────────────────────────
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTurnChanged,    bool, bIsPlayerTurn, int32, CurrentRound);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam (FOnBattleFinished, bool, bIsPlayerVictory);

UCLASS()
class CODENEONFORGE_API ACNF_BattleManager : public AInfo
{
	GENERATED_BODY()

public:
	ACNF_BattleManager();

	// ─── 전투 상태 ───────────────────────────────────────────────────────────

	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	bool bIsPlayerTurn = false;

	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	int32 CurrentRoundNumber = 0;

	/* 전투 참여자 전원 (플레이어 + 적) */
	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	TArray<TObjectPtr<ACNF_CharacterBase>> Combatants;

	/* TeamID == 0 기준으로 자동 분류 */
	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	TObjectPtr<ACNF_CharacterBase> PlayerCharacter;

	// ─── 핵심 턴제 연산 ─────────────────────────────────────────────────────

	/* 전투 참여자 등록. TeamID == 0 이면 PlayerCharacter 로 자동 지정. 중복 무시. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void RegisterCombatant(ACNF_CharacterBase* NewCombatant);

	/* 전투 개시. CurrentRoundNumber = 1 초기화 후 StartPlayerTurn 연쇄. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void StartBattle();

	/* 플레이어 턴 시작. 마나 3 완충, 방어도 0 리셋, 5장 드로우. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void StartPlayerTurn();

	/* 플레이어 턴 종료. 손패 전량 버림 후 ExecuteEnemyIntents 전환. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void EndPlayerTurn();

	/* 생존 적 전원의 Intent 를 순서대로 수행. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void ExecuteEnemyIntents();

	/* 승패 판정. 결과에 따라 OnBattleFinished 발송. 미결 시 다음 라운드 진입. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void CheckWinCondition();

	// ─── UMG UI 델리게이트 ──────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Battle|Delegates")
	FOnTurnChanged OnTurnChanged;

	UPROPERTY(BlueprintAssignable, Category = "Battle|Delegates")
	FOnBattleFinished OnBattleFinished;
};
