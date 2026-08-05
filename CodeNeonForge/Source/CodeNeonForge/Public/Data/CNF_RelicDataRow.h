// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CNF_RelicDataRow.generated.h"

class UTexture2D;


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

	// ── 전투 시작 스탯 보너스 ──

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
