// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/CNF_TowerThemeData.h"
#include "CNF_BattleDataRow.generated.h"

/**
 * 전투 조우 DataTable 행 구조체. BattleID로 조회해 몹 구성을 가져온다.
 */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_BattleDataRow : public FTableRowBase
{
	GENERATED_BODY()

	/* 전투 조우 고유 ID */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle")
	FName BattleID;

	/* 이 전투에 등장하는 몬스터 ID 목록 (MonsterDataTable의 MonsterID 참조) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle")
	TArray<FName> MonsterComposition;

	/* ⭐️ 등장 대상 층 테마 (도서관, 바다, 숲, 기계도시, 바위터널, 용암, 설원, 안개, 천공, 우주, 제단) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Filter")
	ECNF_TowerTheme Theme = ECNF_TowerTheme::Library;

	/* ⭐️ 보스 전투 여부 (True: 보스 노드 전용, False: 일반 전투 노드 전용) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Filter")
	bool bIsBossEncounter = false;

	/* ⭐️ 1-1층 (시작 쉬운 전투) 전용 조우 지정 (True 시 1-1층 조우 전용) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Filter")
	bool bIsFloor1Encounter = false;

	/* ⭐️ 등장 최소 층수 (기본값 1, 여두목 등 강한 몬스터는 2~3으로 설정 시 1-1층 출현 방지!) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Filter")
	int32 MinFloor = 1;

	/* ⭐️ 등장 최대 층수 (기본값 101) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Filter")
	int32 MaxFloor = 101;
};
