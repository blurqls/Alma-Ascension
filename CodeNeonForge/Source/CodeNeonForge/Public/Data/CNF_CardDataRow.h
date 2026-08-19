// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CNF_CardDataRow.generated.h"

class UCNF_Ability_CardBase;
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

// 턴 시작/종료 지속형 파워 버프 종류
UENUM(BlueprintType)
enum class ECNF_TurnBuffEffect : uint8
{
	None             UMETA(DisplayName = "없음 (즉시 발동형 파워)"),
	AddStrength      UMETA(DisplayName = "매 턴 힘 증가 (악마화 등)"),
	AddDexterity     UMETA(DisplayName = "매 턴 민첩 증가"),
	AddBlock         UMETA(DisplayName = "매 턴 방어도 획득 (금속화 등)"),
	AddMana          UMETA(DisplayName = "매 턴 추가 마나"),
	DrawExtraCards   UMETA(DisplayName = "매 턴 추가 드로우 (기계학습 등)"),
	DamageAllEnemies UMETA(DisplayName = "매 턴 적 전체 피해 (유독가스 등)")
};

/**
 * 턴마다 발동하는 파워 버프 상태 구조체
 */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_TurnTriggerBuff
{
	GENERATED_BODY()

	/* 적용할 버프 효과 종류 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
	ECNF_TurnBuffEffect EffectType = ECNF_TurnBuffEffect::None;

	/* 매 턴 적용할 수치 (힘/방어도/드로우 수 등) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
	float Value = 0.0f;

	/* 이 버프를 부여한 출처 카드 ID */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
	FName BuffSourceID = NAME_None;
};

