// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CNF_AchievementDataRow.generated.h"

/* 업적 달성 판정 방식. */
UENUM(BlueprintType)
enum class ECNF_AchievementCondition : uint8
{
	/* 코드/Blueprint 에서 UnlockAchievement 로 직접 해제 (특이 트리거: 이상한 곳 클릭, 첫 로그인 등). */
	Manual,
	/* StatId 스탯이 Threshold 이상이 되면 자동 해제 (수치형: 층 도달, 누적 킬 등). */
	StatThreshold,
};

/* 업적 하나의 정의. DataTable(RowStruct = FCNF_AchievementDataRow) 로 관리한다.
 * 업적 추가 = 행 하나. 표시 이름/아이콘은 Steamworks 에 있으므로 필수 값은 SteamApiName 과 조건뿐이다. */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_AchievementDataRow : public FTableRowBase
{
	GENERATED_BODY()

	/* Steamworks 에 등록한 업적 API 이름 (예: "ACH_WIN_ONE_GAME"). 해제 시 Steam 에 넘기는 키. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Achievement")
	FName SteamApiName;

	/* 게임 내 표시용 이름(선택). 자체 업적 UI 용. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Achievement")
	FText DisplayName;

	/* 게임 내 표시용 설명(선택). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Achievement")
	FText Description;

	/* 판정 방식(직접 해제 / 스탯 임계값 자동 해제). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Achievement")
	ECNF_AchievementCondition ConditionType = ECNF_AchievementCondition::Manual;

	/* StatThreshold 전용: 이 스탯 값을 기준으로 판정 (예: "FloorReached", "BossKills"). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Achievement", meta = (EditCondition = "ConditionType == ECNF_AchievementCondition::StatThreshold"))
	FName StatId;

	/* StatThreshold 전용: 해제에 필요한 스탯 임계값. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Achievement", meta = (EditCondition = "ConditionType == ECNF_AchievementCondition::StatThreshold", ClampMin = "1"))
	int32 Threshold = 1;
};
