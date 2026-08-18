// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Core/CNF_NodeTypes.h"
#include "Core/CNF_BattleManager.h"
#include "CNF_NodeManager.generated.h"

// ─── UI 연동 델리게이트 (BattleManager 의 Multicast 델리게이트 패턴과 동일) ──────────

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNodeOptionsReady, TArray<FCNF_NodeOption>, Options);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStageCleared, int32, ClearedStageIndex, bool, bIsFinalStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRewardReady, FCNF_BattleReward, Reward);

/**
 * 던전 진행(스테이지/층/노드)을 관리하는 매니저.
 *
 * 총 StageCount(10) 개 스테이지 * FloorsPerStage(10) 개 층 구조.
 * - 1층: 무조건 Combat
 * - 2~9층: 진입 시 Combat/Reward/Event 중 랜덤 3택 제시, 플레이어가 하나 선택
 * - 10층: 무조건 Boss
 *
 * 스테이지(10층)를 모두 클리어하면 "다음 스테이지 진행" 또는 "진행상황 저장 후 Hall 복귀" 중 선택.
 * 전투 개시/스폰, 보상 생성, 이벤트룸 진행은 GameMode 에 위임하고, 이 클래스는 순수하게
 * 진행 상태(층수)와 선택지만 관리한다.
 */
UCLASS(Blueprintable)
class CODENEONFORGE_API ACNF_NodeManager : public AInfo
{
	GENERATED_BODY()

public:
	ACNF_NodeManager();

	/* 전체 스테이지 수. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Node")
	int32 StageCount = 10;

	/* 스테이지당 층 수. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Node")
	int32 FloorsPerStage = 10;

	/* 2~8층 선택지 가중치 — Combat. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Node")
	float CombatNodeChance = 0.50f;

	/* 2~8층 선택지 가중치 — Event(이벤트방). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Node")
	float EventNodeChance = 0.25f;

	/* 2~8층 선택지 가중치 — Campfire(모닥불/휴식터). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Node")
	float CampfireNodeChance = 0.15f;

	/* 2~8층 선택지 가중치 — Shop(상점). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Node")
	float ShopNodeChance = 0.10f;

	/* 현재 스테이지 (1~StageCount). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Node")
	int32 StageIndex = 1;

	/* 현재 스테이지 내 층수 (1~FloorsPerStage). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Node")
	int32 FloorInStage = 1;

	/* 이번 스테이지에서 상점이 최소 1회 등장했는지 여부 (피티 계산용). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Node")
	bool bShopAppearedInStage = false;

	/* 2~9층 진입 시 생성된 3개 선택지. 그 외 층에서는 비어있음. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Node")
	TArray<FCNF_NodeOption> CurrentNodeOptions;

	/* Reward 노드에서 생성된, 현재 UI에 표시 중인 보상. 확정 전까지 유지. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Node")
	FCNF_BattleReward PendingRoomReward;

	// ─── UMG UI 델리게이트 ──────────────

	UPROPERTY(BlueprintAssignable, Category = "Node|Delegates")
	FOnNodeOptionsReady OnNodeOptionsReady;

	UPROPERTY(BlueprintAssignable, Category = "Node|Delegates")
	FOnStageCleared OnStageCleared;

	/* Reward 노드 확정 시 보상 데이터와 함께 브로드캐스트. 빈(GoldReward=0, CardDraftOptions 비어있음) 상태로도
	   브로드캐스트되는데, 이는 "보상 UI 닫기" 신호로 사용하면 된다. */
	UPROPERTY(BlueprintAssignable, Category = "Node|Delegates")
	FOnRewardReady OnRewardReady;

	// ─── 진행 제어 ───────────────────────────────────────────────────────────

	/* 절대 층수(1 ~ StageCount*FloorsPerStage) 로부터 Stage/FloorInStage 를 역산해 진행을 시작. GameMode::BeginPlay 에서 호출. */
	UFUNCTION(BlueprintCallable, Category = "Node")
	void InitializeRun(int32 InAbsoluteFloor);

	/* 선택지 중 하나를 골라 노드를 확정. PlayerController::Server_SelectDungeonNode 에서 호출. */
	UFUNCTION(BlueprintCallable, Category = "Node")
	void SelectNodeByOption(int32 OptionIndex);

	/* 현재 노드(Combat/Boss 승리, Event 종료)가 끝났음을 알린다. GameMode 에서 호출. */
	UFUNCTION(BlueprintCallable, Category = "Node")
	void NotifyNodeResolved();

