// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystem/CNF_SaveGame.h"
#include "CNF_SaveGameSubsystem.generated.h"

/**
 * CodeNeonForge 영구 저장/로드 및 아카식 도감 해금 서브시스템.
 * SaveGame.sav 파일 입출력을 총괄 전담합니다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_SaveGameSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/* 디스크 파일 SaveGame.sav 저장 실행 */
	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	void SaveGameToSlot();

	/* 디스크 파일 SaveGame.sav 로드 실행 */
	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	void LoadGameFromSlot();

	/* 최고 기록 업데이트 (도달 층수, 점수, 승천 단계) */
	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	void UpdateHighestRecord(int32 ReachedFloor, int32 Score, int32 Ascension);

	/* 🏆 캐릭터별 해금된 최고 승천 난이도 조회 (미기록 시 기본 0) */
	UFUNCTION(BlueprintPure, Category = "SaveGame|Ascension")
	int32 GetHighestUnlockedAscensionForCharacter(FName CharacterID) const;

	/* 🏆 승천 클리어 시 다음 승천 난이도 해금 (캐릭터별 0~20) */
	UFUNCTION(BlueprintCallable, Category = "SaveGame|Ascension")
	void UnlockNextAscensionForCharacter(FName CharacterID, int32 ClearedAscension);

	/* 아카식 도감 신규 요소(카드/성유물/몬스터) 해금 등록 */
	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	void UnlockCodexItem(FName ItemID, FName ItemCategory);

	/* NPC 누적 호감도 포인트 조회 */
	UFUNCTION(BlueprintPure, Category = "SaveGame|Affinity")
	int32 GetNPCAffinity(FName NPCID) const;

	/* NPC 호감도 포인트 증가 및 디스크 자동 저장 */
	UFUNCTION(BlueprintCallable, Category = "SaveGame|Affinity")
	void AddNPCAffinity(FName NPCID, int32 Amount);

	/* NPC 호감도 레벨 계산 (100포인트당 1레벨, 기본 1레벨) */
	UFUNCTION(BlueprintPure, Category = "SaveGame|Affinity")
	int32 GetNPCAffinityLevel(FName NPCID) const;

	/* 진행 중인 런 체크포인트 저장. 스테이지 클리어 후 "저장 후 Hall 복귀" 선택 시 호출. */
	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	void SaveRunProgress(int32 BabelFloor, int32 Ascension, int32 Gold,
		const TArray<FName>& MasterDeckCardIDs, const TArray<FName>& AcquiredRelicIDs,
		const TArray<FName>& AcquiredPotionIDs, int32 SelectedDeckIndex,
		float PlayerHealth, float PlayerMaxHealth,
		FName SelectedCharacterID,
		const TArray<FCNF_TimedRelicState>& ActiveTimedRelics);

	/* 진행 중인 런 체크포인트 삭제. 사망(ResetSession) 또는 전체 클리어 시 호출. */
	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	void ClearRunProgress();

	/* 이어할 수 있는 저장된 런이 있는지 여부. */
	UFUNCTION(BlueprintPure, Category = "SaveGame")
	bool HasSavedRun() const;

	/* 🛡️ 세이브 파일 무결성 검증 결과 반환 (true: 정상, false: 변조 또는 손상 감지) */
	UFUNCTION(BlueprintPure, Category = "SaveGame|Security")
	bool IsSaveDataValid() const;

	/* 디스크의 .sav 파일을 삭제하고 완전히 새 SaveGame 데이터로 초기화(최고기록/도감/진행 중인 런 전부 포함). */
	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	void ResetSaveData();

	/* 현재 메모리에 로드된 SaveGame 데이터 객체 참조 */
	UPROPERTY(BlueprintReadOnly, Category = "SaveGame")
	TObjectPtr<UCNF_SaveGame> CurrentSaveData;

	/* 현재 실행의 로컬 슬롯. 클라우드 업로드 성공 여부를 의미하지 않는다. */
	UFUNCTION(BlueprintPure, Category = "SaveGame")
	FString GetSaveSlotName() const { return SaveSlotName; }

	/* 실제 로컬 경로: 패키징 빌드의 Auto-Cloud 설정 확인용. */
	UFUNCTION(BlueprintPure, Category = "SaveGame")
	FString GetSaveFilePath() const;

	UFUNCTION(BlueprintPure, Category = "SaveGame")
	bool IsSteamAccountSave() const { return !SteamAccountId.IsEmpty(); }

private:
	static const FString LegacySaveSlotName;
	static const int32 UserIndex;

	FString SaveSlotName;
	FString SteamAccountId;
	bool bSaveSlotResolved = false;
	bool bWriteBlocked = false;
	bool bIgnoreSteamIdentity = false;

	FString GetCurrentSteamAccountId() const;
	void ResolveSaveSlot();
	bool CanAccessSaveSlot();
	bool TryMigrateLegacySave();
};
