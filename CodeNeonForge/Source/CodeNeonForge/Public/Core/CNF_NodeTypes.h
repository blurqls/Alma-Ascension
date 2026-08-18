// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CNF_NodeTypes.generated.h"

/**
 * 던전 노드(층)의 콘텐츠 종류.
 * Combat/Boss 는 BattleManager 로 이어지고, Reward 는 즉시 보상 처리(현재는 미구현 스텁)로 이어진다.
 */
UENUM(BlueprintType)
enum class ECNF_NodeType : uint8
{
	None		UMETA(DisplayName = "None"),
	Combat		UMETA(DisplayName = "Combat"),
	Event		UMETA(DisplayName = "Event"),
	Shop		UMETA(DisplayName = "Shop"),
	Campfire	UMETA(DisplayName = "Campfire"),
	Boss		UMETA(DisplayName = "Boss"),
	Reward		UMETA(Hidden, DisplayName = "Reward"), // Deprecated
};

/**
 * 스테이지 2~9층 진입 시 플레이어에게 제시되는 선택지 하나.
 */
USTRUCT(BlueprintType)
struct FCNF_NodeOption
{
	GENERATED_BODY()

	/* 선택지 인덱스 (0~2). Server_SelectDungeonNode 검증용. */
	UPROPERTY(BlueprintReadOnly, Category = "Node")
	int32 OptionIndex = 0;

	/* 이 선택지의 노드 타입. */
	UPROPERTY(BlueprintReadOnly, Category = "Node")
	ECNF_NodeType NodeType = ECNF_NodeType::None;
};
