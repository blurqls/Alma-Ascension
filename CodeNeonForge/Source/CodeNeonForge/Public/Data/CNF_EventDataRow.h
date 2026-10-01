// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/CNF_CardDataRow.h"
#include "CNF_EventDataRow.generated.h"

class UTexture2D;

/**
 * 확률형 선택지 실패 시 결과 정의 (HP/골드 페널티, 결과 텍스트, 재도전 여부)
 */
USTRUCT(BlueprintType)
struct FCNF_EventFailureOutcome
{
	GENERATED_BODY()

	/* 실패 시 현재 체력 변동 수치 (보통 음수) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Failure")
	float HealthDelta = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Failure")
	float MaxHealthDelta = 0.f;

	/* 실패 시 골드 변동 수치 (보통 음수) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Failure")
	int32 GoldDelta = 0;

	/* 실패 시 유저에게 보여줄 결과 텍스트. 
	 * 카드 설명
	 * {hp} / {gold} (지불 코스트),
	 * {chance} (이벤트 성공확률 %), {nextchance} (재도전 시 확률 %) 
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Failure")
	FText ResultText;

	/* true: 실패해도 이벤트를 종료하지 않고 재도전 가능, false: 페널티만 적용하고 즉시 종료 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Failure")
	bool bAllowRetry = false;

	/* 재도전마다 성공 확률에서 추가로 차감할 값 (예: 0.1 = 재시도할 때마다 성공률 10%p 하락) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Failure", meta = (EditCondition = "bAllowRetry"))
	float RetrySuccessChancePenalty = 0.f;

	/* 재도전마다 실패 페널티(HealthDelta/GoldDelta)에 곱해지는 배수 (예: 1.5 = 재시도마다 페널티 1.5배 누적) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Failure", meta = (EditCondition = "bAllowRetry"))
	float RetryPenaltyMultiplier = 1.f;
};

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

	/* 선택지에 대한 설명	 
	 * {chance}(성공확률 %), {gold}, {hp}, {maxhp}, {cards} (제거 카드 수), {relics}(제거 유물 수),
	 * {failhp}, {failgold} (실패 시 페널티), {wager} (전재산 표시) 	 
	 */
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

