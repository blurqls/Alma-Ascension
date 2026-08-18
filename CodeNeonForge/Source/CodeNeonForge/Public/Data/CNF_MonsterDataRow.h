// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CNF_MonsterDataRow.generated.h"

class USkeletalMesh;
class UAnimInstance;
class UTexture2D;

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

/**
 * 적 의도 패턴 배열의 원소 하나 (턴 하나에 해당하는 의도 + 수치)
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

	/* 몬스터 최대 체력 수치 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	float MaxHealth = 0.f;

	/* 턴 순서대로 선언될 적 의도 패턴 배열 (공격, 방어, 버프, 디버프) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster")
	TArray<FCNF_EnemyIntent> IntentPattern;

	/* 몬스터 3D 스켈레탈 메쉬 비동기 소프트 참조 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	TSoftObjectPtr<USkeletalMesh> MonsterMesh;

	/* 몬스터 애니메이션 블루프린트 소프트 참조 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	TSoftObjectPtr<UAnimInstance> AnimBlueprint;

	/* 몬스터 공격 애니메이션 몽타주 소프트 참조 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|Asset")
	TSoftObjectPtr<class UAnimMontage> AttackMontage;
};
