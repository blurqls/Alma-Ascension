// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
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
};
