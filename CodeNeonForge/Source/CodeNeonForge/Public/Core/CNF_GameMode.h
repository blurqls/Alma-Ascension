// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_NodeManager.h"
#include "Core/CNF_NodeTypes.h"
#include "Core/CNF_EventManager.h"
#include "CNF_GameMode.generated.h"

class ACNF_CharacterBase;
class UDataTable;
class ACNF_BattleCamera;
class ACNF_MonsterSpawnPoint;
class ACNF_StageBackground;

UCLASS()
class CODENEONFORGE_API ACNF_GameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACNF_GameMode();

	/* 현재 월드에 스폰된 BattleManager 인스턴스. 전투 노드가 시작될 때마다 새로 스폰된다. */
	UPROPERTY(BlueprintReadOnly, Category = "Battle")
	TObjectPtr<ACNF_BattleManager> BattleManagerInstance;

	/* 스폰할 BattleManager 클래스. CardDataTable/RelicDataTable 등을 에디터에서 지정하려면
	   ACNF_BattleManager를 상속한 BP를 만들어 여기에 지정할 것 (기본값은 순수 C++ 클래스). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle")
	TSubclassOf<ACNF_BattleManager> BattleManagerClass = ACNF_BattleManager::StaticClass();

	/* 던전 진행(스테이지/층/노드 선택)을 관리하는 매니저. 던전 레벨 진입 시 1회 스폰. */
	UPROPERTY(BlueprintReadOnly, Category = "Node")
	TObjectPtr<ACNF_NodeManager> NodeManagerInstance;

	/* 스폰할 NodeManager 클래스. StageCount/FloorsPerStage 등을 에디터에서 조정하려면
	   ACNF_NodeManager를 상속한 BP를 만들어 여기에 지정할 것 (기본값은 순수 C++ 클래스). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Node")
	TSubclassOf<ACNF_NodeManager> NodeManagerClass = ACNF_NodeManager::StaticClass();

	/* 이벤트(미스테리 룸) 진행 매니저. 던전 레벨 진입 시 1회 스폰. */
	UPROPERTY(BlueprintReadOnly, Category = "Node")
	TObjectPtr<ACNF_EventManager> EventManagerInstance;

	/* 스폰할 EventManager 클래스. EventDataTable/EventRoomWidgetClass 를 지정하려면
	   ACNF_EventManager 를 상속한 BP를 만들어 여기에 지정할 것. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Node")
	TSubclassOf<ACNF_EventManager> EventManagerClass = ACNF_EventManager::StaticClass();

	/* Hall(스테이징 허브) 레벨 이름. 사망 시, 그리고 스테이지 클리어 후 저장 선택 시 복귀 대상. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Level")
	FName HallLevelName = TEXT("Hall");

	/* 선택된 노드 레벨 이름으로 전이. 페이드아웃 후 OpenLevel 호출. */
	UFUNCTION(BlueprintCallable, Category = "Level")
	void TransitionToLevel(FName LevelName);

	/* 플레이어 사망/패배 처리 (전투 패배 또는 이벤트 중 사망 시 세션 리셋 후 Hall 복귀) */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void HandlePlayerDefeat();

	/* NodeManager 가 Combat/Boss 노드를 확정했을 때 호출. BattleID를 결정하고 조우를 개시한다. */
	void StartCombatEncounter(ECNF_NodeType NodeType, int32 InStageIndex);

	/* EventManager 가 "전투 발생" 선택지를 확정했을 때 호출. ResolveBattleID를 거치지 않고
	   지정된 BattleID로 바로 조우를 개시한다. 승리 시 일반 Combat 노드와 동일하게
	   보상 화면 → NotifyNodeResolved 로 이어지므로 이벤트 스크립트로 돌아가지 않는다. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void StartSpecificBattleEncounter(FName BattleID, bool bInIsEliteBattle = false);

	/* NodeManager 가 Event 노드를 확정했을 때 호출. EventDataTable에서 무작위 이벤트를 골라 EventManager 로 시작시킨다. */
	void StartEventNode();

	/* NodeManager 가 Shop 노드를 확정했을 때 호출. WBP_ShopUI 를 생성해 화면에 띄운다. */
	void StartShopNode();

	/* NodeManager 가 Campfire 노드를 확정했을 때 호출. WBP_CampfireRestUI 를 생성해 화면에 띄운다. */
	void StartCampfireNode();

	/* NodeManager 가 Reward 노드를 확정했을 때 호출. 전투 없이 BattleManager::GenerateBattleReward() 로직을 재사용해 보상을 생성한다. */
	FCNF_BattleReward GenerateRoomReward();

	/* PendingBattleDataTable(StartBattleEncounterWithID가 세팅)에서 BattleID로 몹 구성(MonsterComposition)을
	   조회해 스폰 + BattleManager 에 등록한다. 실패 시 false. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	bool TryStartBattleEvent(FName BattleID);

	// ─── 상점 & 모닥불 위젯 클래스 ───────────────────────────────────────────────
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dungeon|UI")
	TSubclassOf<UUserWidget> ShopWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dungeon|UI")
	TSubclassOf<UUserWidget> CampfireWidgetClass;

	// ─── 전투 조우 데이터 ───────────────────────────────────────────────────────

	// TODO:: 실제 필드/던전 진입 트리거가 완전히 대체하기 전까지의 폴백용 BattleID.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	FName TestBattleID = TEXT("Battle_001");

	/* 몹 조우 구성 조회용 데이터 테이블 (FCNF_BattleDataRow). ResolveBattleID의 무작위 선정 대상 = 이 테이블뿐. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	TObjectPtr<UDataTable> BattleDataTable;

	/* 이벤트 선택지(TriggerBattleID) 전용 전투 데이터 테이블 (FCNF_BattleDataRow 재사용).
	   BattleDataTable 과 완전히 분리되어 ResolveBattleID(일반 Combat/Boss 노드 무작위 선정)의
	   대상이 되지 않는다 - 연속전투 같은 이벤트 전용 조우가 일반 노드로 새는 것을 구조적으로 방지. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	TObjectPtr<UDataTable> EventBattleDataTable;

	/* 몹 개별 데이터 조회용 데이터 테이블 (FCNF_MonsterDataRow). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	TObjectPtr<UDataTable> MonsterDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	TSubclassOf<ACNF_CharacterBase> DefaultMonsterClass;




	/* 전투 시작 시 동시에 노출되는 몹 최대 마릿수. 초과분은 PendingMonsterQueue 로 대기. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	int32 MaxVisibleMonsters = 3;

	/* MonsterComposition 중 MaxVisibleMonsters 를 초과하는 몹의 대기열(FIFO). 필드 몹이 죽으면 그 자리에 하나씩 스폰된다. */
	UPROPERTY(BlueprintReadOnly, Category = "Battle|Encounter")
	TArray<FName> PendingMonsterQueue;

	/* 대기 중인 증원 몹이 남아있는지. BattleManager::CheckWinCondition 이 조기 승리 판정을 막는 데 사용. */
	UFUNCTION(BlueprintPure, Category = "Battle|Encounter")
	bool HasPendingMonsters() const { return !PendingMonsterQueue.IsEmpty(); }

	/* 몹 사망으로 빈 슬롯(SlotIndex)에 대기열 맨 앞 몹을 스폰한다. 대기열이 비어있으면 아무 일도 안 함.
	   SlotIndex가 유효하지 않거나 이미 차 있으면 비어 있는 첫 슬롯을 쓴다. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Encounter")
	void TryRefillFromQueue(int32 SlotIndex);

	/* 예약된 증원 리필 타이머가 하나라도 진행 중인지 */
	bool HasActiveRefillTimer() const;

	TArray<FTimerHandle> PendingMonsterRefillTimerHandles;

	/* 몹 사망 후 일정 시간 뒤 증원 대기열에서 스폰하도록 예약한다. */
	UFUNCTION(BlueprintCallable, Category = "Battle|Encounter")
	void ScheduleRefillFromQueue(ACNF_CharacterBase* DeadMonster, float DelaySeconds);

	/* 대기 중인 증원 타이머를 취소한다 (즉시 강제 리필이나 전투 종료 시 호출). */
	UFUNCTION(BlueprintCallable, Category = "Battle|Encounter")
	void CancelPendingRefill();

	// ─── 몹 스폰 배치 ───────────────────────────────────────────────────────────
	// 레벨에 ACNF_MonsterSpawnPoint(이 태그를 단)를 "딱 하나만" 배치해두면, 그 액터의 위치를
	// 원점/정면 방향을 기준 축으로 삼아(예전엔 이 역할을 플레이어 캐릭터가 했음) 몹이 여럿일 때
	// 그 축을 따라 MonsterSpawnDistance/MonsterSpawnSpacing 간격으로 한 줄로 늘어선다. 몹 마릿수와
	// 무관하게 액터는 1개만 있으면 되고, 늘어나는 건 순전히 계산으로 처리된다. 스폰 포인트를 아예
	// 두지 않으면 예전 방식대로 플레이어 정면 방향 축 위에 늘어서는 계산으로 폴백한다.

	/* 몬스터 스폰 기준점으로 쓸 ACNF_MonsterSpawnPoint를 찾기 위한 Actor Tag. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	FName MonsterSpawnPointTag = TEXT("MonsterSpawnPoint");

	/* 기준점(스폰 포인트 또는 플레이어)과 가장 앞(가까운) 몹 사이의 거리. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	float MonsterSpawnDistance = 450.0f;

	/* 몹이 여럿일 때, 앞 몹과 다음 몹 사이에 기준 축 방향으로 추가되는 거리(깊이 방향 간격). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	float MonsterSpawnSpacing = 280.0f;

	/* 몬스터 스프라이트 시트 한 프레임의 월드 폭(SpriteScale 1 기준, 모든 시트 동일 전제).
	   SpriteScale로 커지거나 작아진 반폭만큼 스폰 거리를 보정해 몹 사이 간격을 스케일과 무관하게 유지한다. 0이면 보정 안 함. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter", meta = (ClampMin = "0.0"))
	float MonsterSpriteSheetWidth = 0.0f;

	/* 스폰 포인트를 두지 않아 플레이어 기준으로 폴백할 때만 사용되는 고정 높이(Z).
	   스폰 포인트를 두면 그 액터 자신의 높이(Z)가 그대로 쓰인다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	float MonsterSpawnHeight = 200.0f;

	// ─── 스테이지 배경 ───────────────────────────────────────────────────────────
	// 레벨에 ACNF_StageBackground(이 태그를 단)를 딱 하나만 배치해두면, 스테이지가 바뀔 때마다
	// (매 전투 시작 시점에) 그 스테이지의 층 테마(ECNF_TowerTheme)에 맞는 배경으로 자동 전환된다.
	// 안 두면 그냥 아무 일도 일어나지 않는다(경고 로그만 남고, 레벨에 원래 있던 배경이 그대로 유지).

	/* 스테이지 배경으로 쓸 ACNF_StageBackground를 찾기 위한 Actor Tag. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Background")
	FName StageBackgroundTag = TEXT("StageBackground");

	// ─── 전투 카메라 ─────────────────────────────────────────────────────────────
	// 레벨에 ACNF_BattleCamera(이 태그를 단)를 "딱 하나만" 배치해 그대로 쓴다. 위치/회전/줌과
	// 흔들림(셰이크) 파라미터는 그 카메라 액터 자신이 들고 있으며(ACNF_BattleCamera 참고),
	// GameMode는 태그로 찾아서 셰이크 재생을 요청만 한다 - 몬스터 스폰 포인트/스테이지 배경과
	// 동일한 패턴. 뷰 타겟은 던전 진입 시(FindBattleCameraActorInLevel) 이 카메라로 한 번 맞춘
	// 뒤 계속 고정되며, 전투가 끝나도 캐릭터로 되돌아가지 않는다 - ACNF_CharacterBase에는 카메라
	// 컴포넌트가 없어서 캐릭터로 돌아가면 엔진 기본 폴백 시점이 그대로 노출되기 때문.

	/* 전투 카메라로 쓸 ACNF_BattleCamera를 찾기 위한 Actor Tag. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Camera")
	FName BattleCameraTag = TEXT("BattleCamera");

	/* 전투 카메라 전환 시 화면이 검게 덮이는(Fade Out) 데 걸리는 시간(초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Camera")
	float BattleCameraFadeOutTime = 0.3f;

	/* 카메라가 전환된 뒤(화면이 가려진 상태에서) 검은 화면이 걷히는(Fade In) 데 걸리는 시간(초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Camera")
	float BattleCameraFadeInTime = 0.3f;

	/* 피격/타격 시 카메라를 흔든다(진폭/지속시간은 ACNF_BattleCamera 쪽 설정을 따름).
	   IntensityScale로 진폭을 조절한다(예: 완전 방어 시 약하게, 실제 피격 시 강하게). */
	UFUNCTION(BlueprintCallable, Category = "Battle|Camera")
	void PlayBattleCameraShake(float IntensityScale = 1.0f);

	/* 레벨에서 찾아 캐싱해둔 전투 카메라 참조. UI 쪽(예: UCNF_DungeonWidget)이 화면 레터박스
	   범위를 이 카메라와 맞추기 위해 MaxAspectRatio를 읽어가는 데 사용한다. */
	UFUNCTION(BlueprintPure, Category = "Battle|Camera")
	ACNF_BattleCamera* GetBattleCameraActor() const { return BattleCameraActor; }

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBattleFinished(bool bIsPlayerVictory, FCNF_BattleReward RewardData);

	/* HandleBattleFinished의 승리 처리 후반부(NodeManager::PresentRoomReward 호출).
	 * 이벤트 전투 승리 보너스 인챈트가 대기 중이면 그 카드 선택 모달이 끝난 뒤 콜백으로 호출된다. */
	void PresentBattleVictoryReward(FCNF_BattleReward RewardData);

	/* EventManagerInstance::OnEventFinished 구독 콜백. 이벤트방 종료를 NodeManager 에 전달한다. */
	UFUNCTION()
	void HandleEventFinished();

	UFUNCTION()
	void HandleShopFinished();

	UFUNCTION()
	void HandleCampfireFinished();

	/* 전투 종료 중복 처리 방지 플래그. 새 전투 개시(StartCombatEncounter) 시 리셋됨. */
	bool bBattleFinishedHandled = false;

	/* Combat/Boss 노드 확정 후, 캐릭터 BeginPlay(덱 주입 등) 완료를 기다리기 위한 지연 타이머. */
	FTimerHandle CombatStartTimerHandle;

	/* StartCombatEncounter 에서 결정되어 타이머 콜백(RegisterCombatantsAndStartBattle)까지 전달되는 BattleID. */
	FName PendingBattleID;

	/* NodeType/StageIndex 로부터 이번 조우에 사용할 BattleID를 결정한다. */
	FName ResolveBattleID(ECNF_NodeType NodeType, int32 InStageIndex) const;

	/* StartCombatEncounter/StartSpecificBattleEncounter 공용 몸체. BattleID가 이미 정해진 상태에서
	   BattleManager 스폰 + 이전 조우 정리 + 전투 개시 타이머 예약까지 수행한다.
	   SourceBattleDataTable은 TryStartBattleEvent가 실제 BattleID를 조회할 테이블(PendingBattleDataTable에 저장). */
	void StartBattleEncounterWithID(FName BattleID, bool bInIsEliteBattle, UDataTable* SourceBattleDataTable);

	/* StartBattleEncounterWithID가 세팅. TryStartBattleEvent가 PendingBattleID를 조회할 때 쓰는 테이블
	   (일반 조우 = BattleDataTable, 이벤트 발 조우 = EventBattleDataTable). */
	UPROPERTY()
	TObjectPtr<UDataTable> PendingBattleDataTable;

	/* 지연 이후 실제로 참전자를 등록하고(플레이어 먼저, 몹은 TryStartBattleEvent 내부에서) BattleManager::StartBattle() 을 호출한다. */
	void RegisterCombatantsAndStartBattle();

	/* 이전 조우의 BattleManager/스폰된 몬스터를 정리한다. */
	void ClearPreviousEncounter();

	/* 몹 배치 기준점(높이 보정 포함)과 수평 정면 축. */
	void GetMonsterSpawnAxis(FVector& OutOrigin, FVector& OutForward) const;

	/* 기준 축 위 DistanceFromOrigin 지점의 스폰 트랜스폼. */
	FTransform MakeMonsterSpawnTransform(float DistanceFromOrigin) const;

	FTransform GetMonsterSpawnTransform(int32 SpawnIndex, TConstArrayView<float> SlotSpriteScales = {}) const;

	/* 증원 몹 위치. 살아 있는 몹은 그대로 두고, 앞뒤 이웃 사이 빈 공간의 가운데에 새 몹(NewSpriteScale)을 놓는다. */
	FTransform GetRefillSpawnTransform(int32 SlotIndex, float NewSpriteScale) const;

	/* 지정 트랜스폼에 몹 1마리 스폰 + BattleManager 등록 + 도감 해금 공용 헬퍼.
	   TryStartBattleEvent(최초 배치)와 TryRefillFromQueue(증원) 양쪽에서 재사용. */
	ACNF_CharacterBase* SpawnMonsterAtTransform(FName MonsterID, const FTransform& SpawnTransform);

	/* TryStartBattleEvent 로 스폰된 몬스터 목록. 다음 조우 시작 전 정리 대상. */
	UPROPERTY()
	TArray<TObjectPtr<ACNF_CharacterBase>> SpawnedMonsters;

	/* 앞(기준점 쪽)부터의 배치 슬롯별 현재 몹. 죽으면 비우고, 증원 몹이 들어오면 다시 채운다. */
	TArray<TWeakObjectPtr<ACNF_CharacterBase>> MonsterSlots;

	/* MonsterSlots와 같은 인덱스의 SpriteScale. */
	TArray<float> MonsterSlotScales;

	/* 슬더스 방식 미스테리 이벤트 중복 방지 추적 배열 */
	UPROPERTY()
	TArray<FName> SeenEventIDs;

	/* 전투 카메라로 쓰이는 ACNF_BattleCamera. 레벨에 BattleCameraTag를 달아 배치해둬야 하며,
	   BeginPlay에서 찾아 캐싱한다. */
	UPROPERTY()
	TObjectPtr<ACNF_BattleCamera> BattleCameraActor;

	/* 맵에서 BattleCameraTag를 가진 ACNF_BattleCamera를 찾아 BattleCameraActor에 캐싱한다. */
	void FindBattleCameraActorInLevel();

	/* 몬스터 무리의 스폰 기준점으로 쓰이는 마커 액터(레벨에 딱 1개만 배치). MonsterSpawnPointTag를
	   달아 배치해둬야 하며, BeginPlay에서 찾아 캐싱한다. 없으면(레벨에 안 두었으면) 몹 스폰 시
	   플레이어 캐릭터 기준 계산으로 폴백한다. */
	UPROPERTY()
	TObjectPtr<ACNF_MonsterSpawnPoint> MonsterSpawnPointActor;

	/* 맵에서 MonsterSpawnPointTag를 가진 ACNF_MonsterSpawnPoint를 찾아 MonsterSpawnPointActor에
	   캐싱한다(여러 개 있으면 첫 번째만 사용). */
	void FindMonsterSpawnPointInLevel();

	/* 스테이지 배경으로 쓰이는 마커 액터(레벨에 딱 1개만 배치). StageBackgroundTag를 달아
	   배치해둬야 하며, BeginPlay에서 찾아 캐싱한다. 없으면 배경 전환 자체가 스킵된다. */
	UPROPERTY()
	TObjectPtr<ACNF_StageBackground> StageBackgroundActor;

	/* 맵에서 StageBackgroundTag를 가진 ACNF_StageBackground를 찾아 StageBackgroundActor에
	   캐싱한다(여러 개 있으면 첫 번째만 사용). */
	void FindStageBackgroundActorInLevel();

	/* InStageIndex로부터 층 테마를 구해 StageBackgroundActor에 적용한다. StageBackgroundActor가
	   없으면 아무 일도 하지 않는다. BeginPlay(최초 진입)와 StartCombatEncounter(매 전투 시작,
	   특히 새 스테이지 1층 전투 시작 시점)에서 호출된다. */
	void UpdateStageBackground(int32 InStageIndex);

	/* 카메라 전환의 페이드아웃→전환→페이드인 시퀀스 진행용 타이머. */
	FTimerHandle BattleCameraFadeTimerHandle;

	void FadeToBattleCamera(TFunction<void()> OnComplete);

	void ActivateBattleCamera(TFunction<void()> OnComplete = nullptr);
};
