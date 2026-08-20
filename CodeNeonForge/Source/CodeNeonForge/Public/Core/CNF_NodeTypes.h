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
 * 스테이지 전체 노드맵에서 한 노드(칸) 하나.
 * 한 행(Row)이 한 층에 대응하고, 같은 행 안의 여러 노드가 그 층에서 고를 수 있는 선택지들이다.
 * 실제 화면(WBP_NodeSelectUI)에는 스테이지의 모든 행이 한 번에 지도 형태로 표시되며,
 * 플레이어는 현재 위치한 노드와 NextColumnIndices로 연결된 다음 행의 노드만 선택할 수 있다.
 */
USTRUCT(BlueprintType)
struct FCNF_MapNode
{
	GENERATED_BODY()

	/* 이 노드가 속한 행 인덱스 (0부터 시작, 0 = 1층). */
	UPROPERTY(BlueprintReadOnly, Category = "Node")
	int32 RowIndex = 0;

	/* 같은 행 안에서 이 노드의 열 인덱스 (0부터 시작). */
	UPROPERTY(BlueprintReadOnly, Category = "Node")
	int32 ColumnIndex = 0;

	/* 이 노드의 실제 콘텐츠 타입. */
	UPROPERTY(BlueprintReadOnly, Category = "Node")
	ECNF_NodeType NodeType = ECNF_NodeType::None;

	/* 다음 행에서 이 노드와 선(경로)으로 연결되어, 여기서 도달 가능한 노드들의 열 인덱스 목록. */
	UPROPERTY(BlueprintReadOnly, Category = "Node")
	TArray<int32> NextColumnIndices;
};

/**
 * 한 행(층)에 속한 노드들의 집합.
 */
USTRUCT(BlueprintType)
struct FCNF_MapRow
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Node")
	TArray<FCNF_MapNode> Nodes;
};
