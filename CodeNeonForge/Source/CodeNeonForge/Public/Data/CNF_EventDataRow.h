// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/CNF_CardDataRow.h"
#include "CNF_EventDataRow.generated.h"

class UTexture2D;

/**
 * 미스테리 이벤트 선택지 구조체 (A/B/C 버튼 텍스트 및 결과 연산)
 */
USTRUCT(BlueprintType)
struct FCNF_EventChoice
{
	GENERATED_BODY()

	/* 선택지 고유 식별자 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	FName EventChoiceID;

	/* 선택지를 짧게 부르는 이름 (기획/에디터 참조용) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	FText ChoiceName;

	/* 선택지에 대한 세부 설명 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	FText ChoiceDescription;

	/* 골드 변동 수치 (양수: 획득, 음수: 소모) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	int32 GoldDelta = 0;

	/* 최대 체력 변동 수치 (양수: 증가, 음수: 감소) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	float MaxHealthDelta = 0.f;

	/* 현재 체력 변동 수치 (양수: 회복, 음수: 피해) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	float HealthDelta = 0.f;

	/* 획득하는 카드 ID (없으면 None, bPlayerChoosesCardReward=true면 무작위 3장 중 선택) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	FName RewardCardID;

	/* true: 3장의 무작위 카드 후보 중 1장 선택(드래프트 모달 팝업), false: RewardCardID 고정 획득 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	bool bPlayerChoosesCardReward = false;

	/* 덱에서 제거할 카드 매수 (0이면 제거 없음) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	int32 CardRemoveCount = 0;

	/* true: 플레이어가 직접 골라서 제거, false: 랜덤으로 제거 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	bool bPlayerChoosesCardRemoval = true;

	/* 획득하는 유물 ID (없으면 None, 있으면 무조건 획득) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	FName RewardRelicID;

	/* 보유 유물 중 제거할 개수 (0이면 제거 없음) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	int32 RelicRemoveCount = 0;

	/* true: 플레이어가 직접 골라서 제거, false: 랜덤으로 제거 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	bool bPlayerChoosesRelicRemoval = true;

	/* ⭐️ true: 플레이어가 덱에서 카드를 1장 골라 마법 부여(인챈트) 적용 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Enchantment")
	bool bPlayerChoosesCardEnchantment = false;

	/* ⭐️ 카드에 부여할 인챈트 속성 종류 (Enum 기반) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Enchantment")
	ECNF_CardEnchantment EnchantmentToApply = ECNF_CardEnchantment::None;

	/* ⭐️ 카드에 부여할 인챈트 GameplayTag (예: Enchantment.Venom, Enchantment.Engraved) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Enchantment")
	FGameplayTag EnchantmentTagToApply;
};

/**
 * 미스테리 이벤트 DataTable 행 구조체
 */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_EventDataRow : public FTableRowBase
{
	GENERATED_BODY()

	/* 미스테리 이벤트 고유 ID */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	FName EventID;

	/* 이벤트 내러티브 제목 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	FText EventTitle;

	/* 스토리 설명 본문 텍스트 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	FText DescriptionText;

	/* 선택지 A/B/C 버튼 텍스트 및 연산 보상/패널티 배열 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	TArray<FCNF_EventChoice> Choices;

	/* 이벤트 배경 내러티브 일러스트 비동기 소프트 참조 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Asset")
	TSoftObjectPtr<UTexture2D> EventIllustration;
};
