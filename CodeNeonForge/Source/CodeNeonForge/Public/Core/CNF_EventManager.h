// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Data/CNF_EventDataRow.h"
#include "CNF_EventManager.generated.h"

class UDataTable;
class UCNF_EventRoomUI;

/* 이벤트 선택 처리(보상/패널티 적용)까지 끝나고 방이 닫혔을 때. NodeManager 가 다음 층 진행을 위해 구독. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEventFinished);

/**
 * 미스테리 이벤트룸 진행 담당. EventDataTable에서 row를 읽어 EventRoomUI를 띄우고
 * 선택 결과를 받아 적용한다.
 */
UCLASS(Blueprintable)
class CODENEONFORGE_API ACNF_EventManager : public AInfo
{
	GENERATED_BODY()

public:
	ACNF_EventManager();

	UPROPERTY(EditDefaultsOnly, Category = "Event")
	TObjectPtr<UDataTable> EventDataTable;

	UPROPERTY(EditDefaultsOnly, Category = "Event")
	TSubclassOf<UCNF_EventRoomUI> EventRoomWidgetClass;

	/* 카드 직접 제거 모달 위젯 클래스 (WBP_CardRemovalModal) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|UI")
	TSubclassOf<UUserWidget> CardRemovalModalClass;

	/* 카드 마법 부여 모달 위젯 클래스 (WBP_CardEnchantmentModal) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|UI")
	TSubclassOf<UUserWidget> CardEnchantmentModalClass;

	/* 카드 획득 드래프트 모달 위젯 클래스 (WBP_CardRewardDraft) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|UI")
	TSubclassOf<UUserWidget> CardRewardDraftClass;

	/* 통합 보상 화면 위젯 클래스 (WBP_CombatRewardScreen) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|UI")
	TSubclassOf<class UCNF_CombatRewardScreen> CombatRewardScreenClass;

	/* 카드 데이터테이블 에셋 (DT_CardData) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|Data")
	TObjectPtr<UDataTable> CardDataTable;

	/* 유물 데이터테이블 에셋 (DT_RelicData). bRandomUnownedRelicReward 선택지의 랜덤 후보 풀 구성에 사용. */
	UPROPERTY(EditDefaultsOnly, Category = "Event|Data")
	TObjectPtr<UDataTable> RelicDataTable;

	/* 저주 유물 전용 데이터테이블 에셋 (DT_TimedRelicData). RewardTimedRelicID 지급 시 조회에 사용.
	 * 일반 RelicDataTable 과 분리되어 있어 상점/합성/도감 등에는 노출되지 않는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Event|Data")
	TObjectPtr<UDataTable> TimedRelicDataTable;

	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FCNF_EventDataRow CurrentEventRow;

	UPROPERTY(BlueprintReadOnly, Category = "Event")
	TObjectPtr<UCNF_EventRoomUI> ActiveEventWidget;

	UPROPERTY()
	TObjectPtr<class UCNF_CombatRewardScreen> ActiveRewardScreen;

	UPROPERTY(BlueprintAssignable, Category = "Event|Delegates")
	FOnEventFinished OnEventFinished;

	UFUNCTION(BlueprintCallable, Category = "Event")
	void StartEvent(FName EventID);

	UFUNCTION(BlueprintCallable, Category = "Event")
	void EndEvent();

private:
	bool bChoiceHandled = false;

	/* 선택지별 실패 누적 횟수 (CurrentEventRow.Choices와 1:1 대응, StartEvent 시 전부 0으로 리셋).
	 * 회귀 후 다른 선택지를 골랐다가 다시 이 선택지로 돌아와도 이전 실패 횟수가 유지되어
	 * RetrySuccessChancePenalty/RetryPenaltyMultiplier 가중치가 계속 나빠진다. */
	TArray<int32> ChoiceRetryAttemptCounts;

	UPROPERTY(BlueprintReadOnly, Category = "Event", meta = (AllowPrivateAccess = "true"))
	ECNF_CardEnchantment PendingEnchantmentToApply = ECNF_CardEnchantment::None;

	UFUNCTION()
	void HandleEventCardEnchantmentCompleted(FName SelectedCardID);

	UFUNCTION()
	void HandleEventCardEnchanted(FName SelectedCardID, ECNF_CardEnchantment Enchantment);

	UFUNCTION()
	void HandleChoiceSelected(int32 ChoiceIndex);

	UFUNCTION()
	void HandleEventResultConfirmed();

	UFUNCTION()
	void HandleEventResultRetryRequested();

	/* 골드 부족으로 선택 가능한 선택지가 없어 뜬 "떠나기" 버튼 클릭 시 - 보상/페널티 없이 이벤트 종료 */
	UFUNCTION()
	void HandleEventLeaveRequested();

	/* 선택지 실행 실제 로직 (최초 클릭과 재도전 모두 이 함수를 호출) */
	void ResolveChoice(int32 ChoiceIndex);

	/* Choice.TriggerBattleID가 지정된 경우 호출. 이벤트 UI만 닫고 OnEventFinished는 브로드캐스트하지
	 * 않는다 - 전투 승리 후 GameMode가 일반 Combat 노드와 동일하게 보상 화면 → NotifyNodeResolved 로
	 * 이어가므로, 이 이벤트 스크립트로는 돌아올 필요가 없다. */
	void StartChoiceBattle(FName BattleID);

	UFUNCTION()
	void HandleEventCardRemovalCompleted(FName RemovedCardID);

	UFUNCTION()
	void HandleEventCardRewardSelected(FName ChosenCardID);

	UFUNCTION()
	void HandleEventCardRewardSkipped();

	UFUNCTION()
	void HandleEventCardDraftRequested(const TArray<FName>& CardOptions);

	UFUNCTION()
	void HandleEventRewardProceeded();

	/* CardRemoveCount/RelicRemoveCount 적용 */
	void ApplyCardRemoval(int32 Count, bool bPlayerChooses) const;
	void ApplyRelicRemoval(int32 Count, bool bPlayerChooses) const;

	/* bRandomUnownedRelicReward 처리: DT_RelicData에서 미보유(& 레시피 전용 아님) 유물 중 하나를 무작위로 뽑는다.
	 * 후보가 없으면 NAME_None 반환. */
	FName PickRandomUnownedRelic();

	/* HealthDelta + PerFloorHealthDeltaIncrease * (CurrentBabelFloor - 1) 계산 */
	float ComputeFloorScaledHealthDelta(const FCNF_EventChoice& Choice) const;
};
