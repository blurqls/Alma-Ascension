// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Tags/CNFGameplayTags.h"
#include "Subsystem/CNF_LocSubsystem.h"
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

// 턴 시작/종료 지속형 파워 버프 및 특수 장막 종류
UENUM(BlueprintType)
enum class ECNF_TurnBuffEffect : uint8
{
	None               UMETA(DisplayName = "없음"),
	ImmediateStrength  UMETA(DisplayName = "즉시 영구 힘 증가 (발화 등)"),
	ImmediateDexterity UMETA(DisplayName = "즉시 영구 민첩 증가 (발놀림 등)"),
	AddStrength        UMETA(DisplayName = "매 턴 시작 시 힘 증가 (악마화 등)"),
	AddDexterity       UMETA(DisplayName = "매 턴 시작 시 민첩 증가"),
	AddBlock           UMETA(DisplayName = "매 턴 종료 시 방어도 획득 (금속화 등)"),
	AddMana            UMETA(DisplayName = "매 턴 시작 시 추가 마나"),
	DrawExtraCards     UMETA(DisplayName = "매 턴 시작 시 추가 드로우 (기계학습 등)"),
	DamageAllEnemies   UMETA(DisplayName = "매 턴 시작 시 적 전체 피해 (유독가스 등)"),
	FlameBarrier       UMETA(DisplayName = "화염 장막 (피격 시 공격자에게 4(6) 반사 대미지)"),
	TempStrength       UMETA(DisplayName = "이번 턴 한정 임시 힘 (턴 종료 시 원래대로 회수)"),
	Barricade          UMETA(DisplayName = "바리케이드 (턴 시작 시 방어도 초기화 방지 및 영구 유지)"),
	FeelNoPain         UMETA(DisplayName = "무감각 (카드가 소멸할 때마다 방어도 +3(+4) 획득)")
};

// 상태이상/저주 카드 주입 위치 (손패, 버린 더미, 뽑을 덱)
UENUM(BlueprintType)
enum class ECNF_InjectDestination : uint8
{
	Hand        UMETA(DisplayName = "손패 (Hand)"),
	DiscardPile UMETA(DisplayName = "버림 더미 (Discard Pile)"),
	DrawPile    UMETA(DisplayName = "뽑을 덱 (Draw Pile)")
};

// [오르마 탑] 카드 마법 부여(인챈트) 17대 속성
UENUM(BlueprintType)
enum class ECNF_CardEnchantment : uint8
{
	None         UMETA(DisplayName = "없음"),
	Venom        UMETA(DisplayName = "독소 (Pollution - 중독/부식 틱 대미지 3)"),
	Sharp        UMETA(DisplayName = "날카로움 (Sharpness - 기본 공격력 +3)"),
	Reflex       UMETA(DisplayName = "기민 (Agility - 방어도 +3 추가)"),
	Omniscience  UMETA(DisplayName = "전지 (Swiftness/Innate - 첫 턴 무조건 드로우)"),
	Flex         UMETA(DisplayName = "유연 (Slither - 시전 시 카드 1장 드로우)"),
	Regrowth     UMETA(DisplayName = "재생 (Sprout - 시전 시 체력 2 회복)"),
	Tempest      UMETA(DisplayName = "광풍 (Whirlwind - 적 전체 범위 공격)"),
	Engraved     UMETA(DisplayName = "각인 (Stability/Retain - 턴 종료 손패 유지)"),
	Lightweight  UMETA(DisplayName = "경량 (Tailored - 마나 코스트 -1)"),
	Vitality     UMETA(DisplayName = "기혈 (Vigor - 다음 공격 대미지 +4)"),
	SoulAwaken   UMETA(DisplayName = "영혼 각성 (Soul Power - 적 처치 시 Max HP +2)"),
	Affluence    UMETA(DisplayName = "부유 (Opulence - 시전 시 골드 +10)"),
	ManaInfuse   UMETA(DisplayName = "마력 주입 (Infusion - 시전 시 마나 +1)"),
	Binding      UMETA(DisplayName = "구속 (Sticky - 약화 1턴 부여)"),
	Echo         UMETA(DisplayName = "잔상 (Duplicate - 복사본 1장 버린 더미 생성)"),
	OrmaEmber    UMETA(DisplayName = "오르마의 화염 (Tezcatlipoca's Ember - 적 전체 화상 5)"),
	Instinct     UMETA(DisplayName = "직관 (Instinct - 드로우 시 자동 0코스트 시전)")
};

// 특수 대미지 스케일링 규칙 종류 (완타, 몸통 박치기, 힘 배수, 소멸 수 비례, 잃은 체력 비례 등)
UENUM(BlueprintType)
enum class ECNF_DamageScalingType : uint8
{
	None                   UMETA(DisplayName = "기본 대미지 (Base + STR)"),
	CurrentBlock           UMETA(DisplayName = "현재 방어도 비례 (몸통 박치기 등)"),
	DeckKeywordCount       UMETA(DisplayName = "덱 내 키워드 카드 장수 비례 (완타 등)"),
	StrengthMultiplier     UMETA(DisplayName = "힘 스탯 N배 증폭 (대검 일격 등)"),
	TurnCardsPlayed        UMETA(DisplayName = "이번 턴 카드 사용 횟수 비례 (연쇄격 등)"),
	ExhaustPileCount       UMETA(DisplayName = "소멸 덱 카드 수당 대미지 증가"),
	MissingHealth          UMETA(DisplayName = "잃은 체력당 대미지 증가")
};

