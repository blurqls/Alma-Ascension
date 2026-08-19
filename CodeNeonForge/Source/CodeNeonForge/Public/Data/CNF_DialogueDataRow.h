// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CNF_DialogueDataRow.generated.h"

class UTexture2D;

/**
 * 대화 중 플레이어에게 제시되는 개별 선택지 구조체
 */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_DialogueChoice
{
	GENERATED_BODY()

	/* 선택지 버튼에 표출될 텍스트 (예: "⬩ 1. 네온 코어 선물하기") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText ChoiceText;

	/* 선택 시 이동할 다음 대화 ID (NAME_None 이면 대화 종료 또는 액션 수행) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName NextDialogueID = NAME_None;

	/* 선택 시 발동할 게임플레이 액션 태그 (예: Action_Gift, Action_ForgeCard, Action_Shop, Action_DungeonStart) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName ActionTag = NAME_None;

	/* 선택지 활성화에 필요한 최소 호감도 레벨 (0이면 무조건 활성) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Affinity")
	int32 RequiredAffinityLevel = 0;

	/* 선택 시 증가할 호감도 포인트 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Affinity")
	int32 AffinityGainOnSelect = 0;
};

/**
 * 대화의 1개 대사 단위 구조체
 */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_DialogueLine
{
	GENERATED_BODY()

	/* 화자 이름 (비어있으면 기본 SpeakerName 사용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText SpeakerName;

	/* 대사 텍스트 본문 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (MultiLine = true))
	FText DialogueText;

	/* 이 대사에서 표시할 전용 2D 스탠딩 일러스트 오버라이드 (비어있으면 기본 Portrait 사용) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Visual")
	TSoftObjectPtr<UTexture2D> PortraitOverride;

	/* 표정/감정 태그 (예: Normal, Smile, Surprise, Angry, Thinking) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Visual")
	FName EmotionTag = TEXT("Normal");

	/* 자동 넘김 딜레이 (0 이면 플레이어 입력 대기) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	float AutoAdvanceDelay = 0.0f;
};

/**
 * 대화 데이터테이블 행 구조체 (DT_DialogueData)
 */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_DialogueDataRow : public FTableRowBase
{
	GENERATED_BODY()

	/* 고유 대화 세션 ID (RowName과 일치) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName DialogueID = NAME_None;

	/* 연결된 대상 NPC 고유 ID (호감도 조회/증가용, 예: Helia, Vex, Kyle) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName NPCID = NAME_None;

	/* 기본 화자 표출 명칭 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText DefaultSpeakerName;

	/* 기본 2D 스탠딩 일러스트 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Visual")
	TSoftObjectPtr<UTexture2D> DefaultPortrait;

	/* 순차적으로 출력될 대사 목록 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	TArray<FCNF_DialogueLine> DialogueLines;

	/* 마지막 대사 종료 시 우측 상단에 띄울 선택지 목록 (비어있으면 대화 종료) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	TArray<FCNF_DialogueChoice> Choices;

	/* 선택지가 없을 때 대화 종료 후 자동으로 이어질 기본 다음 대화 ID */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FName DefaultNextDialogueID = NAME_None;
};
