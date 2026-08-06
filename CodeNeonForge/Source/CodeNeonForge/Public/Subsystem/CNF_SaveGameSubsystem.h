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

	/* 아카식 도감 신규 요소(카드/성유물/몬스터) 해금 등록 */
	UFUNCTION(BlueprintCallable, Category = "SaveGame")
	void UnlockCodexItem(FName ItemID, FName ItemCategory);

	/* 현재 메모리에 로드된 SaveGame 데이터 객체 참조 */
	UPROPERTY(BlueprintReadOnly, Category = "SaveGame")
	TObjectPtr<UCNF_SaveGame> CurrentSaveData;

private:
	static const FString SaveSlotName;
	static const int32 UserIndex;
};
