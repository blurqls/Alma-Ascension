// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Data/CNF_RelicDataRow.h"
#include "CNF_SaveGame.generated.h"

/**
 * CodeNeonForge 영구 로컬 세이브 데이터 객체 (.sav 파일 저장용)
 */
UCLASS()
class CODENEONFORGE_API UCNF_SaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/* 🛡️ 세이브 파일 무결성 검증용 해시 (변조 및 데이터 손상 감지) */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Security")
	FString ChecksumHash;

	/* 🛡️ 세이브 데이터 스키마 버전 (추후 데이터 마이그레이션 호환성 보장) */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Security")
	int32 SaveDataVersion = 1;

	/* 🛡️ 세이브 데이터 무결성 검증용 직렬화 페이로드 생성 */
	FString BuildSavePayload() const;

	/* 🛡️ 현재 세이브 데이터의 무결성 체크섬(MD5 해시) 생성 (v3 크로스 플랫폼 & Steam Cloud 호환) */
	FString GenerateChecksum() const;

	/* 🛡️ v2 머신 고유 ID 결합 체크섬 생성 (하위 호환 검증용) */
	FString GenerateChecksumV2MachineId() const;

	/* 🛡️ 구버전(v1) 세이브 하위 호환성 체크섬 생성 */
	FString GenerateChecksumLegacy() const;

	/* 🛡️ 현재 저장된 ChecksumHash와 데이터 기반 계산 해시가 일치하는지 검증 */
	bool ValidateChecksum() const;

	/* 최고 도달 층수 (1~15) */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	int32 HighestBabelFloor = 1;

	/* 해금된 최고 승천 난이도 레벨 (0~20) */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	int32 HighestAscensionLevel = 0;

	/* 회차 최고 누적 점수 */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	int32 HighestScore = 0;

	/* 아카식 도감 해금된 카드 ID 리스트 */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	TArray<FName> UnlockedCardIDs;

	/* 아카식 도감 해금된 성유물 ID 리스트 */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	TArray<FName> UnlockedRelicIDs;

	/* 아카식 도감 해금된 적 몬스터 ID 리스트 */
	UPROPERTY(VisibleAnywhere, Category = "SaveData")
	TArray<FName> UnlockedMonsterIDs;

	/* NPC 고유 ID별 누적 호감도 포인트 (NPCID -> AffinityPoints) */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Affinity")
	TMap<FName, int32> NPCAffinityMap;

	/* 🏆 캐릭터별 해금된 최고 승천 난이도 맵 (CharacterID -> MaxUnlockedAscensionLevel) */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Ascension")
	TMap<FName, int32> HighestAscensionByCharacter;

	/* 🏆 업적용 스탯 누적값 (StatId -> 값). 수치형(StatThreshold) 업적 판정의 원천. */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Achievement")
	TMap<FName, int32> AchievementStats;

	/* 🏆 이미 해제된 업적 RowName 목록. 재해제/재알림 방지 및 조회용. */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Achievement")
	TArray<FName> UnlockedAchievements;

	// ─── 진행 중인 런 체크포인트 ────────────────────────────────────────────────
	// 스테이지 클리어 후 "저장 후 Hall 복귀" 선택 시 기록되고, 사망/전체 클리어 시 초기화된다.

	/* 저장된 진행 중인 런이 있는지 여부. Hall에서 이어하기 판단에 사용. */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	bool bHasSavedRun = false;

	/* 저장 시점의 절대 층수 (1 ~ 스테이지수*스테이지당층수). */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	int32 SavedBabelFloor = 1;

	/* 저장 시점의 승천 난이도. */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	int32 SavedAscensionLevel = 0;

	/* 저장 시점의 소지 골드. */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	int32 SavedGold = 100;

	/* 저장 시점의 마스터 덱 카드 ID 리스트. */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	TArray<FName> SavedMasterDeckCardIDs;

	/* 저장 시점까지 수집한 성유물 ID 리스트. */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	TArray<FName> SavedAcquiredRelicIDs;

	/* 저장 시점의 소지 물약 ID 리스트 (최대 3개). */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	TArray<FName> SavedAcquiredPotionIDs;

	/* 저장 시점의 선택된 덱 인덱스. */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	int32 SavedSelectedDeckIndex = 0;

	/* 저장 시점의 플레이어 현재 체력. */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	float SavedPlayerHealth = 80.0f;

	/* 저장 시점의 플레이어 최대 체력. */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	float SavedPlayerMaxHealth = 80.0f;

	/* 저장 시점의 선택된 플레이어 캐릭터 ID ("OA", "OB", "OC"). */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	FName SavedSelectedCharacterID = FName("OA");

	/* 저장 시점의 진행 중인 저주 유물 상태 목록. */
	UPROPERTY(VisibleAnywhere, Category = "SaveData|Run")
	TArray<FCNF_TimedRelicState> SavedActiveTimedRelics;
};
