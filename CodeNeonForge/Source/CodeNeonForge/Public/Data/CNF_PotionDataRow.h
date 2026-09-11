// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CNF_PotionDataRow.generated.h"

class UTexture2D;


UENUM(BlueprintType)
enum class ECNF_PotionRarity : uint8
{
	Common		UMETA(DisplayName = "Common"),		// 65%
	Uncommon	UMETA(DisplayName = "Uncommon"),	// 25%
	Rare		UMETA(DisplayName = "Rare")			// 10%
};


UENUM(BlueprintType)
enum class ECNF_PotionEffectType : uint8
{
	Heal		UMETA(DisplayName = "Heal"),		// 체력 회복
	Energy		UMETA(DisplayName = "Energy"),		// 마나 충전
	Block		UMETA(DisplayName = "Block"),		// 방어도 획득
	DebuffWeak	UMETA(DisplayName = "DebuffWeak"),	// 적에게 약화 부여
	Poison		UMETA(DisplayName = "Poison"),		// 적에게 독소(Poison) 스택 부여
	BombDamage	UMETA(DisplayName = "BombDamage"),	// 적 직접 피해
	Resurrect	UMETA(DisplayName = "Resurrect")	// 치명상 시 자동 소모 및 부활 (예: 요정의 병)
};

// PotionID == NAME_None 이면 빈 슬롯.

USTRUCT(BlueprintType)
struct FCNF_PotionSlot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Potion")
	FName PotionID = NAME_None;
};


USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_PotionDataRow : public FTableRowBase
{
	GENERATED_BODY()

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion")
	FName PotionID;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion")
	FText PotionName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion")
	ECNF_PotionRarity Rarity = ECNF_PotionRarity::Common;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion")
	ECNF_PotionEffectType EffectType = ECNF_PotionEffectType::Heal;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion")
	float Value = 0.f;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion|Asset")
	TSoftObjectPtr<UTexture2D> PotionIcon;
};
