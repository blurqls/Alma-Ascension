// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Engine/DataTable.h"
#include "Data/CNF_RelicDataRow.h"
#include "CNF_BattleManager.generated.h"

class ACNF_CharacterBase;

// ─── 물약 타입 ────────────────────────────────────────────────────────────────

UENUM(BlueprintType)
enum class ECNFPotionType : uint8
{
	None		 UMETA(DisplayName = "None"),
	HealthPotion UMETA(DisplayName = "Health Potion"),
	ManaPotion	 UMETA(DisplayName = "Mana Potion"),
	PoisonPotion UMETA(DisplayName = "Poison Potion"),
	BombPotion	 UMETA(DisplayName = "Bomb Potion"),
};



// ─── 전투 보상 구조체 ─────────────────────────────────────────────────────────

USTRUCT(BlueprintType)
struct FCNF_BattleReward
{
	GENERATED_BODY()

	/* 골드 보상 (15~25 난수). */
	UPROPERTY(BlueprintReadOnly)
	int32 GoldReward = 0;

	/* 카드 드래프트 후보 3장 카드 ID. */
	UPROPERTY(BlueprintReadOnly)
	TArray<FName> CardDraftOptions;

	/* 물약 드롭 성공 여부. */
	UPROPERTY(BlueprintReadOnly)
	bool bHasPotionReward = false;

	/* 드롭된 물약 타입. bHasPotionReward == false 이면 None. */
	UPROPERTY(BlueprintReadOnly)
	ECNFPotionType PotionReward = ECNFPotionType::None;

	/* 드롭된 물약 DataTable RowName ID (PotionComponent 장착용) */
	UPROPERTY(BlueprintReadOnly)
	FName PotionIDReward = NAME_None;

	/* 엘리트/보스 전투 한정 유물 보상 포함 여부. */
	UPROPERTY(BlueprintReadOnly)
	bool bHasRelicReward = false;

	/* 드랍된 유물 정보. bHasRelicReward == false 이면 RelicID == NAME_None. */
	UPROPERTY(BlueprintReadOnly)
	FCNF_RelicItem RelicReward;
};

// ─── 전투 상태 머신 (FSM) ──────────────────────────────────────────────────

UENUM(BlueprintType)
enum class ECNF_BattleState : uint8
{
	None            UMETA(DisplayName = "None"),
	Initializing    UMETA(DisplayName = "Initializing"),
	PlayerTurn      UMETA(DisplayName = "Player Turn"),
	EnemyTurn       UMETA(DisplayName = "Enemy Turn"),
	Victory         UMETA(DisplayName = "Victory"),
	Defeat          UMETA(DisplayName = "Defeat"),
	Finished        UMETA(DisplayName = "Finished")
};

// ─── UI 연동 델리게이트 ──────────────────────────────────────────────────────

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTurnChanged,    bool, bIsPlayerTurn,   int32,            CurrentRound);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBattleFinished, bool, bIsPlayerVictory, FCNF_BattleReward, RewardData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBattleStateChanged, ECNF_BattleState, NewState);

UCLASS(Blueprintable)
class CODENEONFORGE_API ACNF_BattleManager : public AInfo
{
	GENERATED_BODY()

public:
	ACNF_BattleManager();

	/* ⚡ 활성 배틀 매니저 인스턴스 O(1) 고속 조회 (GetActorOfClass 전수 검색 제거) */
	UFUNCTION(BlueprintPure, Category = "Battle", meta = (WorldContext = "WorldContextObject"))
	static ACNF_BattleManager* Get(const UObject* WorldContextObject = nullptr);

	/* ⚡ 조우 종료/전투 전환 시 활성 인스턴스 캐시를 즉시 리셋 (Stale 포인터 방지) */
	static void ResetActiveInstance();

	// ─── 전투 상태 머신 (FSM) ─────────────────────────────────────────────────

	/* 단일 진실 공급원(Single Source of Truth) 전투 상태 */
	UPROPERTY(ReplicatedUsing = OnRep_BattleState, BlueprintReadOnly, Category = "Battle|FSM")
	ECNF_BattleState CurrentBattleState = ECNF_BattleState::None;

	UFUNCTION()
	void OnRep_BattleState();

	UFUNCTION(BlueprintCallable, Category = "Battle|FSM")
	void SetBattleState(ECNF_BattleState NewState);

