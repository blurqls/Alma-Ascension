// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_NodeManager.h"
#include "Core/CNF_NodeTypes.h"
#include "Core/CNF_EventManager.h"
#include "CNF_GameMode.generated.h"

class ACNF_BattleManager;
class ACNF_NodeManager;
class ACNF_EventManager;
class ACNF_CharacterBase;
class UDataTable;
class ACameraActor;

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

	/* NodeManager 가 Combat/Boss 노드를 확정했을 때 호출. BattleID를 결정하고 조우를 개시한다. */
	void StartCombatEncounter(ECNF_NodeType NodeType, int32 InStageIndex);

	/* NodeManager 가 Event 노드를 확정했을 때 호출. EventDataTable에서 무작위 이벤트를 골라 EventManager 로 시작시킨다. */
	void StartEventNode();

	/* NodeManager 가 Shop 노드를 확정했을 때 호출. WBP_ShopUI 를 생성해 화면에 띄운다. */
	void StartShopNode();

	/* NodeManager 가 Campfire 노드를 확정했을 때 호출. WBP_CampfireRestUI 를 생성해 화면에 띄운다. */
	void StartCampfireNode();

	/* NodeManager 가 Reward 노드를 확정했을 때 호출. 전투 없이 BattleManager::GenerateBattleReward() 로직을 재사용해 보상을 생성한다. */
	FCNF_BattleReward GenerateRoomReward();

	/* BattleDataTable 에서 BattleID로 몹 구성(MonsterComposition)을 조회해 스폰 + BattleManager 에 등록한다. 실패 시 false. */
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

	/* 몹 조우 구성 조회용 데이터 테이블 (FCNF_BattleDataRow). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	TObjectPtr<UDataTable> BattleDataTable;

	/* 몹 개별 데이터 조회용 데이터 테이블 (FCNF_MonsterDataRow). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	TObjectPtr<UDataTable> MonsterDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	TSubclassOf<ACNF_CharacterBase> DefaultMonsterClass;

	/* 일반 Combat 노드에서 사용할 BattleID 풀. 매 조우마다 무작위로 하나 선택. 비어있으면 TestBattleID 사용. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	TArray<FName> CombatBattleIDPool;

	/* 스테이지 번호(1~StageCount) -> 그 스테이지 Boss 노드에서 사용할 BattleID. 없으면 TestBattleID로 대체. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	TMap<int32, FName> BossBattleIDByStage;

	// ─── 몹 스폰 배치 ───────────────────────────────────────────────────────────
	// 플레이어 정면 방향(Actor Forward) 축을 따라 몹을 한 줄로 세우는 배치(좌우 스프레드 없음).

	/* 플레이어와 가장 앞(가까운) 몹 사이의 거리. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	float MonsterSpawnDistance = 450.0f;

	/* 몹이 여럿일 때, 앞 몹과 다음 몹 사이에 정면 방향으로 추가되는 거리(깊이 방향 간격). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	float MonsterSpawnSpacing = 280.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Encounter")
	float MonsterSpawnHeight = 100.0f;

	// ─── 전투 카메라 ─────────────────────────────────────────────────────────────
	// 전투 시작 시 플레이어-몹 중심선을 옆에서 낮게 올려다보는 구도(로우앵글 사이드뷰)로 전환한다.

	/* 전투 카메라가 플레이어-몹 중심선에서 옆으로 떨어지는 거리. 부호를 바꾸면 반대쪽에서 비춘다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Camera")
	float BattleCameraSideOffset = 800.0f;

	/* 전투 카메라의 지면 기준 높이. 로우앵글 연출을 위해 낮게 설정. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Camera")
	float BattleCameraHeight = 60.0f;

	/* 카메라가 바라보는 지점(전투 참여자 전원의 중심)의 지면 기준 높이. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Camera")
	float BattleCameraLookAtHeight = 120.0f;

	/* 전투 카메라 전환 시 화면이 검게 덮이는(Fade Out) 데 걸리는 시간(초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Camera")
	float BattleCameraFadeOutTime = 0.3f;

	/* 카메라가 전환된 뒤(화면이 가려진 상태에서) 검은 화면이 걷히는(Fade In) 데 걸리는 시간(초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Camera")
	float BattleCameraFadeInTime = 0.3f;

	/* 직교 투영 카메라의 화면 가로 폭(월드 유닛). 원근감이 사라지므로 이 값이 곧 "줌 정도"가 된다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Camera")
	float BattleCameraOrthoWidth = 1600.0f;

	/* 피격/타격 카메라 쉐이크 지속시간(초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Camera")
	float HitCameraShakeDuration = 0.15f;

	/* 피격/타격 카메라 쉐이크 최대 각도(도). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle|Camera")
	float HitCameraShakeAmplitude = 3.0f;

	/* BattleCameraActor를 짧은 시간 동안 무작위로 흔들었다가 원래 각도로 복귀시킨다.
	   IntensityScale로 진폭을 조절한다(예: 완전 방어 시 약하게, 실제 피격 시 강하게). */
	UFUNCTION(BlueprintCallable, Category = "Battle|Camera")
	void PlayBattleCameraShake(float IntensityScale = 1.0f);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBattleFinished(bool bIsPlayerVictory, FCNF_BattleReward RewardData);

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

	/* 지연 이후 실제로 참전자를 등록하고(플레이어 먼저, 몹은 TryStartBattleEvent 내부에서) BattleManager::StartBattle() 을 호출한다. */
	void RegisterCombatantsAndStartBattle();

	/* 이전 조우의 BattleManager/스폰된 몬스터를 정리한다. */
	void ClearPreviousEncounter();

	/* 플레이어 정면 방향 축 위에 몹을 한 줄로 세우는 스폰 위치/회전을 계산. */
	FTransform GetMonsterSpawnTransform(int32 SpawnIndex) const;

	/* TryStartBattleEvent 로 스폰된 몬스터 목록. 다음 조우 시작 전 정리 대상. */
	UPROPERTY()
	TArray<TObjectPtr<ACNF_CharacterBase>> SpawnedMonsters;

	/* 슬더스 방식 미스테리 이벤트 중복 방지 추적 배열 */
	UPROPERTY()
	TArray<FName> SeenEventIDs;

	/* 전투 카메라로 쓰이는 CameraActor. 조우마다 재생성하지 않고 위치만 갱신해 재사용한다. */
	UPROPERTY()
	TObjectPtr<ACameraActor> BattleCameraActor;

	/* 카메라 전환의 페이드아웃→전환→페이드인 시퀀스 진행용 타이머. */
	FTimerHandle BattleCameraFadeTimerHandle;

	void FadeToBattleCamera(TFunction<void()> OnComplete);

	void ActivateBattleCamera(TFunction<void()> OnComplete = nullptr);

	/* 화면을 페이드아웃한 뒤(가려진 사이에) 플레이어 시점으로 뷰 타겟을 되돌리고 다시 페이드인한다. */
	void DeactivateBattleCamera();

	/* PlayBattleCameraShake 진행 중 반복 호출되어 흔들림 오프셋을 갱신하고, 종료 시 원래 각도로 복귀시킨다. */
	FTimerHandle CameraShakeTimerHandle;
	FRotator CameraShakeBaseRotation = FRotator::ZeroRotator;
	float CameraShakeElapsed = 0.0f;
	float CameraShakeIntensityScale = 1.0f;
	void TickCameraShake();
};