// 동적 코스트 변동 규칙 종류 (피에는 피, 콤보 연계 등)
UENUM(BlueprintType)
enum class ECNF_CostModifierType : uint8
{
	None                    UMETA(DisplayName = "고정 코스트 (기본)"),
	ReduceOnPlayerDamaged   UMETA(DisplayName = "전투 중 체력 피격 횟수당 코스트 감소 (피에는 피 등)"),
	ReduceOnCardsPlayedTurn UMETA(DisplayName = "이번 턴 사용한 카드 수당 코스트 감소")
};

// 특수 카드 콤보 연계 역할 종류 (드롭킥, 뒤꿈치 걸기, 표식 피니셔, 무장 강화, 돌진, 약점 포착, 아수라장, 악마의 피 등)
UENUM(BlueprintType)
enum class ECNF_ComboRole : uint8
{
	None            UMETA(DisplayName = "없음 (일반 카드)"),
	Dropkick        UMETA(DisplayName = "드롭킥 (취약 적 연계: +1 마나, +1 드로우)"),
	HeelHook        UMETA(DisplayName = "뒤꿈치 걸기 (약화 적 연계: +1 마나, +1 드로우)"),
	MarkFinisher    UMETA(DisplayName = "표식 피니셔 (표식 적 공격 시 대미지 2배 폭발 및 소모)"),
	MarkDetonation  UMETA(DisplayName = "표식 폭파 (표식 적 전체 폭파 대미지 및 표식 소모)"),
	Armaments       UMETA(DisplayName = "무장 강화 (손패 1장/전체 이번 전투 중 임시 강화)"),
	PowerThrough    UMETA(DisplayName = "돌진 (높은 방어도 획득 + 손패에 부상 카드 2장 추가 패널티)"),
	SpotWeakness    UMETA(DisplayName = "약점 포착 (적 공격 의도 시 이번 턴 한정 힘 +3(+4) 임시 획득)"),
	Havoc           UMETA(DisplayName = "아수라장 (덱 맨 위 카드를 비용 없이 무료 시전 후 소멸)"),
	FiendFire       UMETA(DisplayName = "악마의 피 (손패의 모든 카드를 소멸시키고 소멸한 카드 1장당 7(+3) 대미지 다단 타격)"),
	Reaper          UMETA(DisplayName = "사신의 낫 (모든 적 타격 및 막히지 않은 실제 체력 피해만큼 HP 회복)"),
	OniSoraizan     UMETA(DisplayName = "오니 소오라이잔 (귀창뢰참: 단일 타격 + 감전 1스택 부여)"),
	OniChisouDenpa  UMETA(DisplayName = "오니치소오 덴파 (귀지주전파: 적 전체 타격 + 감전 1스택 부여)"),
	OniSoraisen     UMETA(DisplayName = "오니 소오라이센 (귀쌍뢰섬: 감전 스택 비례 대미지 증폭 후 감전 소모)"),
	OniTsuiraimou   UMETA(DisplayName = "오니 츠이라이모오 (귀추뢰맹: 감전 대상 적 전체 필중 증폭 타격 후 감전 소모)")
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