	UFUNCTION(BlueprintPure, Category = "Battle|FSM")
	bool IsPlayerTurn() const { return CurrentBattleState == ECNF_BattleState::PlayerTurn; }

	UFUNCTION(BlueprintPure, Category = "Battle|FSM")
	bool IsBattleFinished() const { return CurrentBattleState == ECNF_BattleState::Victory || CurrentBattleState == ECNF_BattleState::Defeat || CurrentBattleState == ECNF_BattleState::Finished; }

	// ─── 하위 호환성 불리언 플래그 ────────────────────────────────────────────

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	bool bIsPlayerTurn = false;

	/* OnBattleFinished 중복 Broadcast 방지 플래그 */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	bool bBattleFinished = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	int32 CurrentRoundNumber = 0;

	/* 전투 참여자 전원 (플레이어 + 적) */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	TArray<TObjectPtr<ACNF_CharacterBase>> Combatants;

	/* TeamID == 0 기준으로 자동 분류 */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Battle")
	TObjectPtr<ACNF_CharacterBase> PlayerCharacter;

	/* Server_PlayCardAbility → GenericAttack ActivateAbility 간 대상 캐릭터 전달용. */
	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	TObjectPtr<ACNF_CharacterBase> PendingTargetCharacter;

	/* 이번 플레이어 턴에 시전된 카드 수. StartPlayerTurn 시 0 리셋. Chain Finisher 계산용. */
	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	int32 TurnCardsPlayedCount = 0;

	// ─── 보상 설정 ──────────────────

	/* 카드 드래프트 데이터 테이블. FCNF_CardDataRow 행 타입 사용. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Reward")
	TObjectPtr<UDataTable> CardDataTable;

	/* 유물 드랍 풀 데이터 테이블. FCNF_RelicDataRow 행 타입 사용. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Reward")
	TObjectPtr<UDataTable> RelicDataTable;

	/* 물약 드랍 풀 데이터 테이블. FCNF_PotionDataRow 행 타입 사용. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Reward")
	TObjectPtr<UDataTable> PotionDataTable;

	/* true 이면 엘리트/보스 전투 — 전투 승리 시 유물 1개 드랍. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|Reward")
	bool bIsEliteBattle = false;

	/* 현재 물약 드롭 확률(%). 기본 40. 드롭 성공 시 -10, 실패 시 +10. 범위 10~90. */
	UPROPERTY(BlueprintReadOnly, Category = "Battle|Reward")
	float CurrentPotionDropChance = 40.0f;

	// ─── 핵심 턴제 연산 ─────────────

	/* 전투 참여자 등록. TeamID == 0 이면 PlayerCharacter 로 자동 지정. 중복 무시. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void RegisterCombatant(ACNF_CharacterBase* NewCombatant);

	/* 전투 개시. CurrentRoundNumber = 1 초기화 후 StartPlayerTurn 연쇄. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void StartBattle();

	/* 플레이어 턴 시작. 마나 3 완충, 방어도 0 리셋, 5장 드로우. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void StartPlayerTurn();

	/* 플레이어 턴 종료. 손패 전량 버림 후 ExecuteEnemyIntents 전환. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void EndPlayerTurn();

	/* 생존 적 전원의 Intent 를 순서대로 수행. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void ExecuteEnemyIntents();

	/* 승패 판정. 결과에 따라 OnBattleFinished 발송. 전투 종료 시 true 반환. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	bool CheckWinCondition();

	/* 사망한 캐릭터의 사망 비주얼(FinishDeathVisual)이 아직 안 끝났을 때 호출한다. 그 사이 승패가 결정되면
	   결과 발표(Multicast_OnBattleFinished)를 이 캐릭터(들)의 OnDeathVisualFinished가 전부 올 때까지 늦춘다. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void RegisterPendingDeathVisual(ACNF_CharacterBase* Character);

	/* 전투 승리 보상 생성. Gold 난수, 카드 드래프트 3장, 동적 물약 드롭 판정(Pity System). */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	FCNF_BattleReward GenerateBattleReward();

