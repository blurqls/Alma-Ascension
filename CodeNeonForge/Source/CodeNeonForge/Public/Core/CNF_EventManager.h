// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Data/CNF_EventDataRow.h"
#include "CNF_EventManager.generated.h"

class UDataTable;
class UCNF_EventRoomUI;
class UCNF_CardRemovalModal;
class UCNF_CardEnchantmentModal;
class UCNF_CardRewardDraft;
class UCNF_CombatRewardScreen;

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

	// Viewport Z-Order Constants
	static constexpr int32 ZOrder_EventRoomUI = 10;
	static constexpr int32 ZOrder_EventModal = 100;
	static constexpr int32 ZOrder_EventCardDraft = 101;

	UPROPERTY(EditDefaultsOnly, Category = "Event")
	TObjectPtr<UDataTable> EventDataTable;

	UPROPERTY(EditDefaultsOnly, Category = "Event")
	TSubclassOf<UCNF_EventRoomUI> EventRoomWidgetClass;

	/* 카드 직접 제거 모달 위젯 클래스 (WBP_CardRemovalModal) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|UI")
	TSubclassOf<UCNF_CardRemovalModal> CardRemovalModalClass;

	/* 카드 마법 부여 모달 위젯 클래스 (WBP_CardEnchantmentModal) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|UI")
	TSubclassOf<UCNF_CardEnchantmentModal> CardEnchantmentModalClass;

	/* 카드 획득 드래프트 모달 위젯 클래스 (WBP_CardRewardDraft) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|UI")
	TSubclassOf<UCNF_CardRewardDraft> CardRewardDraftClass;

	/* 통합 보상 화면 위젯 클래스 (WBP_CombatRewardScreen) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|UI")
	TSubclassOf<UCNF_CombatRewardScreen> CombatRewardScreenClass;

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

	/* 현재 진행 중인 이벤트의 행 키. 언어 전환 시 DataTable 에서 번역된 행을 다시 조회해 재구성하는 데 사용. */
	UPROPERTY()
	FName CurrentEventID;

	UPROPERTY()
	TObjectPtr<class UCNF_CombatRewardScreen> ActiveRewardScreen;

	UPROPERTY(BlueprintAssignable, Category = "Event|Delegates")
	FOnEventFinished OnEventFinished;

	UFUNCTION(BlueprintCallable, Category = "Event")
	void StartEvent(FName EventID);

	UFUNCTION(BlueprintCallable, Category = "Event")
	void EndEvent();

	/* 이벤트 전투(Choice.TriggerBattleID) 승리 시 지급할 인챈트가 대기 중인지 여부.
	 * GameMode::HandleBattleFinished 가 PresentRoomReward 호출 전에 확인한다. */
	bool HasPendingBattleEnchantment() const { return PendingBattleEnchantment != ECNF_CardEnchantment::None; }

	/* 대기 중인 전투 승리 인챈트를 카드 선택 모달로 지급 시작. 모달에서 카드 선택이 끝나면
	 * OnComplete를 실행해 호출측(GameMode)이 이어서 기본 전투 보상 화면을 띄우게 한다. */
	void GrantPendingBattleEnchantment(FSimpleDelegate OnComplete);

	/* 이벤트 전투 패배 등, 인챈트를 지급하지 않고 대기 상태만 정리해야 할 때 호출. */
	void ClearPendingBattleEnchantment() { PendingBattleEnchantment = ECNF_CardEnchantment::None; }

private:
	bool bChoiceHandled = false;

	/* 이벤트 도중 플레이어가 체력 소모 또는 페널티로 사망했는지 여부 */
	bool bEventPlayerDied = false;

	/* 선택지별 실패 누적 횟수 (CurrentEventRow.Choices와 1:1 대응, StartEvent 시 전부 0으로 리셋).
	 * 회귀 후 다른 선택지를 골랐다가 다시 이 선택지로 돌아와도 이전 실패 횟수가 유지되어
	 * RetrySuccessChancePenalty/RetryPenaltyMultiplier 가중치가 계속 나빠진다. */
	TArray<int32> ChoiceRetryAttemptCounts;

	UPROPERTY(BlueprintReadOnly, Category = "Event", meta = (AllowPrivateAccess = "true"))
	ECNF_CardEnchantment PendingEnchantmentToApply = ECNF_CardEnchantment::None;

	/* Choice.TriggerBattleID + bPlayerChoosesCardEnchantment 조합인 선택지에서, 전투를 시작하기 직전에
	 * 캡처해두는 "승리 시 지급할 인챈트". CurrentEventRow는 StartChoiceBattle에서 즉시 초기화되므로
	 * 전투 종료 후(GameMode::HandleBattleFinished)에도 참조할 수 있도록 별도 멤버로 들고 있는다. */
	ECNF_CardEnchantment PendingBattleEnchantment = ECNF_CardEnchantment::None;

	/* GrantPendingBattleEnchantment로 시작된 인챈트 지급이 끝났을 때 호출할 콜백(기본 보상 화면 표시 재개용). */
	FSimpleDelegate PendingBattleEnchantCompleteCallback;

	/* HandleEventCardEnchanted가 "이벤트 선택지 직접 인챈트" 경로와
	 * "이벤트 전투 승리 후 인챈트" 경로 중 무엇에서 왔는지 구분하기 위한 플래그. */
	bool bResolvingPostBattleEnchant = false;

	/* 카드 인챈트 대상 선택 모달(WBP_CardEnchantmentModal) 스폰 공통 로직.
	 * ResolveChoice(즉시 지급)와 GrantPendingBattleEnchantment(전투 승리 후 지급) 양쪽에서 재사용. */
	bool SpawnCardEnchantmentModal(ECNF_CardEnchantment EnchantmentToApply);

	/* Choice.EnchantmentPool 중 하나를 무작위로 골라 반환한다(비어있으면 None). */
	static ECNF_CardEnchantment ResolveEnchantmentChoice(const FCNF_EventChoice& Choice);

	UFUNCTION()
	void HandleEventCardEnchanted(int32 SelectedDeckIndex, FName SelectedCardID, ECNF_CardEnchantment Enchantment);

	UFUNCTION()
	void HandleChoiceSelected(int32 ChoiceIndex);

	UFUNCTION()
	void HandleEventResultConfirmed();

	UFUNCTION()
	void HandleEventResultRetryRequested();

	/* 골드 부족으로 선택 가능한 선택지가 없어 뜬 "떠나기" 버튼 클릭 시 - 보상/페널티 없이 이벤트 종료 */
	UFUNCTION()
	void HandleEventLeaveRequested();

	/* 언어 전환 시: 선택지 화면이 떠있으면 번역된 이벤트 행을 다시 조회해 즉시 재구성한다.
	 * (결과 화면 표시 중이면 확인 전까지 건드리지 않는다) */
	UFUNCTION()
	void HandleLanguageChanged(const FString& NewCulture);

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