/**
 * 카드 DataTable 행 구조체
 */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_CardDataRow : public FTableRowBase
{
	GENERATED_BODY()

	// ─── 1. 기본 식별 및 분류 (Identity & Classification) ─────────────────────

	/* 카드 고유 식별자 (예: "C_Strike", "C_Defend", "C_Bash") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	FName CardID;

	/* UI 인게임 표시 카드 명칭 (예: "타격", "수비", "강타") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	FText CardName;

	/* 카드 유형 (Attack, Skill, Power, Status, Curse) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	ECNF_CardType CardType = ECNF_CardType::Attack;

	/* 카드 희귀도 (Basic, Common, Uncommon, Rare) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	ECNF_CardRarity CardRarity = ECNF_CardRarity::Basic;

	/* 시전 필요 마나/에너지 수치 (0 ~ 3 에너지) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	int32 EnergyCost = 1;

	// ─── 2. 기본 전투 수치 & 효과 (Combat Stats & Effects) ────────────────────

	/* 기본 공격 대미지 수치 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	float BaseDamage = 0.f;

	/* 기본 방어도 획득 수치 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	float BaseBlock = 0.f;

	/* 시전 시 대상에게 부여할 약화(Weak) 지속 턴 수 (0이면 미부여) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	float ApplyWeak = 0.f;

	/* 시전 시 대상에게 부여할 취약(Vulnerable) 지속 턴 수 (0이면 미부여) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	float ApplyVulnerable = 0.f;

	/* 시전 시 대상에게 표식(Mark) 부여 여부 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	bool bApplyMark = false;

	/* 콤보 역할 (Starter: 표식/방어도, Finisher: 콤보 폭발) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	FName ComboRole;

	/* 턴 지속형 파워 버프 종류 (None이면 일반/즉시 발동형 파워) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Power")
	ECNF_TurnBuffEffect TurnBuffEffect = ECNF_TurnBuffEffect::None;

	/* 매 턴 적용할 파워 수치 (0이면 BaseDamage 또는 BaseBlock 수치 사용) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Power")
	float TurnBuffValue = 0.f;

	/* 카드 소멸 여부 (True 시 시전 후 소멸 덱으로 이동) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Flags")
	bool bExhaust = false;

	/* 휘발성 여부 (True 시 턴 종료 시 미시전 상태이면 소멸) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Flags")
	bool bEthereal = false;

	// ─── 3. 단일 행 카드 강화 보너스 (In-Place Upgrade Bonuses) ─────────────

	/* 강화 시 공격력 증가 보너스 (예: 3 -> 6 기본딜이 9로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeDamageBonus = 0.f;

	/* 강화 시 방어도 증가 보너스 (예: 3 -> 5 기본방어도가 8로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeBlockBonus = 0.f;

	/* 강화 시 약화(Weak) 부여 턴 수 증가 보너스 (예: 1 -> 약화 2턴이 3턴으로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeWeakBonus = 0.f;

	/* 강화 시 취약(Vulnerable) 부여 턴 수 증가 보너스 (예: 1 -> 취약 2턴이 3턴으로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeVulnerableBonus = 0.f;

	/* 강화 시 코스트 변화 보너스 (예: -1 -> 2코스트 카드가 1코스트로 감소) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	int32 UpgradeCostBonus = 0;

	/* 강화 시 매 턴 버프(악마화 등) 증가 보너스 (예: 1 -> 매 턴 힘 +2가 +3으로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeTurnBuffBonus = 0.f;

	/* 강화 시 설명 오버라이드 (비어있으면 기본 Description에 강화 수치가 자동 반영됨) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	FText UpgradedDescription;

	// ─── 4. 시각 및 음향 리소스 에셋 (Visual & Audio Assets) ─────────────────

	/* 카드 일러스트 아이콘 에셋 (비동기 로딩 최적화) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "4. Assets")
	TSoftObjectPtr<UTexture2D> CardIcon;

	/* 시전 나이아가라 이펙트 에셋 (비동기 로딩 최적화) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "4. Assets")
	TSoftObjectPtr<UNiagaraSystem> CardVFX;

	/* 시전 타격 오디오 에셋 (비동기 로딩 최적화) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "4. Assets")
	TSoftObjectPtr<USoundBase> CardSFX;

	/* 시전 캐릭터 몽타주 애니메이션 (비동기 로딩) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "4. Assets")
	TSoftObjectPtr<UAnimMontage> CastAnimation;

	// ─── 5. 어빌리티 클래스 및 설명문 (Ability & Description) ────────────────

	/* 시전 시 실제로 실행될 GAS GameplayAbility C++ 클래스 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "5. Ability")
	TSubclassOf<UCNF_Ability_CardBase> AbilityClass;

	/* 카드 툴팁 및 상세 설명 텍스트 ({dmg}, {block}, {weak}, {vuln}, {buff} 등 지원) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "5. Ability")
	FText Description;

	// ─── 6. 헬퍼 계산 및 ID 파싱 함수 (Helper Methods) ───────────────────────

	/* 강화 상태를 반영한 최종 데미지 계산 */
	float GetEffectiveDamage(bool bIsUpgraded) const
	{
		return BaseDamage + (bIsUpgraded ? UpgradeDamageBonus : 0.0f);
	}

	/* 강화 상태를 반영한 최종 방어도 계산 */
	float GetEffectiveBlock(bool bIsUpgraded) const
	{
		return BaseBlock + (bIsUpgraded ? UpgradeBlockBonus : 0.0f);
	}

	/* 강화 상태를 반영한 최종 약화 턴 수 계산 */
	float GetEffectiveWeak(bool bIsUpgraded) const
	{
		return ApplyWeak + (bIsUpgraded ? UpgradeWeakBonus : 0.0f);
	}

	/* 강화 상태를 반영한 최종 취약 턴 수 계산 */
	float GetEffectiveVulnerable(bool bIsUpgraded) const
	{
		return ApplyVulnerable + (bIsUpgraded ? UpgradeVulnerableBonus : 0.0f);
	}

	/* 강화 상태를 반영한 최종 코스트 계산 (최소 0코스트 안전 보장) */
	int32 GetEffectiveEnergyCost(bool bIsUpgraded) const
	{
		return FMath::Max(0, EnergyCost + (bIsUpgraded ? UpgradeCostBonus : 0));
	}

	/* 강화 상태를 반영한 최종 턴 버프 수치 계산 */
	float GetEffectiveTurnBuffValue(bool bIsUpgraded) const
	{
		return TurnBuffValue + (bIsUpgraded ? UpgradeTurnBuffBonus : 0.0f);
	}

	/* 강화 상태를 반영한 최종 카드 이름 (강화 시 "타격+" 형태로 표출) */
	FText GetEffectiveCardName(bool bIsUpgraded) const
	{
		if (bIsUpgraded)
		{
			return FText::Format(NSLOCTEXT("Card", "UpgradeNameFmt", "{0}+"), CardName);
		}
		return CardName;
	}

	/* 카드 ID(예: "C_Strike" 또는 "C_Strike+")에서 기본 ID와 강화 여부를 분리 파싱하는 정적 헬퍼 */
	static void ParseCardID(FName InCardID, FName& OutBaseCardID, bool& OutIsUpgraded)
	{
		const FString Str = InCardID.ToString();
		if (Str.EndsWith(TEXT("+")))
		{
			OutIsUpgraded = true;
			OutBaseCardID = FName(*Str.LeftChop(1));
		}
		else if (Str.EndsWith(TEXT("_Plus")))
		{
			OutIsUpgraded = true;
			OutBaseCardID = FName(*Str.LeftChop(5));
		}
		else
		{
			OutIsUpgraded = false;
			OutBaseCardID = InCardID;
		}
	}

	/* 기본 카드 ID를 강화 카드 ID("C_Strike+")로 변환하는 정적 헬퍼 */
	static FName MakeUpgradedCardID(FName BaseCardID)
	{
		FName CleanBaseID;
		bool bAlreadyUpgraded = false;
		ParseCardID(BaseCardID, CleanBaseID, bAlreadyUpgraded);
		return FName(*(CleanBaseID.ToString() + TEXT("+")));
	}
};
