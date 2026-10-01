// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Core/CNF_NodeTypes.h"
#include "Core/CNF_BattleManager.h"
#include "CNF_NodeManager.generated.h"

// ─── UI 연동 델리게이트 (BattleManager 의 Multicast 델리게이트 패턴과 동일) ──────────

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStageMapReady, TArray<FCNF_MapRow>, Map);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAwaitingMapSelection);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStageCleared, int32, ClearedStageIndex, bool, bIsFinalStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRewardReady, FCNF_BattleReward, Reward);

/**
 * 던전 진행(스테이지/층/노드)을 관리하는 매니저.
 *
 * 총 StageCount(10) 개 스테이지 * FloorsPerStage(10) 개 층 구조.
 * 스테이지 시작(1층 진입) 시 전체 층의 노드 배치(지도, StageMap)를 한 번에 생성한다:
 * - 1층(행 0): 무조건 Combat 1개 노드 (선택 없이 자동 진행)
 * - 2~8층: 행마다 Min~MaxNodesPerMiddleRow개(랜덤) 분기 노드 (Combat/Event/Campfire/Shop 가중치 랜덤)
 * - 9층: 모닥불/상점/전투 3개 노드로 고정 (보스 직전 정비 갈림길)
 * - 10층(마지막 행): 무조건 Boss 1개 노드
 * 각 행의 노드는 다음 행의 1개 이상의 노드와 선(경로)으로 연결되며, 플레이어는 현재 위치한
 * 노드와 연결된 다음 행의 노드 중 하나만 골라 이동할 수 있다(지도 형태 UI, WBP_NodeSelectUI).
 *
 * 스테이지(10층)를 모두 클리어하면 "다음 스테이지 진행" 또는 "진행상황 저장 후 Hall 복귀" 중 선택.
 * 전투 개시/스폰, 보상 생성, 이벤트룸 진행은 GameMode 에 위임하고, 이 클래스는 순수하게
 * 진행 상태(층수/지도/현재 위치)만 관리한다.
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

	/* 2~8층(분기 구간) 각 행에 배치할 노드(선택지) 수의 최솟값. 행마다 이 값과
	   MaxNodesPerMiddleRow 사이에서 랜덤하게 정해진다(고정 개수가 아님). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Node")
	int32 MinNodesPerMiddleRow = 2;

	/* 2~8층(분기 구간) 각 행에 배치할 노드(선택지) 수의 최댓값. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Node")
	int32 MaxNodesPerMiddleRow = 4;

	/* 분기 구간(2~8층) 노드 수를 MinNodesPerMiddleRow~MaxNodesPerMiddleRow 사이에서 그냥 균등
	   랜덤으로 뽑는 대신, 시작 지점(2층)에 가까우면 Min에, 보스 직전(8층)에 가까우면 Max에
	   가까워지도록 진행도에 따라 보간한 값 주변에서 뽑는다. 이 값은 그 보간값 주변에 줄 무작위
	   변동폭(±N개)이다 - 0이면 매 스테이지 층별 노드 수가 완전히 고정된다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Node", meta = (ClampMin = "0"))
	int32 NodeCountRandomJitter = 1;

	/* 현재 스테이지 (1~StageCount). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Node")
	int32 StageIndex = 1;

	/* 현재 스테이지 내 층수 (1~FloorsPerStage). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Node")
	int32 FloorInStage = 1;

	/* 이번 스테이지에서 상점이 최소 1회 등장했는지 여부 (피티 계산용). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Node")
	bool bShopAppearedInStage = false;

	/* 이번 스테이지 전체 노드맵. 행 0 = 1층 ... 행 FloorsPerStage-1 = 마지막(보스) 층.
	   1층 진입 시(스테이지 시작) 1회 생성되어 스테이지 클리어까지 유지된다. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Node")
	TArray<FCNF_MapRow> StageMap;

	/* 현재 위치한 노드의 열 인덱스 (StageMap[FloorInStage-1] 기준). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Node")
	int32 CurrentMapColumn = 0;

	/* Reward 노드에서 생성된, 현재 UI에 표시 중인 보상. 확정 전까지 유지. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Node")
	FCNF_BattleReward PendingRoomReward;

	/** 싱글톤 스타일 캐시된 인스턴스 획득 (GetActorOfClass 대체) */
	static ACNF_NodeManager* Get(const UObject* WorldContextObject);

	// ─── UMG UI 델리게이트 ──────────────

	/* 스테이지 시작(1층 진입) 시 전체 지도가 새로 생성될 때마다 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "Node|Delegates")
	FOnStageMapReady OnStageMapReady;

	/* 현재 노드가 끝나 다음 노드를 골라야 할 때(또는 지도/현재 위치가 갱신될 때마다) 브로드캐스트.
	   UI는 이 신호를 받으면 StageMap/FloorInStage/CurrentMapColumn을 다시 읽어 선택 가능한
	   노드를 하이라이트하면 된다. */
	UPROPERTY(BlueprintAssignable, Category = "Node|Delegates")
	FOnAwaitingMapSelection OnAwaitingMapSelection;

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

	/* 지도 위에서 현재 노드와 연결된 다음 행의 노드(NextColumnIndex)를 선택해 이동을 확정.
	   PlayerController::Server_SelectDungeonNode 에서 호출. */
	UFUNCTION(BlueprintCallable, Category = "Node")
	void SelectMapNode(int32 NextColumnIndex);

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

	/* 휴식터(Campfire) 노드에서 1회 행동(휴식/제련)을 아직 수행하지 않았는지 여부. RPC 검증용. */
	UFUNCTION(BlueprintPure, Category = "Node")
	bool IsAwaitingCampfireAction() const { return !bCampfireActionConsumed; }

	void ConsumeCampfireAction() { bCampfireActionConsumed = true; }

	/* CardID 가 현재 제시된 보상 카드 후보 중 하나이거나 NAME_None(스킵)인지. RPC 검증용. */
	UFUNCTION(BlueprintPure, Category = "Node")
	bool IsValidRewardCard(FName CardID) const { return CardID.IsNone() || PendingRoomReward.CardDraftOptions.Contains(CardID); }

	/* 지금 다음 노드를 선택할 수 있는 상태인지. RPC 검증용. */
	UFUNCTION(BlueprintPure, Category = "Node")
	bool IsAwaitingMapSelection() const { return bAwaitingMapSelection; }

	/* NextColumnIndex 가 현재 노드와 연결되어 지금 선택 가능한 다음 행의 노드인지. RPC 검증용. */
	UFUNCTION(BlueprintPure, Category = "Node")
	bool IsValidMapSelection(int32 NextColumnIndex) const;

	/* StageMap에서 RowIndex 행의 노드를 찾는다(없으면 nullptr). Blueprint/UI에서 지도를 그릴 때 사용. */
	UFUNCTION(BlueprintPure, Category = "Node")
	bool FindMapNode(int32 RowIndex, int32 ColumnIndex, FCNF_MapNode& OutNode) const;

	// ─── NetMulticast RPC (클라이언트 UI 동기화) ──────────────────────────

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnStageMapReady(const TArray<FCNF_MapRow>& InMap);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnAwaitingMapSelection();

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
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	/* FloorInStage 로 진입한다. 1층이면 GenerateStageMap()으로 이번 스테이지 전체 지도를 새로
	   생성한 뒤 그 행의 노드를 확정하고, 그 외 층이면 이미 생성된 StageMap에서 CurrentMapColumn
	   위치의 노드를 확정한다(생성 없음). 두 경우 모두 마지막엔 ResolveNode로 실제 콘텐츠를 시작한다. */
	void EnterFloor(int32 InFloorInStage);

	/* 스테이지 시작 시 전체 노드맵(StageMap)을 생성한다.
	   행 0(1층)=Combat 1개, 행 FloorsPerStage-1(마지막 층)=Boss 1개,
	   행 FloorsPerStage-2(9층)=모닥불/상점/전투 3개 고정, 그 사이 행들은 Min~MaxNodesPerMiddleRow개의
	   가중치 랜덤 분기 노드. 각 행은 다음 행과 최소 1개 이상 연결되도록 경로를 생성한다. */
	TArray<FCNF_MapRow> GenerateStageMap();

	/* 인접한 두 행 사이의 연결(경로)을 생성한다. FromRow의 각 노드가 ToNodeCount개 중 1~2개와
	   연결되도록 하고, ToRow에 연결이 하나도 없는 노드가 생기지 않도록 보정한다. */
	static void ConnectRows(FCNF_MapRow& FromRow, int32 ToNodeCount);

	/* 2~8층 분기 노드 하나의 타입을 가중치 랜덤으로 고른다 (Combat/Event/Campfire/Shop). */
	ECNF_NodeType PickWeightedMiddleNodeType() const;

	/* 현재 노드 처리가 끝났을 때 호출. 마지막 층(보스)이었으면 스테이지 클리어로, 아니면
	   플레이어가 지도에서 다음 노드를 고르도록 대기 상태로 전환한다. */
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

	/* 지도에서 다음 노드를 고르는 중인지 (현재 노드 완료 ~ SelectMapNode 확정 전까지). */
	bool bAwaitingMapSelection = false;

	/* 현재 휴식터 노드에서 휴식 또는 제련 행동을 이미 소모했는지 여부. */
	bool bCampfireActionConsumed = false;
};