	/* 🎭 카드 귀속 캐릭터 식별자 ("OA" = 1번 캐릭터 전용, "OB" = 2번 캐릭터 전용, "OC" = 3번 캐릭터 전용, "Common" / 빈값 = 공용) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	FName OwnerCharacterID = FName("OA");

	// ─── 2. 기본 전투 수치 & 효과 (Combat Stats & Effects) ────────────────────

	/* 기본 공격 대미지 수치 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	float BaseDamage = 0.f;

	/* 기본 타격 횟수 (1이면 단발, 2연타는 2, 3연타는 3) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	int32 HitCount = 1;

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

	/* 시전 시 대상 적의 힘(Strength) 영구 감소 수치 (0이면 미감소, 무장 해제 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	float ReduceTargetStrength = 0.f;

	/* 시전 시 플레이어 손패/덱에 생성하여 주입할 페널티/상태이상/저주 카드 ID (예: C_91_Wound, C_92_Dazed) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	FName InjectCardID;

	/* 시전 시 주입할 페널티/상태이상/저주 카드 개수 (0이면 미생성) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	int32 InjectCardCount = 0;

	/* 시전 시 주입할 페널티/상태이상/저주 카드가 들어갈 위치 (Hand, DiscardPile, DrawPile) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	ECNF_InjectDestination InjectDestination = ECNF_InjectDestination::Hand;

	/* 특수 콤보 연계 역할 (None: 없음, Dropkick: 취약연계, HeelHook: 약화연계, MarkFinisher: 표식2배, MarkDetonation: 표식폭발) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	ECNF_ComboRole ComboRole = ECNF_ComboRole::None;

	/* 턴 지속형 파워 버프 종류 (None이면 일반/즉시 발동형 파워) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Power")
	ECNF_TurnBuffEffect TurnBuffEffect = ECNF_TurnBuffEffect::None;

	/* 매 턴 적용할 파워 수치 (0이면 BaseDamage 또는 BaseBlock 수치 사용) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Power")
	float TurnBuffValue = 0.f;

	/* 특수 대미지 스케일링 공식 종류 (None: 일반, CurrentBlock: 방어도비례, DeckKeywordCount: 완타 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Scaling")
	ECNF_DamageScalingType ScalingType = ECNF_DamageScalingType::None;

	/* 스케일링 승수/계수 (예: 방어도 1.0배, 키워드 장당 2.0딜, 힘 3.0배) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Scaling")
	float ScaleMultiplier = 1.0f;

	/* 스케일링 대상 검색 키워드 (예: "Strike", "Defend" 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Scaling")
	FString ScaleKeyword = TEXT("");

	/* 시전 시 추가로 뽑을 카드 수 (0이면 드로우 없음) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	int32 DrawCardCount = 0;

	/* 시전 시 즉시 획득할 에너지/마나 수치 (0이면 획득 없음) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	int32 GainEnergy = 0;

	/* 시전 시 모든 생존 적을 대상으로 일괄 공격/디버프 적용 여부 (광역기) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	bool bTargetAllEnemies = false;

	/* 다단 타격 시 매 타격마다 무작위 생존 적을 타겟팅할지 여부 (부메랑 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats")
	bool bRandomEnemyTarget = false;

	/* 특수 코스트 변동 규칙 종류 (None: 고정, ReduceOnPlayerDamaged: 피격 시 할인 등) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|CostModifier")
	ECNF_CostModifierType CostModifierType = ECNF_CostModifierType::None;

	/* 코스트 1 감소에 필요한 조건 수치 (기본 1: 피격 1회당 -1 마나 할인) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|CostModifier")
	int32 CostModifierValue = 1;

	/* 카드 소멸 여부 (True 시 시전 후 소멸 덱으로 이동) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Flags")
	bool bExhaust = false;

	/* 휘발성 여부 (True 시 턴 종료 시 미시전 상태이면 소멸) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Flags")
	bool bEthereal = false;

	/* 시전 불가 여부 (True 또는 EnergyCost < 0 인 상태이상/저주 카드: 마나와 무관하게 사용 불가 및 X 표시) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Combat Stats|Flags")
	bool bUnplayable = false;

	// ─── 3. 단일 행 카드 강화 보너스 (In-Place Upgrade Bonuses) ─────────────

	/* 강화 시 공격력 증가 보너스 (예: 3 -> 6 기본딜이 9로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeDamageBonus = 0.f;

	/* 강화 시 타격 횟수 증가 보너스 (예: 1 -> 3연타 카드가 4연타로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	int32 UpgradeHitCountBonus = 0;

	/* 강화 시 방어도 증가 보너스 (예: 3 -> 5 기본방어도가 8로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeBlockBonus = 0.f;

	/* 강화 시 스케일링 계수 증가치 (예: 완타 장당 +2딜 -> +3딜) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeScaleMultiplierBonus = 0.f;

	/* 강화 시 드로우 장수 증가 보너스 (예: 1 -> 1장 드로우가 2장 드로우로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	int32 UpgradeDrawBonus = 0;

	/* 강화 시 마나/에너지 획득 증가 보너스 (예: 1 -> 2에너지가 3에너지로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	int32 UpgradeGainEnergyBonus = 0;

	/* 강화 시 약화(Weak) 부여 턴 수 증가 보너스 (예: 1 -> 약화 2턴이 3턴으로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeWeakBonus = 0.f;

	/* 강화 시 취약(Vulnerable) 부여 턴 수 증가 보너스 (예: 1 -> 취약 2턴이 3턴으로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeVulnerableBonus = 0.f;

	/* 강화 시 대상 적의 힘 감소 증가 보너스 (예: 2 -> 3으로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeReduceTargetStrengthBonus = 0.f;

	/* 강화 시 코스트 변화 보너스 (예: -1 -> 2코스트 카드가 1코스트로 감소) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	int32 UpgradeCostBonus = 0;

	/* 강화 시 매 턴 버프(악마화 등) 증가 보너스 (예: 1 -> 매 턴 힘 +2가 +3으로 증가) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	float UpgradeTurnBuffBonus = 0.f;

	/* 강화 시 설명 오버라이드 (비어있으면 기본 Description에 강화 수치가 자동 반영됨) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	FText UpgradedDescription;

	/* 횟수 제한 없는 무한 강화 허용 여부 (True 시 이미 강화되어 있어도 모닥불에서 계속 강화 가능 - 타오르는 일격) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Upgrade Bonus")
	bool bAllowInfiniteUpgrade = false;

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

	/* 강화 상태/레벨 및 인챈트(날카로움 등)를 반영한 최종 데미지 계산 (날카로움: +3) */
	float GetEffectiveDamage(int32 UpgradeLevel, ECNF_CardEnchantment InEnchantment = ECNF_CardEnchantment::None) const
	{
		float Dmg = BaseDamage + (UpgradeLevel > 0 ? (static_cast<float>(UpgradeLevel) * UpgradeDamageBonus) : 0.0f);

		const ECNF_CardEnchantment EffectiveEnc = (InEnchantment != ECNF_CardEnchantment::None) ? InEnchantment : Enchantment;
		if (EffectiveEnc == ECNF_CardEnchantment::Sharp || EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Sharp))
		{
			Dmg += 3.0f; // 🗡️ [날카로움]: 기본 공격력 +3
		}

