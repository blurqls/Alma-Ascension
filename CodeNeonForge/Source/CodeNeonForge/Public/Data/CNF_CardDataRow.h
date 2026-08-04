// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "CNF_CardDataRow.generated.h"

class UTexture2D;
class UNiagaraSystem;
class USoundBase;
class UAnimMontage;

// 카드 유형
UENUM(BlueprintType)
enum class ECNF_CardType : uint8
{
	Attack	UMETA(DisplayName = "Attack"),
	Skill	UMETA(DisplayName = "Skill"),
	Power	UMETA(DisplayName = "Power"),
	Status	UMETA(DisplayName = "Status"),
	Curse	UMETA(DisplayName = "Curse")
};

// 카드 희귀도
UENUM(BlueprintType)
enum class ECNF_CardRarity : uint8
{
	Basic		UMETA(DisplayName = "Basic"),
	Common		UMETA(DisplayName = "Common"),
	Uncommon	UMETA(DisplayName = "Uncommon"),
	Rare		UMETA(DisplayName = "Rare")
};

/**
 * 카드 DataTable 행 구조체
 */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_CardDataRow : public FTableRowBase
{
	GENERATED_BODY()

	/* 카드 고유 식별자 (예: "C_001", "C_MARK_01") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	FName CardID;

	/* UI 인게임 표시 카드 명칭 (예: "표식 참멸 일섬") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	FText CardName;

	/* 카드 유형 (Attack, Skill, Power, Status, Curse) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	ECNF_CardType CardType = ECNF_CardType::Attack;

	/* 희귀도 (Basic, Common, Uncommon, Rare) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	ECNF_CardRarity CardRarity = ECNF_CardRarity::Basic;

	/* 시전 필요 마나/에너지 수치 (0 ~ 3 에너지) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	int32 EnergyCost = 1;

	/* 기본 공격 대미지 수치 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	float BaseDamage = 0.f;

	/* 기본 방어도 획득 수치 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	float BaseBlock = 0.f;

	/* 콤보 역할 (Starter: 표식/방어도, Finisher: 콤보 폭발) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	FName ComboRole;

	/* 카드 소멸 여부 (True 시 시전 후 소멸 덱 이동) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	bool bExhaust = false;

	/* 휘발성 여부 (True 시 턴 종료 시 미시전 시 소멸) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	bool bEthereal = false;

	/* 카드 일러스트 아이콘 에셋 (비동기 로딩 최적화) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card|Asset")
	TSoftObjectPtr<UTexture2D> CardIcon;

	/* 시전 나이아가라 이펙트 에셋 (비동기 로딩 최적화) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card|Asset")
	TSoftObjectPtr<UNiagaraSystem> CardVFX;

	/* 시전 타격 오디오 에셋 (비동기 로딩 최적화) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card|Asset")
	TSoftObjectPtr<USoundBase> CardSFX;

	/* 시전 캐릭터 몽타주 애니메이션 (비동기 로딩) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card|Asset")
	TSoftObjectPtr<UAnimMontage> CastAnimation;

	/* 시전 시 실제로 실행될 GAS GameplayAbility C++ 클래스 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	TSubclassOf<UCNF_Ability_CardBase> AbilityClass;

	/* 카드 툴팁 및 상세 설명 텍스트 */
	// TODO:: 변동수치 대응 필요, ex) 카드 강화시 데미지 증가 등. 임시로 {argv}로 사용. 
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	FText Description;
};
