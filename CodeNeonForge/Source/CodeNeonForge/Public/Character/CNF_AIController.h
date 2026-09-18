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

	/* 몬스터 의도 패턴 순차 순회용 인덱스 (1 -> 2 -> 3 -> 1 순서 순회) */
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "AI")
	int32 CurrentIntentIndex = 0;

	/* 연속 사용 제약(2번 패턴)을 위한 직전 인텐트 인덱스 */
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "AI")
	int32 LastUsedIntentIndex = INDEX_NONE;

	/* 직전 인텐트 연속 사용 횟수 */
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "AI")
	int32 ConsecutiveUseCount = 0;

	/* 현재 몬스터 전투 개별 턴 수 (3번 패턴 턴 주기 계산용) */
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "AI")
	int32 TurnCount = 1;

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
	virtual void OnUnPossess() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	/* 몬스터의 공격 모션 타격 시점(OnAttackImpact)에 호출되어, 대기 중인 피격 모션/카메라 쉐이킹을 반영한다. */
	void HandleAttackImpact();

	/* MonsterData.AttackImpactVFX/AttackImpactSFX를 Target 위치에 재생 (미지정 시 조용히 무시) */
	void SpawnAttackImpactEffects(ACNF_CharacterBase* Target) const;

	FDelegateHandle AttackImpactDelegateHandle;
	TWeakObjectPtr<ACNF_CharacterBase> PendingHitTarget;
	float PendingShakeIntensity = 0.0f;
};
