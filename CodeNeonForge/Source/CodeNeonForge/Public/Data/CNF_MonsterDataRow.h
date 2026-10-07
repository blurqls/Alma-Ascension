// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/CNF_SpriteFlipbookSet.h"
#include "CNF_MonsterDataRow.generated.h"

class UNiagaraSystem;
class USoundBase;

// 몬스터 분류
UENUM(BlueprintType)
enum class ECNF_MonsterType : uint8
{
	Minion	UMETA(DisplayName = "Minion"),
	Elite	UMETA(DisplayName = "Elite"),
	Boss	UMETA(DisplayName = "Boss")
};

// 적 의도 유형
UENUM(BlueprintType)
enum class ECNF_EnemyIntentType : uint8
{
	Attack	UMETA(DisplayName = "Attack"),
	Defend	UMETA(DisplayName = "Defend"),
	Buff	UMETA(DisplayName = "Buff"),
	Debuff	UMETA(DisplayName = "Debuff")
};

// 몬스터 AI 행동 패턴 모드 (슬더스 스타일 3가지 패턴 지원)
UENUM(BlueprintType)
enum class ECNF_AIPatternMode : uint8
{
	Sequential     UMETA(DisplayName = "1. 고정 순차 순회형 (1->2->3->1)"),
	WeightedRandom UMETA(DisplayName = "2. 확률형 + 연속 제약 (Weighted Random)"),
	Conditional    UMETA(DisplayName = "3. 조건부 상태 전환형 (HP/턴 조건)")
};

/**
 * 적 의도 패턴 배열의 원소 하나 (턴 하나에 해당하는 의도 + 수치 + 조건)
 */
USTRUCT(BlueprintType)
struct FCNF_EnemyIntent
{
	GENERATED_BODY()

	/* 의도 유형 (Attack, Defend, Buff, Debuff) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	ECNF_EnemyIntentType IntentType = ECNF_EnemyIntentType::Attack;

	/* 의도 수치 (대미지/방어도/버프 수치) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	float Value = 0.f;

	/* 2번 패턴용: 선택 가중치 (기본값 1.0) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	float Weight = 1.0f;

	/* 2번 패턴용: 연속 최대 사용 가능 횟수 (0이면 제한 없음) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	int32 MaxConsecutiveUses = 0;

	/* 3번 패턴용: 조건부 발동 HP 비율 (0이면 조건 없음, 예: 0.5 = HP 50% 이하 발동) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	float TriggerHPPercent = 0.0f;

	/* 3번 패턴용: 특정 턴 주기 발동 (0이면 조건 없음, 예: 3 = 3턴마다 발동) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	int32 TriggerTurnInterval = 0;
};


/**
 * 몬스터 DataTable 행 구조체
 */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_MonsterDataRow : public FTableRowBase
{
	GENERATED_BODY()

	/* 적 몬스터 고유 ID */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	FName MonsterID;

	/* 인게임 몬스터 표출 명칭 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	FText MonsterName;

	/* 몬스터 분류 (Minion 일반, Elite 엘리트, Boss 보스) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	ECNF_MonsterType MonsterType = ECNF_MonsterType::Minion;

	/* 몬스터 기본 최대 체력 수치 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	float MaxHealth = 0.f;

	/* ⭐️ 스테이지 상승 시 추가되는 체력 수치 (예: 7장에서 진입 시 MaxHealth + HealthPerStage * 6) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Scaling")
	float HealthPerStage = 0.0f;

	/* ⭐️ 스테이지 상승 시 추가되는 공격력 수치 (예: 7장에서 진입 시 Attack + AttackPerStage * 6) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Scaling")
	float AttackPerStage = 0.0f;

	/* ⭐️ 모든 층/스테이지 공통 출현 여부 (도적단 조무래기, 자판기 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Scaling")
	bool bAppearsOnAllFloors = false;

	/* 몬스터 AI 행동 패턴 모드 (기본값: Sequential 고정 순차 1->2->3->1) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|AI")
	ECNF_AIPatternMode AIPatternMode = ECNF_AIPatternMode::Sequential;

	/* 턴 순서대로 선언될 적 의도 패턴 배열 (공격, 방어, 버프, 디버프) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|AI")
	TArray<FCNF_EnemyIntent> IntentPattern;

	/* Idle을 감싼 PaperZDAnimSequence. 공유 AnimBP의 Idle Play Sequence 노드가 참조한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	TSoftObjectPtr<class UPaperZDAnimSequence> IdleSequence;

	/* PaperZDAnimSequence(+ CNF_AnimNotify_AttackImpact). PlayAttack()이 재생한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	TSoftObjectPtr<class UPaperZDAnimSequence> AttackSequence;

	/* Buff 의도 행동 시 재생. 비어 있으면 Idle 유지. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	TSoftObjectPtr<class UPaperZDAnimSequence> BuffSequence;

	/* PaperZDAnimSequence. PlayHit()이 "HitSlot"으로 재생한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	TSoftObjectPtr<class UPaperZDAnimSequence> HitSequence;

	/* Death 스프라이트 플립북 (ACNF_CharacterPlayer2D 전용). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	TSoftObjectPtr<class UPaperFlipbook> DeathFlipbook;

	/* DeathFlipbook 원본 아트가 반대 방향을 보고 있을 때 좌우 반전해서 재생. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	bool bMirrorDeathFlipbook = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset", meta = (ClampMin = "0.1"))
	float SpriteScale = 1.0f;

	/* 공격 명중 시 플레이어 위치에 재생할 VFX (선택 사항, 미지정 시 재생 안 함) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	TSoftObjectPtr<UNiagaraSystem> AttackImpactVFX;

	/* 공격 명중 시 재생할 SFX (선택 사항, 미지정 시 재생 안 함) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	TSoftObjectPtr<USoundBase> AttackImpactSFX;

	/* DeathFlipbook 재생 시작 시 재생할 SFX (Attack/Hit/Buff SFX는 각 시퀀스의 CNF Play SFX 노티파이로 재생) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	TSoftObjectPtr<USoundBase> DeathSFX;
};