		return Dmg;
	}

	float GetEffectiveDamage(bool bIsUpgraded, ECNF_CardEnchantment InEnchantment = ECNF_CardEnchantment::None) const
	{
		return GetEffectiveDamage(bIsUpgraded ? 1 : 0, InEnchantment);
	}

	/* 강화 상태를 반영한 최종 타격 횟수 계산 (최소 1회 보장) */
	int32 GetEffectiveHitCount(bool bIsUpgraded) const
	{
		return FMath::Max(1, HitCount + (bIsUpgraded ? UpgradeHitCountBonus : 0));
	}

	/* 강화 상태 및 인챈트(기민 등)를 반영한 최종 방어도 계산 (기민: +3) */
	float GetEffectiveBlock(int32 UpgradeLevel, ECNF_CardEnchantment InEnchantment = ECNF_CardEnchantment::None) const
	{
		float Blk = BaseBlock + (UpgradeLevel > 0 ? (static_cast<float>(UpgradeLevel) * UpgradeBlockBonus) : 0.0f);

		const ECNF_CardEnchantment EffectiveEnc = (InEnchantment != ECNF_CardEnchantment::None) ? InEnchantment : Enchantment;
		if (EffectiveEnc == ECNF_CardEnchantment::Reflex || EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Reflex))
		{
			Blk += 3.0f; // 🛡️ [기민]: 방어도 +3
		}

		return Blk;
	}

	float GetEffectiveBlock(bool bIsUpgraded, ECNF_CardEnchantment InEnchantment = ECNF_CardEnchantment::None) const
	{
		return GetEffectiveBlock(bIsUpgraded ? 1 : 0, InEnchantment);
	}

	/* 강화 상태 및 인챈트(구속 등)를 반영한 최종 약화 턴 수 계산 (구속: +1) */
	float GetEffectiveWeak(int32 UpgradeLevel, ECNF_CardEnchantment InEnchantment = ECNF_CardEnchantment::None) const
	{
		float WeakVal = ApplyWeak + (UpgradeLevel > 0 ? (static_cast<float>(UpgradeLevel) * UpgradeWeakBonus) : 0.0f);

		const ECNF_CardEnchantment EffectiveEnc = (InEnchantment != ECNF_CardEnchantment::None) ? InEnchantment : Enchantment;
		if (EffectiveEnc == ECNF_CardEnchantment::Binding || EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Binding))
		{
			WeakVal += 1.0f; // 🕸️ [구속]: 약화 +1턴
		}

		return WeakVal;
	}

	float GetEffectiveWeak(bool bIsUpgraded, ECNF_CardEnchantment InEnchantment = ECNF_CardEnchantment::None) const
	{
		return GetEffectiveWeak(bIsUpgraded ? 1 : 0, InEnchantment);
	}

	/* 강화 상태를 반영한 최종 취약 턴 수 계산 */
	float GetEffectiveVulnerable(bool bIsUpgraded) const
	{
		return ApplyVulnerable + (bIsUpgraded ? UpgradeVulnerableBonus : 0.0f);
	}

	/* 강화 상태를 반영한 최종 대상 힘 감소 수치 계산 */
	float GetEffectiveReduceTargetStrength(bool bIsUpgraded) const
	{
		return ReduceTargetStrength + (bIsUpgraded ? UpgradeReduceTargetStrengthBonus : 0.0f);
	}

	/* 강화 및 동적 할인/인챈트(경량 등)를 반영한 최종 코스트 계산 (경량: -1, 최소 0코스트 안전 보장) */
	int32 GetEffectiveEnergyCost(bool bIsUpgraded, int32 TimesDamaged = 0, int32 TurnCardsPlayed = 0, ECNF_CardEnchantment InEnchantment = ECNF_CardEnchantment::None) const
	{
		int32 Cost = EnergyCost + (bIsUpgraded ? UpgradeCostBonus : 0);

		const ECNF_CardEnchantment EffectiveEnc = (InEnchantment != ECNF_CardEnchantment::None) ? InEnchantment : Enchantment;
		if (EffectiveEnc == ECNF_CardEnchantment::Lightweight || EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Lightweight))
		{
			Cost -= 1; // 💡 [경량]: 마나 코스트 -1
		}

		if (CostModifierType == ECNF_CostModifierType::ReduceOnPlayerDamaged && CostModifierValue > 0)
		{
			const int32 Discount = TimesDamaged / CostModifierValue;
			Cost -= Discount;
		}
		else if (CostModifierType == ECNF_CostModifierType::ReduceOnCardsPlayedTurn && CostModifierValue > 0)
		{
			const int32 Discount = TurnCardsPlayed / CostModifierValue;
			Cost -= Discount;
		}
		return FMath::Max(0, Cost);
	}

	/* 시전 불가 여부 체크 (bUnplayable 플래그가 true이거나 기본/강화 코스트가 0 미만(-1 등)인 상태이상/저주 카드) */
	bool IsUnplayable(bool bIsUpgraded = false, int32 TimesDamaged = 0, int32 TurnCardsPlayed = 0, ECNF_CardEnchantment InEnchantment = ECNF_CardEnchantment::None) const
	{
		const int32 RawCost = EnergyCost + (bIsUpgraded ? UpgradeCostBonus : 0);
		return bUnplayable || RawCost < 0;
	}

	/* 강화 상태를 반영한 최종 카드 드로우 장수 계산 */
	int32 GetEffectiveDrawCount(bool bIsUpgraded) const
	{
		return FMath::Max(0, DrawCardCount + (bIsUpgraded ? UpgradeDrawBonus : 0));
	}

	/* 강화 상태를 반영한 최종 마나/에너지 획득 수치 계산 */
	int32 GetEffectiveGainEnergy(bool bIsUpgraded) const
	{
		return FMath::Max(0, GainEnergy + (bIsUpgraded ? UpgradeGainEnergyBonus : 0));
	}

	/* 강화 상태를 반영한 최종 턴 버프 수치 계산 */
	float GetEffectiveTurnBuffValue(bool bIsUpgraded) const
	{
		return TurnBuffValue + (bIsUpgraded ? UpgradeTurnBuffBonus : 0.0f);
	}

	/* 강화 상태를 반영한 최종 스케일링 계수 계산 */
	float GetEffectiveScaleMultiplier(bool bIsUpgraded) const
	{
		return ScaleMultiplier + (bIsUpgraded ? UpgradeScaleMultiplierBonus : 0.0f);
	}

	/* ⭐️ 카드 마법 부여(인챈트) 속성 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	ECNF_CardEnchantment Enchantment = ECNF_CardEnchantment::None;

	/* ⭐️ 카드 마법 부여(인챈트) GameplayTag 컨테이너 (예: Enchantment.Venom, Enchantment.Engraved 등 중복 부여 지원) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity|Enchantment")
	FGameplayTagContainer EnchantmentTags;

	/* ⭐️ 카드 인챈트 아이콘 커스텀 텍스처 (UI UImage 표시용) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "4. Assets")
	TSoftObjectPtr<UTexture2D> CustomEnchantmentIcon;

	/* 🤖 AI 보정모드 옵션 활성화 시 교체 렌더링될 커스텀 카드 일러스트 이미지 에셋 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "4. Assets")
	TSoftObjectPtr<UTexture2D> AICorrectionCardImage;

	static FText GetEnchantmentTagText(const FGameplayTag& Tag)
	{
		const FName TagName = Tag.GetTagName();
		if (TagName == FName("Enchantment.Venom"))       return CNFLOC("Ench.Venom", "[독소]");
		if (TagName == FName("Enchantment.Sharp"))       return CNFLOC("Ench.Sharp", "[날카로움]");
		if (TagName == FName("Enchantment.Reflex"))      return CNFLOC("Ench.Reflex", "[기민]");
		if (TagName == FName("Enchantment.Omniscience")) return CNFLOC("Ench.Omniscience", "[전지]");
		if (TagName == FName("Enchantment.Flex"))        return CNFLOC("Ench.Flex", "[유연]");
		if (TagName == FName("Enchantment.Regrowth"))    return CNFLOC("Ench.Regrowth", "[재생]");
		if (TagName == FName("Enchantment.Tempest"))     return CNFLOC("Ench.Tempest", "[광풍]");
		if (TagName == FName("Enchantment.Engraved"))    return CNFLOC("Ench.Engraved", "[각인]");
		if (TagName == FName("Enchantment.Lightweight")) return CNFLOC("Ench.Lightweight", "[경량]");
		if (TagName == FName("Enchantment.Vitality"))    return CNFLOC("Ench.Vitality", "[기혈]");
		if (TagName == FName("Enchantment.SoulAwaken"))  return CNFLOC("Ench.SoulAwaken", "[영혼 각성]");
		if (TagName == FName("Enchantment.Affluence"))   return CNFLOC("Ench.Affluence", "[부유]");
		if (TagName == FName("Enchantment.ManaInfuse"))  return CNFLOC("Ench.ManaInfuse", "[마력 주입]");
		if (TagName == FName("Enchantment.Binding"))     return CNFLOC("Ench.Binding", "[구속]");
		if (TagName == FName("Enchantment.Echo"))        return CNFLOC("Ench.Echo", "[잔상]");
		if (TagName == FName("Enchantment.OrmaEmber"))   return CNFLOC("Ench.OrmaEmber", "[오르마의 화염]");
		if (TagName == FName("Enchantment.Instinct"))    return CNFLOC("Ench.Instinct", "[직관]");

		return FText::FromString(FString::Printf(TEXT("[%s]"), *Tag.ToString()));
	}

	static FText GetEnchantmentText(ECNF_CardEnchantment Enchantment)
	{
		switch (Enchantment)
		{
		case ECNF_CardEnchantment::Venom:       return CNFLOC("Ench.Venom", "[독소]");
		case ECNF_CardEnchantment::Sharp:       return CNFLOC("Ench.Sharp", "[날카로움]");
		case ECNF_CardEnchantment::Reflex:      return CNFLOC("Ench.Reflex", "[기민]");
		case ECNF_CardEnchantment::Omniscience: return CNFLOC("Ench.Omniscience", "[전지]");
		case ECNF_CardEnchantment::Flex:        return CNFLOC("Ench.Flex", "[유연]");
		case ECNF_CardEnchantment::Regrowth:    return CNFLOC("Ench.Regrowth", "[재생]");
		case ECNF_CardEnchantment::Tempest:     return CNFLOC("Ench.Tempest", "[광풍]");
		case ECNF_CardEnchantment::Engraved:    return CNFLOC("Ench.Engraved", "[각인]");
		case ECNF_CardEnchantment::Lightweight: return CNFLOC("Ench.Lightweight", "[경량]");
		case ECNF_CardEnchantment::Vitality:    return CNFLOC("Ench.Vitality", "[기혈]");
		case ECNF_CardEnchantment::SoulAwaken:  return CNFLOC("Ench.SoulAwaken", "[영혼 각성]");
		case ECNF_CardEnchantment::Affluence:   return CNFLOC("Ench.Affluence", "[부유]");
		case ECNF_CardEnchantment::ManaInfuse:  return CNFLOC("Ench.ManaInfuse", "[마력 주입]");
		case ECNF_CardEnchantment::Binding:     return CNFLOC("Ench.Binding", "[구속]");
		case ECNF_CardEnchantment::Echo:        return CNFLOC("Ench.Echo", "[잔상]");
		case ECNF_CardEnchantment::OrmaEmber:   return CNFLOC("Ench.OrmaEmber", "[오르마의 화염]");
		case ECNF_CardEnchantment::Instinct:    return CNFLOC("Ench.Instinct", "[직관]");
		default:                                return FText::GetEmpty();
		}
	}

	/* 마법 부여(인챈트)별 17대 디폴트 아이콘 텍스처 에셋 정적 로드 헬퍼 (/Game/Art/Icons/Inchant_Icons/) */
	static UTexture2D* GetDefaultEnchantmentIcon(ECNF_CardEnchantment Enchantment)
	{
		if (Enchantment == ECNF_CardEnchantment::None)
		{
			return nullptr;
		}

		FString IconName;
		switch (Enchantment)
		{
		case ECNF_CardEnchantment::Venom:       IconName = TEXT("Venom_Icon"); break;
		case ECNF_CardEnchantment::Sharp:       IconName = TEXT("Sharp_Icon"); break;
		case ECNF_CardEnchantment::Reflex:      IconName = TEXT("Reflex_Icon"); break;
		case ECNF_CardEnchantment::Omniscience: IconName = TEXT("Omniscience_Icon"); break;
		case ECNF_CardEnchantment::Flex:        IconName = TEXT("Flex_Icon"); break;
		case ECNF_CardEnchantment::Regrowth:    IconName = TEXT("Regrowth_Icon"); break;
		case ECNF_CardEnchantment::Tempest:     IconName = TEXT("Tempest_Icon"); break;
		case ECNF_CardEnchantment::Engraved:    IconName = TEXT("Engraved_Icon"); break;
		case ECNF_CardEnchantment::Lightweight: IconName = TEXT("Lightweight_Icon"); break;
		case ECNF_CardEnchantment::Vitality:    IconName = TEXT("Vitality_Icon"); break;
		case ECNF_CardEnchantment::SoulAwaken:  IconName = TEXT("SoulAwaken_Icon"); break;
		case ECNF_CardEnchantment::Affluence:   IconName = TEXT("Affluence_Icon"); break;
		case ECNF_CardEnchantment::ManaInfuse:  IconName = TEXT("ManaInfuse_Icon"); break;
		case ECNF_CardEnchantment::Binding:     IconName = TEXT("Binding_Icon"); break;
		case ECNF_CardEnchantment::Echo:        IconName = TEXT("Echo_Icon"); break;
		case ECNF_CardEnchantment::OrmaEmber:   IconName = TEXT("OrmaEmber_Icon"); break;
		case ECNF_CardEnchantment::Instinct:    IconName = TEXT("Instinct_Icon"); break;
		default:                                return nullptr;
		}

		static TMap<ECNF_CardEnchantment, TWeakObjectPtr<UTexture2D>> CachedEnchantmentIcons;
		if (TWeakObjectPtr<UTexture2D>* Found = CachedEnchantmentIcons.Find(Enchantment))
		{
			if (Found->IsValid())
			{
				return Found->Get();
			}
		}

		const FString AssetPath = FString::Printf(TEXT("/Game/Art/Icons/Inchant_Icons/%s.%s"), *IconName, *IconName);
		UTexture2D* LoadedTex = Cast<UTexture2D>(StaticLoadObject(UTexture2D::StaticClass(), nullptr, *AssetPath));
		if (LoadedTex)
		{
			CachedEnchantmentIcons.Add(Enchantment, LoadedTex);
		}
		return LoadedTex;
	}

	/* ⭐️ 인챈트 속성별 카드 유형(공격/방어/전체) 호환성 검증 정적 헬퍼 (카드 1장당 1개 인챈트 및 유형 호환 보장) */
	static bool IsEnchantmentCompatibleWithCard(ECNF_CardEnchantment Enchantment, ECNF_CardType CardType)
	{
		if (Enchantment == ECNF_CardEnchantment::None)
		{
			return true;
		}

		switch (Enchantment)
		{
		// 🗡️ 공격 카드 전용 (Attack Cards Only)
		case ECNF_CardEnchantment::Sharp:       // 날카로움 (기본 공격력 +3)
		case ECNF_CardEnchantment::Venom:       // 독소 (중독 3)
		case ECNF_CardEnchantment::Tempest:     // 광풍 (적 전체 타격)
		case ECNF_CardEnchantment::OrmaEmber:   // 오르마의 화염 (적 전체 5 대미지)
		case ECNF_CardEnchantment::Vitality:    // 기혈 (다음 공격 대미지 +4)
			return (CardType == ECNF_CardType::Attack);

		// 🛡️ 스킬 / 방어 카드 전용 (Skill Cards Only)
		case ECNF_CardEnchantment::Reflex:      // 기민 (방어도 +3)
		case ECNF_CardEnchantment::Binding:     // 구속 (약화 1턴)
			return (CardType == ECNF_CardType::Skill);

		// 🍃 공용 (Attack, Skill, Power)
		case ECNF_CardEnchantment::Omniscience: // 전지 (첫 턴 무조건 드로우)
		case ECNF_CardEnchantment::Flex:        // 유연 (카드 1장 드로우)
		case ECNF_CardEnchantment::Regrowth:    // 재생 (체력 2 회복)
		case ECNF_CardEnchantment::Engraved:    // 각인 (손패 유지)
		case ECNF_CardEnchantment::Lightweight: // 경량 (마나 -1)
		case ECNF_CardEnchantment::SoulAwaken:  // 영혼 각성 (Max HP +2)
		case ECNF_CardEnchantment::Affluence:   // 부유 (골드 +10)
		case ECNF_CardEnchantment::ManaInfuse:  // 마력 주입 (마나 +1)
		case ECNF_CardEnchantment::Echo:        // 잔상 (복사본 1장 버린 더미)
		case ECNF_CardEnchantment::Instinct:    // 직관 (0코스트 자동 시전)
		default:
			return (CardType == ECNF_CardType::Attack || CardType == ECNF_CardType::Skill || CardType == ECNF_CardType::Power);
		}
	}

	FText GetEffectiveCardName(int32 UpgradeLevel) const
	{
		FText BaseName = CardName;
		if (UpgradeLevel > 1)
		{
			BaseName = FText::Format(NSLOCTEXT("Card", "MultiUpgradeNameFmt", "{0}+{1}"), CardName, FText::AsNumber(UpgradeLevel));
		}
		else if (UpgradeLevel == 1)
		{
			BaseName = FText::Format(NSLOCTEXT("Card", "UpgradeNameFmt", "{0}+"), CardName);
		}

		if (!EnchantmentTags.IsEmpty())
		{
			FString EncCombine;
			for (const FGameplayTag& Tag : EnchantmentTags)
			{
				EncCombine += GetEnchantmentTagText(Tag).ToString() + TEXT(" ");
			}
			return FText::FromString(FString::Printf(TEXT("%s%s"), *EncCombine, *BaseName.ToString()));
		}
		else if (Enchantment != ECNF_CardEnchantment::None)
		{
			FString EncStr = GetEnchantmentText(Enchantment).ToString();
			return FText::FromString(FString::Printf(TEXT("%s %s"), *EncStr, *BaseName.ToString()));
		}

		return BaseName;
	}

	FText GetBaseCardNameWithUpgrade(int32 UpgradeLevel) const
	{
		if (UpgradeLevel > 1)
		{
			return FText::Format(NSLOCTEXT("Card", "MultiUpgradeNameFmt", "{0}+{1}"), CardName, FText::AsNumber(UpgradeLevel));
		}
		else if (UpgradeLevel == 1)
		{
			return FText::Format(NSLOCTEXT("Card", "UpgradeNameFmt", "{0}+"), CardName);
		}
		return CardName;
	}

	FText GetBaseCardNameWithUpgrade(bool bIsUpgraded) const
	{
		return GetBaseCardNameWithUpgrade(bIsUpgraded ? 1 : 0);
	}

	FText GetEffectiveCardName(bool bIsUpgraded) const
	{
		return GetEffectiveCardName(bIsUpgraded ? 1 : 0);
	}

	/* 카드 ID에서 인챈트(마법 부여) 속성을 파싱하는 정적 헬퍼 */
	static ECNF_CardEnchantment ParseEnchantmentFromCardID(FName InCardID)
	{
		const FString Str = InCardID.ToString();
		const FString EncPrefix = TEXT("_Enc_");
		const int32 EncIdx = Str.Find(EncPrefix, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
		if (EncIdx == INDEX_NONE)
		{
			return ECNF_CardEnchantment::None;
		}

		const FString EncName = Str.Mid(EncIdx + EncPrefix.Len());
		if (EncName.IsNumeric())
		{
			return static_cast<ECNF_CardEnchantment>(FCString::Atoi(*EncName));
		}

		const UEnum* EnumPtr = StaticEnum<ECNF_CardEnchantment>();
		if (EnumPtr)
		{
			for (int32 i = 0; i < EnumPtr->NumEnums(); ++i)
			{
				if (EnumPtr->GetNameStringByIndex(i).Equals(EncName, ESearchCase::IgnoreCase))
				{
					return static_cast<ECNF_CardEnchantment>(EnumPtr->GetValueByIndex(i));
				}
			}
		}

		return ECNF_CardEnchantment::None;
	}

	/* 마법 부여가 적용된 카드 ID 생성 정적 헬퍼 (예: Card_Strike -> Card_Strike_Enc_Venom) */
	static FName MakeEnchantedCardID(FName InCardID, ECNF_CardEnchantment Enchantment)
	{
		if (Enchantment == ECNF_CardEnchantment::None || InCardID.IsNone())
		{
			return InCardID;
		}

		const FString Str = InCardID.ToString();
		const FString EncPrefix = TEXT("_Enc_");
		const int32 EncIdx = Str.Find(EncPrefix, ESearchCase::IgnoreCase, ESearchDir::FromEnd);

		FString CleanID = Str;
		if (EncIdx != INDEX_NONE)
		{
			CleanID = Str.Left(EncIdx);
		}

		const UEnum* EnumPtr = StaticEnum<ECNF_CardEnchantment>();
		if (EnumPtr)
		{
			const FString EncEnumStr = EnumPtr->GetNameStringByValue((int64)Enchantment);
			if (!EncEnumStr.IsEmpty())
			{
				return FName(*(CleanID + EncPrefix + EncEnumStr));
			}
		}

		return FName(*(CleanID + FString::Printf(TEXT("_Enc_%d"), (int32)Enchantment)));
	}

	/* 카드 ID에서 기본 ID, 강화 여부, 강화 레벨, 인챈트 속성을 분리 파싱하는 정적 헬퍼 */
	static void ParseCardID(FName InCardID, FName& OutBaseCardID, bool& OutIsUpgraded, int32& OutUpgradeLevel, ECNF_CardEnchantment& OutEnchantment)
	{
		OutEnchantment = ParseEnchantmentFromCardID(InCardID);

		FString Str = InCardID.ToString();
		const FString EncPrefix = TEXT("_Enc_");
		const int32 EncIdx = Str.Find(EncPrefix, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
		if (EncIdx != INDEX_NONE)
		{
			Str = Str.Left(EncIdx);
		}

		// 1. "+" 기반 파싱 (예: "C_Strike+", "C_SearingBlow+2")
		int32 PlusIdx = INDEX_NONE;
		if (Str.FindLastChar(TEXT('+'), PlusIdx))
		{
			OutIsUpgraded = true;
			OutBaseCardID = FName(*Str.Left(PlusIdx));
			const FString LevelStr = Str.Mid(PlusIdx + 1);
			OutUpgradeLevel = LevelStr.IsEmpty() ? 1 : FMath::Max(1, FCString::Atoi(*LevelStr));
			return;
		}

		// 2. "_Plus" 기반 파싱 (예: "C_Strike_Plus", "C_SearingBlow_Plus3")
		const FString PlusPrefix = TEXT("_Plus");
		const int32 PlusPos = Str.Find(PlusPrefix, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
		if (PlusPos != INDEX_NONE)
		{
			OutIsUpgraded = true;
			OutBaseCardID = FName(*Str.Left(PlusPos));
			const FString LevelStr = Str.Mid(PlusPos + PlusPrefix.Len());
			OutUpgradeLevel = LevelStr.IsEmpty() ? 1 : FMath::Max(1, FCString::Atoi(*LevelStr));
			return;
		}

		OutIsUpgraded = false;
		OutUpgradeLevel = 0;
		OutBaseCardID = FName(*Str);
	}

	static void ParseCardID(FName InCardID, FName& OutBaseCardID, bool& OutIsUpgraded, int32& OutUpgradeLevel)
	{
		ECNF_CardEnchantment DummyEnc = ECNF_CardEnchantment::None;
		ParseCardID(InCardID, OutBaseCardID, OutIsUpgraded, OutUpgradeLevel, DummyEnc);
	}

	static void ParseCardID(FName InCardID, FName& OutBaseCardID, bool& OutIsUpgraded)
	{
		int32 Level = 0;
		ParseCardID(InCardID, OutBaseCardID, OutIsUpgraded, Level);
	}

	/* 다음 강화 단계의 카드 ID를 생성하는 헬퍼 (예: C_SearingBlow -> C_SearingBlow+, C_SearingBlow+ -> C_SearingBlow+2) */
	static FName MakeUpgradedCardID(FName InCardID)
	{
		FName CleanBaseID;
		bool bAlreadyUpgraded = false;
		int32 CurrentLevel = 0;
		ECNF_CardEnchantment ExistingEnc = ECNF_CardEnchantment::None;
		ParseCardID(InCardID, CleanBaseID, bAlreadyUpgraded, CurrentLevel, ExistingEnc);

		const int32 NextLevel = CurrentLevel + 1;
		FString UpgradedStr = CleanBaseID.ToString();
		if (NextLevel <= 1)
		{
			UpgradedStr += TEXT("+");
		}
		else
		{
			UpgradedStr += FString::Printf(TEXT("+%d"), NextLevel);
		}

		if (ExistingEnc != ECNF_CardEnchantment::None)
		{
			return MakeEnchantedCardID(FName(*UpgradedStr), ExistingEnc);
		}
		return FName(*UpgradedStr);
	}

	/* 🎭 현재 선택된 캐릭터(OA, OB, OC) 및 공용 카드의 출현 호환성 검증 정적 헬퍼 */
	static bool IsCardMatchingCharacter(FName InCardID, FName InSelectedCharacterID, const FCNF_CardDataRow* InRow = nullptr)
	{
		const FString CardStr = InCardID.ToString().ToUpper();
		const FString CharStr = InSelectedCharacterID.IsNone() ? TEXT("OA") : InSelectedCharacterID.ToString().ToUpper();

		// 1. Row에 OwnerCharacterID가 명시되어 있는 경우 최우선 검증!
		if (InRow && !InRow->OwnerCharacterID.IsNone())
		{
			const FString OwnerStr = InRow->OwnerCharacterID.ToString().ToUpper();
			if (OwnerStr.Equals(TEXT("COMMON")) || OwnerStr.Equals(TEXT("NEUTRAL")) || OwnerStr.Equals(TEXT("ALL")) || OwnerStr.Equals(TEXT("NONE")))
			{
				return true;
			}

			// OwnerCharacterID가 "OA", "OB", "OC" 등일 경우 선택된 캐릭터와 호환될 때만 true!
			if (CharStr.Contains(OwnerStr) || OwnerStr.Contains(CharStr))
			{
				return true;
			}
			return false;
		}

		// 2. CardID 문자열 내 접두사/키워드 검증 (OA_, OB_, OC_ / _OA_, _OB_, _OC_)
		const bool bIsOA = CardStr.StartsWith(TEXT("OA_")) || CardStr.Contains(TEXT("_OA_")) || CardStr.StartsWith(TEXT("OA"));
		const bool bIsOB = CardStr.StartsWith(TEXT("OB_")) || CardStr.Contains(TEXT("_OB_")) || CardStr.StartsWith(TEXT("OB"));
		const bool bIsOC = CardStr.StartsWith(TEXT("OC_")) || CardStr.Contains(TEXT("_OC_")) || CardStr.StartsWith(TEXT("OC"));

		// 특정 캐릭터 키워드가 없는 카드는 모든 캐릭터 공용(Common) 카드로 판정!
		if (!bIsOA && !bIsOB && !bIsOC)
		{
			return true;
		}

		if (CharStr.Contains(TEXT("OA")) || CharStr.Equals(TEXT("HERO1")) || CharStr.Equals(TEXT("OPERATIVEA"))) return bIsOA;
		if (CharStr.Contains(TEXT("OB")) || CharStr.Equals(TEXT("HERO2")) || CharStr.Equals(TEXT("OPERATIVEB"))) return bIsOB;
		if (CharStr.Contains(TEXT("OC")) || CharStr.Equals(TEXT("HERO3")) || CharStr.Equals(TEXT("OPERATIVEC"))) return bIsOC;

		return true;
	}
};