	/* Reward 노드에서 제시된 카드 중 ChosenCardID 를 선택해(카드를 덱에 추가하는 것은 UI(CardRewardDraft)가
	   자체적으로 처리) 골드/포션 지급과 층 진행을 확정한다. NAME_None 이면 카드 없이(스킵) 확정.
	   PlayerController::Server_ConfirmRoomReward 에서 호출. */
	UFUNCTION(BlueprintCallable, Category = "Node")
	void ConfirmRoomReward(FName ChosenCardID);

	/* 외부(전투 승리 등)에서 보상 데이터를 제시하고 보상 선택 대기 상태로 전환 */
	UFUNCTION(BlueprintCallable, Category = "Node")
	void PresentRoomReward(const FCNF_BattleReward& InReward);

	/* 스테이지 클리어 후 "다음 스테이지 진행" 선택. PlayerController RPC 에서 호출. */
	UFUNCTION(BlueprintCallable, Category = "Node")
	void ChooseContinueNextStage();

	/* 스테이지 클리어 후 "진행 저장 + Hall 복귀" 선택. PlayerController RPC 에서 호출. */
	UFUNCTION(BlueprintCallable, Category = "Node")
	void ChooseSaveAndReturnToHall();

	/* 현재 절대 층수 (1 ~ StageCount*FloorsPerStage). */
	UFUNCTION(BlueprintPure, Category = "Node")
	int32 GetAbsoluteFloor() const { return (StageIndex - 1) * FloorsPerStage + FloorInStage; }

	/* 스테이지 클리어 후 "다음 스테이지 진행 / 저장 후 Hall 복귀" 선택을 기다리는 중인지. RPC 검증용. */
	UFUNCTION(BlueprintPure, Category = "Node")
	bool IsAwaitingStageClearChoice() const { return bAwaitingStageClearChoice; }

	/* 보상방에서 카드 선택을 기다리는 중인지. RPC 검증용. */
	UFUNCTION(BlueprintPure, Category = "Node")
	bool IsAwaitingRewardChoice() const { return bAwaitingRewardChoice; }

	/* CardID 가 현재 제시된 보상 카드 후보 중 하나이거나 NAME_None(스킵)인지. RPC 검증용. */
	UFUNCTION(BlueprintPure, Category = "Node")
	bool IsValidRewardCard(FName CardID) const { return CardID.IsNone() || PendingRoomReward.CardDraftOptions.Contains(CardID); }

	/* OptionIndex 가 현재 제시된 선택지 중 하나인지. RPC 검증용. */
	UFUNCTION(BlueprintPure, Category = "Node")
	bool IsValidNodeOption(int32 OptionIndex) const;

	// ─── NetMulticast RPC (클라이언트 UI 동기화) ──────────────────────────

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnNodeOptionsReady(const TArray<FCNF_NodeOption>& InOptions);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnStageCleared(int32 InClearedStageIndex, bool bInIsFinalStage);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnRewardReady(const FCNF_BattleReward& InReward);

	/* 확정된 노드 타입을 실제로 실행한다 (Combat/Boss → GameMode 전투 개시, Reward → 스텁 처리). */
	UFUNCTION(BlueprintCallable, Category = "Node")
	void ResolveNode(ECNF_NodeType NodeType);

	/* 스테이지(10층 전부) 클리어 처리. StageIndex 가 마지막 스테이지면 전체 런 클리어로 분기. */
	UFUNCTION(BlueprintCallable, Category = "Node")
	void HandleStageCleared();

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	/* FloorInStage 로 진입 시 노드 타입을 확정(1층/10층) 하거나 3택을 생성해 제시한다. */
	void AdvanceToFloor(int32 InFloorInStage);

	/* 2~8층용 3개 선택지 랜덤 생성 및 9층 정비 갈림길 생성. 다양성과 상점 피티를 보장. */
	TArray<FCNF_NodeOption> GenerateNodeOptions();

	/* 현재 노드 처리가 끝났을 때 호출. 층을 증가시키고 다음 진행을 결정한다. */
	void OnNodeCompleted();

	/* 전체 스테이지 클리어(최종 보스 격파) 처리: 덱 프리셋 저장 + 세션 리셋 + Hall 복귀. */
	void HandleFullRunCleared();

	/* GameInstance::CurrentBabelFloor 에 현재 절대 층수를 동기화 (세이브/최고기록 연동용). */
	void SyncToGameInstance() const;

	class UCNF_GameInstance* GetCNFGameInstance() const;
	class ACNF_GameMode* GetCNFGameMode() const;

	/* 스테이지 클리어 후 다음 스테이지/Hall 복귀 선택을 기다리는 중인지. */
	bool bAwaitingStageClearChoice = false;

	/* 보상방에서 카드 선택을 기다리는 중인지. */
	bool bAwaitingRewardChoice = false;
};