	/* 생존한 적(TeamID!=0, Health>0) 중 체력이 가장 낮은 하나를 기본 타겟으로 반환.
	   적이 1마리뿐이면 자연스럽게 그 몹이 지정된다. 생존한 적이 없으면 nullptr.
	   카드 드롭 시 별도로 타겟을 지정하지 않은 경우의 자동 타겟팅에 사용. */
	UFUNCTION(BlueprintPure, Category = "Battle")
	ACNF_CharacterBase* GetDefaultEnemyTarget() const;

	// ─── NetMulticast RPC (클라이언트 UI 동기화) ──────────────────────────

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnTurnChanged(bool bInIsPlayerTurn, int32 InCurrentRound);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnBattleFinished(bool bInIsPlayerVictory, const FCNF_BattleReward& InRewardData);

	// ─── UMG UI 델리게이트 ──────────────

	UPROPERTY(BlueprintAssignable, Category = "Battle|Delegates")
	FOnTurnChanged OnTurnChanged;

	UPROPERTY(BlueprintAssignable, Category = "Battle|Delegates")
	FOnBattleFinished OnBattleFinished;

	UPROPERTY(BlueprintAssignable, Category = "Battle|Delegates")
	FOnBattleStateChanged OnBattleStateChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/* 적 턴 순차 진행 타이머 및 대기 큐 */
	FTimerHandle EnemyTurnTimerHandle;

	UPROPERTY()
	TArray<TWeakObjectPtr<ACNF_CharacterBase>> PendingEnemyActionQueue;

	UFUNCTION()
	void ProcessNextEnemyAction();

	UFUNCTION()
	void FinishEnemyTurnAndStartPlayerTurn();

	// ─── 승패 확정 후 결과 발표 지연 (사망 비주얼 완료 + 최소 대기시간 중 늦게 끝나는 쪽에 맞춤) ──────

	/* 결과 발표(Multicast_OnBattleFinished) 전 최소 대기시간(초). 사망 비주얼이 이보다 먼저 끝나도
	   최소 이만큼은 기다렸다가 결과창을 띄운다 - 몬스터 소멸 속도와 무관하게 결과창 타이밍은 이걸로 고정. */
	static constexpr float ResultScreenMinDelay = 2.0f;

	/* 사망 비주얼(FinishDeathVisual)이 아직 안 끝난 캐릭터 목록. 비어있으면 대기 중인 사망 연출 없음.
	   광역기로 여러 마리가 동시에 죽으면 여러 개가 동시에 들어갈 수 있다. */
	TArray<TWeakObjectPtr<ACNF_CharacterBase>> PendingDeathVisualCharacters;

	/* 위 대기가 제때(콘텐츠 누락 등으로) 안 끝났을 때 강제로 정리하기 위한 안전장치 타이머. */
	FTimerHandle PendingDeathVisualTimeoutHandle;

	/* ResultScreenMinDelay 경과 타이머. */
	FTimerHandle ResultScreenMinDelayTimerHandle;

	/* 승패는 결정됐지만 사망 비주얼 완료 또는 최소 대기시간을 기다리느라 아직 Multicast_OnBattleFinished를 안 쏜 상태. */
	bool bHasPendingBattleEnd = false;
	bool bResultScreenMinDelayElapsed = false;
	bool bPendingIsVictory = false;
	FCNF_BattleReward PendingBattleReward;

	/* 승패 확정 직후 호출. 대기 상태를 초기화하고 ResultScreenMinDelay 타이머를 건다. */
	void BeginPendingBattleEnd();

	/* 등록된 캐릭터 중 하나의 OnDeathVisualFinished 도착 시 호출. 목록이 비면 마무리를 시도한다. */
	void OnDeathVisualObserved(TWeakObjectPtr<ACNF_CharacterBase> Character);

	/* 타임아웃 시 남은 등록을 전부 강제로 정리하고 마무리를 시도한다. */
	UFUNCTION()
	void OnPendingDeathVisualTimeout();

	/* ResultScreenMinDelay 경과 시 호출. 마무리를 시도한다. */
	UFUNCTION()
	void OnResultScreenMinDelayElapsed();

	/* 사망 비주얼 완료(목록이 빔) && 최소 대기시간 경과, 둘 다 만족하면 FinalizeBattleEnd()를 실행한다. */
	void TryFinalizePendingBattleEnd();

	/* bPendingIsVictory/PendingBattleReward로 실제 Multicast_OnBattleFinished를 발송한다. */
	void FinalizeBattleEnd();
};
