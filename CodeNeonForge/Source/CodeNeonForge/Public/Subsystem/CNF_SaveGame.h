// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "CNF_SaveGame.generated.h"

/**
 * CodeNeonForge 영구 로컬 세이브 데이터 객체 (.sav 파일 저장용)
 */
UCLASS()
class CODENEONFORGE_API UCNF_SaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/* 최고 도달 층수 (1~15) */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	int32 HighestBabelFloor = 1;

	/* 해금된 최고 승천 난이도 레벨 (0~20) */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	int32 HighestAscensionLevel = 0;

	/* 회차 최고 누적 점수 */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	int32 HighestScore = 0;

	/* 아카식 도감 해금된 카드 ID 리스트 */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	TArray<FName> UnlockedCardIDs;

	/* 아카식 도감 해금된 성유물 ID 리스트 */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	TArray<FName> UnlockedRelicIDs;

	/* 아카식 도감 해금된 적 몬스터 ID 리스트 */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	TArray<FName> UnlockedMonsterIDs;
};