	/* 0이 아니면 HealthDelta 대신 적용. 실제 적용값 = PerFloorHealthDeltaIncrease * (CurrentBabelFloor / 10 + 1).
	 * 예: "거대한 쥐덫"처럼 층마다 피해가 커지는 이벤트에서 음수로 설정 (0이면 층수와 무관하게 HealthDelta 고정). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	float PerFloorHealthDeltaIncrease = 0.f;

	float GetFloorScaledHealthDelta(int32 CurrentBabelFloor) const
	{
		if (PerFloorHealthDeltaIncrease == 0.f)
		{
			return HealthDelta;
		}
		return PerFloorHealthDeltaIncrease * (CurrentBabelFloor / 10 + 1);
	}

	bool HasRandomMaxHealthOutcome() const
	{
		return SuccessChance < 1.f && FailureOutcome.MaxHealthDelta != 0.f;
	}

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

	/* true: RewardRelicID 대신, 아직 보유하지 않은 유물(DT_RelicData, 레시피 전용 제외) 중 하나를 무작위로 지급.
	 * 후보가 하나도 없으면(모든 유물을 이미 보유) 유물 보상 없이 넘어간다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	bool bRandomUnownedRelicReward = false;

	/* 지급하는 저주 유물 ID (TimedRelicDataTable RowName, 없으면 None). 일반 RewardRelicID/bRandomUnownedRelicReward 와
	 * 별개로 처리되며, EventManager 가 통합 보상 화면을 거치지 않고 직접 지급한다(이벤트 전용). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	FName RewardTimedRelicID;

	/* 보유 유물 중 제거할 개수 (0이면 제거 없음) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	int32 RelicRemoveCount = 0;

	/* true: 플레이어가 직접 골라서 제거, false: 랜덤으로 제거 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	bool bPlayerChoosesRelicRemoval = true;

	/* ⭐️ true: 플레이어가 덱에서 카드를 1장 골라 마법 부여(인챈트) 적용.
	 * TriggerBattleID가 함께 지정된 경우, 즉시 적용이 아니라 "이 전투를 승리하면" 지급되는
	 * 보너스로 취급된다 (EventManager::PendingBattleEnchantment / GameMode::HandleBattleFinished 참고). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Enchantment")
	bool bPlayerChoosesCardEnchantment = false;

	/* ⭐️ 카드에 부여할 인챈트 후보 목록. 지급 시점에 이 중 하나를 무작위로 골라 적용한다.
	 * 단일 인챈트를 확정 지급하고 싶으면 항목을 하나만 등록하면 된다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Enchantment")
	TArray<ECNF_CardEnchantment> EnchantmentPool;

	/* ⭐️ 카드에 부여할 인챈트 GameplayTag (예: Enchantment.Venom, Enchantment.Engraved) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Enchantment")
	FGameplayTag EnchantmentTagToApply;

	/* 이 선택지의 성공 확률 (0.0~1.0). 기본값 1.0 = 항상 성공(기존 이벤트와 100% 호환) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Chance", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SuccessChance = 1.f;

	/* 성공 시 유저에게 보여줄 결과 텍스트 (비워두면 결과 화면 없이 바로 종료).
	 * ChoiceDescription과 동일한 PlaceHolder 적용
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Chance")
	FText SuccessResultText;

	/* 실패 시 결과 정의 (SuccessChance < 1.0일 때만 판정에 사용됨) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Chance")
	FCNF_EventFailureOutcome FailureOutcome;

	/* true: GoldDelta > 0 이어도 통합 보상 화면(WBP_CombatRewardScreen)을 띄우지 않고
	 * SuccessResultText 결과 텍스트로만 안내한다 (도박형 이벤트처럼 커스텀 문구를 쓰고 싶을 때). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Chance")
	bool bSkipRewardScreen = false;

	/* ⭐️지불 코스트가 고정 골드가 아니라 전재산인 경우 true */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Chance")
	bool bWagerAllGold = false;

	/* ⭐️ true: 
	 * 마스터덱에서 무작위 카드를 제거하고 같은 장수만큼 무작위 카드를 지급한다.
	 * 제거/지급 대상 모두 완전 무작위이며 플레이어가 고르지 않는다. 
	 * 결과 텍스트는 {gainedcards}(받은 카드 이름 목록),
	 * {exchanged} (실제 교환된 장수) 플레이스홀더를 지원한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Exchange")
	bool bIsCardExchange = false;

	/* 교환할 카드 장수의 최소값 (기본 1) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Exchange", meta = (EditCondition = "bIsCardExchange"))
	int32 ExchangeMinCount = 1;

	/* 교환할 카드 장수의 최대값 (기본 3) - 매번 Min~Max 사이에서 무작위로 결정 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Exchange", meta = (EditCondition = "bIsCardExchange"))
	int32 ExchangeMaxCount = 3;

	/* ⭐️ None이 아니면 이 선택지는 보상/페널티 연산을 전부 건너뛰고 지정된 BattleID로 실제 전투를 시작한다
	 * (예: "몬스터 게이트" 이벤트의 "몬스터와 전투한다" 선택지). 전투 승리 시 일반 Combat 노드와 동일하게
	 * 보상 화면을 거쳐 다음 노드로 진행하므로, 이벤트 선택 UI 자체(EventRoomUI)로는 돌아오지 않는다.
	 * 단, bPlayerChoosesCardEnchantment/EnchantmentPool이 같이 지정되어 있으면 전투 승리 직후
	 * (보상 화면이 뜨기 전) 카드 인챈트 선택 모달이 한 번 더 팝업되어 승리 보너스로 지급된다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event|Battle")
	FName TriggerBattleID = NAME_None;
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
