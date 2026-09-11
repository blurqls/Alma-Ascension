// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CNF_RelicDataRow.generated.h"

class UTexture2D;


/* 저주 유물의 만료 조건. */
UENUM(BlueprintType)
enum class ECNF_TimedRelicExpireScope : uint8
{
	/* MaxTriggerCount 만큼 전투 시작마다 발동한 뒤 소멸. */
	BattleCount,
	/* 지급받은 층을 벗어나면(층 이동 시) 소멸. */
	UntilNextFloor,
};

USTRUCT(BlueprintType)
struct FCNF_RelicItem
{
	GENERATED_BODY()

	/* 성유물 고유 ID (DataTable RowName 과 일치). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic")
	FName RelicID = NAME_None;

	/* true 이면 레시피 전용 — 무작위 풀에서 자동 제외. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic")
	bool bIsRecipeExclusive = false;

	/* true 이면 저주 유물 — TimedRelicDataTable 에서 조회. */
	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	bool bIsTimed = false;

	/* 저주 유물의 활성 상태. 소진/만료되면 false 로 전환되어 효과 적용에서 제외된다(배열에서 제거하지 않음). */
	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	bool bIsActive = true;

	/* 저주 유물의 잔여 발동 횟수 (BattleCount 스코프 전용, -1 = 미사용). */
	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	int32 RemainingTriggers = -1;

	/* 저주 유물이 지급된 바벨탑 층수 (UntilNextFloor 스코프 전용, 만료 판정에 사용). */
	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	int32 GrantedAtFloor = -1;
};

/* 저주 유물의 진행 상태(GameInstance 보관용). Level 재로드에도 살아남는 원본. */
USTRUCT(BlueprintType)
struct FCNF_TimedRelicState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	FName RelicID = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	int32 RemainingTriggers = -1;

	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	int32 GrantedAtFloor = -1;
};



USTRUCT(BlueprintType)
struct FCNF_RelicBattleBonus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	float BonusMana = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	float BonusBlock = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	float BonusStrength = 0.f;
};



USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_RelicDataRow : public FTableRowBase
{
	GENERATED_BODY()

	// ── 식별 & UI ──

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic")
	FName RelicID;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic")
	FText RelicName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic")
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Asset")
	TSoftObjectPtr<UTexture2D> RelicIcon;


	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic")
	bool bIsRecipeExclusive = false;

	// ── ⭐️ 유물 획득 시 즉시 1회성 효과 (On-Acquire Instant Effects) ──

	/* 유물 획득 즉시 지급받는 골드 (예: +100 골드) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|OnAcquire")
	int32 AcquireGoldBonus = 0;

	/* 유물 획득 즉시 영구 증가하는 최대 체력 (예: +10 Max HP) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|OnAcquire")
	float AcquireMaxHealthBonus = 0.f;

	/* 유물 획득 즉시 회복하는 체력 (예: +25 HP 회복) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|OnAcquire")
	float AcquireHealBonus = 0.f;

	/* 유물 획득 즉시 제거하는 덱 카드 매수 (예: 1장 제거) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|OnAcquire")
	int32 AcquireCardRemoveCount = 0;

	// ── ⭐️ 지속 / 전투 보너스 효과 (Passive / Continuous Effects) ──

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Battle")
	float BonusMana = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Battle")
	float BonusBlock = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Battle")
	float BonusStrength = 0.f;

	// ── 카드 시전 트리거 ──

	/* N번째 공격 카드 시전마다 대미지 배율 발동. 0 이면 비활성화. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Battle")
	int32 CardTriggerInterval = 0;

	/* CardTriggerInterval 발동 시 적용할 대미지 배율. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Battle")
	float AttackDamageMultiplier = 1.f;

	// ── 전투 종료 회복 ──

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Battle")
	float EndBattleHealAmount = 0.f;

	// ── ⭐️ 부활 / 치명상 방어 효과 (Resurrection / Fatal Damage Intercept) ──

	/* 치명상을 입었을 때 1회 사망을 방지하고 부활하는 성유물 여부 (예: 도마뱀 꼬리) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Resurrect")
	bool bCanResurrect = false;

	/* 부활 시 회복할 최대 체력 비율 (기본값: 0.5f = 50% 회복) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Resurrect")
	float ResurrectHealPercent = 0.5f;

	/* 부활 효과 발동 시 성유물 소모(비활성화) 여부 (기본값: true) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Resurrect")
	bool bConsumeRelicOnResurrect = true;

	// ── 저주 유물 전용 (TimedRelicDataTable 에서만 사용, 일반 유물은 무시됨) ──

	/* BattleCount 스코프일 때 몇 번째 전투 시작까지 유효한지. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Timed")
	ECNF_TimedRelicExpireScope ExpireScope = ECNF_TimedRelicExpireScope::BattleCount;

	/* ExpireScope == BattleCount 일 때의 최대 발동 횟수. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Timed")
	int32 MaxTriggerCount = 1;

	/* 전투 시작 시 적 전체에게 부여할 취약 스택. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Timed")
	float ApplyVulnerableToEnemies = 0.f;

	/* 전투 시작 시 적 전체에게 부여할 약화 스택. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Timed")
	float ApplyWeakToEnemies = 0.f;

	/* 전투 시작 시 적 전체에게 부여할 감전 스택. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Timed")
	float ApplyShockToEnemies = 0.f;

	/* 전투 시작 시 자기 자신에게 부여할 취약 스택 (저주류 유물에서 자기 자신을 대상으로 쓸 때). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Timed")
	float ApplyVulnerableToSelf = 0.f;

	/* 전투 시작 시 자기 자신에게 부여할 약화 스택. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Timed")
	float ApplyWeakToSelf = 0.f;

	/* 전투 시작 시 자기 자신에게 부여할 감전 스택. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Timed")
	float ApplyShockToSelf = 0.f;

	/* 지급 즉시 적용되는 최대 체력 증감(보통 음수 = 의식의 제물). 유물이 만료되어도 복구되지 않는 영구 소실. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Timed")
	float SacrificeMaxHealthDelta = 0.f;

	/* 전투 시작 시 자신의 덱(Deck) 카드 전체를 강화 버전으로 교체 (MasterDeck 은 건드리지 않음 → 전투 종료 후 자동 원복). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic|Timed")
	bool bTempUpgradeAllCardsOnBattleStart = false;
};


// 조합하는 쪽에 관련
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_RelicRecipeRow : public FTableRowBase
{
	GENERATED_BODY()

	/* 조합에 필요한 성유물 ID 목록 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	TArray<FName> IngredientRelicIDs;

	/* 조합 성공 시 획득할 성유물 ID. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	FName ResultRelicID;
};
