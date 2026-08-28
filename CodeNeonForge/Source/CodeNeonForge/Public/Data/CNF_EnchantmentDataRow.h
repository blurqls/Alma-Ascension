// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Data/CNF_CardDataRow.h"
#include "CNF_EnchantmentDataRow.generated.h"

class UTexture2D;
class UNiagaraSystem;
class USoundBase;

/**
 * 인챈트(마법 부여) 데이터테이블 행 구조체 (DT_EnchantmentData 전용)
 */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_EnchantmentDataRow : public FTableRowBase
{
	GENERATED_BODY()

public:
	/* 인챈트 식별 GameplayTag (예: Enchantment.Venom, Enchantment.Engraved) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	FGameplayTag EnchantmentTag;

	/* C++ Enum 대응 속성 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	ECNF_CardEnchantment EnchantmentEnum = ECNF_CardEnchantment::None;

	/* 인챈트 표기 명칭 (예: "독소", "전지", "각인") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	FText DisplayName;

	/* UI 배지 프리픽스 (예: "🧪 [독소]", "⚡ [전지]", "📌 [각인]") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	FText BadgeText;

	/* 인챈트 인게임 상세 설명 툴팁 (예: "이 카드로 공격 시 적에게 중독 틱 대미지 3 추가 부여") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	FText Description;

	/* 실질 적용 대표 수치 (예: 대미지 +3, 방어도 +3, 체력회복 +2, 골드 +10 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Gameplay")
	float ValueMagnitude = 0.0f;

	/* UI 배지 및 카드/툴팁용 커스텀 아이콘 텍스처 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Assets")
	TSoftObjectPtr<UTexture2D> IconTexture;

	/* 카드가 시전될 때 인챈트 특수 연출 VFX */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Assets")
	TSoftObjectPtr<UNiagaraSystem> EnchantmentVFX;

	/* 인챈트 특수 시전 사운드 SFX */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Assets")
	TSoftObjectPtr<USoundBase> EnchantmentSFX;
};
