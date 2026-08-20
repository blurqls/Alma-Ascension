// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Data/CNF_MonsterDataRow.h"
#include "CNF_AIController.generated.h"

class ACNF_CharacterBase;

/**
 * 적 몬스터 전용 AI 컨트롤러.
 * 몬스터의 Intent(공격/방어/디버프 의도) 패턴을 선택하고, 몬스터 턴에 Intent 행동을 실행합니다.
 */
UCLASS()
class CODENEONFORGE_API ACNF_AIController : public AAIController
{
	GENERATED_BODY()

public:
	ACNF_AIController();

	/* 데이터테이블 행에서 가져온 몬스터 의도 패턴 정보 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	FCNF_MonsterDataRow MonsterData;

	/* 현재 턴에 선택된 몬스터 의도 (다음 몬스터 턴 시 실행) */
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "AI")
	FCNF_EnemyIntent CurrentIntent;

	/* 다음 턴 의도 무작위/패턴 계산 선택 (MonsterData.IntentPattern 기준) */
	UFUNCTION(BlueprintCallable, Category = "AI")
	void SelectNextIntent();

	/* 선택된 CurrentIntent 행동 집행 (공격 대미지 / 방어도 획득 / 디버프 부여) */
	UFUNCTION(BlueprintCallable, Category = "AI")
	void ExecuteCurrentIntent();

	/* 몬스터의 현재 의도 공격 대미지를 실시간 연산 (약화, 힘, 플레이어 취약 반영) */
	UFUNCTION(BlueprintCallable, Category = "AI")
	float GetPreviewIntentDamage() const;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
