// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "CNF_GameInstance.generated.h"

UCLASS()
class CODENEONFORGE_API UCNF_GameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	// ─── 5대 영구 세션 변수 ──────────────────────────────────────────────────────

	/* 바벨탑 현재 등반 층수 (1~100). 스테이지 승리 시 ++ 연산. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	int32 CurrentBabelFloor = 1;

	/* 선택/해금된 승천 난이도 레벨 (0~20). 몬스터 AI·드랍률 보정 원천 데이터. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	int32 AscensionLevel = 0;

	/* 현재 회차 소지 골드. 전투 승리 시 가산, 상점 구매/카드 제거 시 차감. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	int32 PlayerGold = 100;

	/* 현재 회차 마스터 덱 카드 ID 리스트. 보상·상점·카드 제거 시 갱신. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	TArray<FName> MasterDeckCardIDs;

	/* 회차 중 수집한 성유물 ID 리스트. 전투 시작 시 RelicComponent 에 일괄 주입. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	TArray<FName> AcquiredRelicIDs;

	// ─── 회차 세션 연산 ──────────────────────────────────────────────────────────

	/* 플레이어 사망 시 세션을 스타팅 덱·기본 골드(100G)로 초기화. */
	UFUNCTION(BlueprintCallable, Category = "Session")
	void ResetSession();

	/* 현재 세션 데이터를 SaveGameSubsystem 에 주입하여 .sav 파일로 기록. */
	UFUNCTION(BlueprintCallable, Category = "Session")
	void SaveSession();

	/* .sav 파일에서 세션 데이터를 복원. 레벨 로드 후 GameMode 에서 호출. */
	UFUNCTION(BlueprintCallable, Category = "Session")
	void LoadSession();

};
