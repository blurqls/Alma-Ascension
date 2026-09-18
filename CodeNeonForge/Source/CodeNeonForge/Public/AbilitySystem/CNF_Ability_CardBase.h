// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Engine/DataTable.h"
#include "Data/CNF_CardDataRow.h"
#include "CNF_Ability_CardBase.generated.h"

UCLASS(Abstract, BlueprintType, Blueprintable)
class CODENEONFORGE_API UCNF_Ability_CardBase : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UCNF_Ability_CardBase();

	/* 시전되는 카드의 DataTable 행 데이터 전체. 여러 카드가 같은 어빌리티 블루프린트(예: 기본 공격)를
	 * 공유할 수 있도록, 카드마다 새로 만들 필요 없이 시전 직전에 SetCardData()로 주입됩니다. */
	UPROPERTY(BlueprintReadOnly, Category = "Card")
	FCNF_CardDataRow CurrentCardData;

	/* Server_PlayCardAbility_Implementation이 실제 시전 직전에 호출하여 이 어빌리티 인스턴스에
	 * 해당 카드의 실제 수치(BaseDamage, EnergyCost, ComboRole, bExhaust, bEthereal 등)를 채워 넣습니다. */
	void SetCardData(const FCNF_CardDataRow& InRow);

	/* ⭐️ 손패가 아닌 덱/외부 트리거(예: Havoc 아수라장)로 시전된 경우 커밋 전 취소 시 손패 롤백을 건너뛰는 플래그 */
	UPROPERTY(BlueprintReadWrite, Category = "Card")
	bool bBypassHandRollback = false;

	// 마나 차감 적용 GameplayEffect (GE_ManaCost). SetByCaller "Data.ManaCost" 사용.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Card")
	TSubclassOf<UGameplayEffect> ManaCostEffectClass;

	// UGameplayAbility overrides
	virtual bool CanActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr,
		const FGameplayTagContainer* TargetTags = nullptr,
		OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual bool CommitAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		OUT FGameplayTagContainer* OptionalRelevantTags = nullptr) override;

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

protected:
	// ─── 공통 헬퍼 메서드군 (Clean Architecture) ──────────────────────────

	/* 월드 내 배틀 매니저 조회 */
	class ACNF_BattleManager* GetBattleManager() const;

	/* 시전자 캐릭터 / ASC / 덱 컴포넌트 조회 */
	class ACNF_CharacterBase* GetCasterCharacter() const;
	class UAbilitySystemComponent* GetCasterASC() const;
	class UCNF_DeckComponent* GetCasterDeckComponent() const;

	/* 시전 애니메이션 및 VFX, SFX 일괄 재생 */
	void PlayCardCastMontage() const;
	void PlayCardEffects(const FVector& Location);

	/* CardType이 Attack인 카드가 실제로 데미지를 적용할 때(0데미지 포함) ApplyDamageToTarget에서 호출한다.
	   한 번의 카드 시전(Activation)당 한 번만 재생되도록 내부에서 자체적으로 가드한다. */
	void PlayAttackAnimationOnce();

	/* 생존 적 목록 조회 */
	TArray<class ACNF_CharacterBase*> GetAliveEnemies() const;

	/* 공격 대상 캐릭터 목록 수집 (단일 / 광역 / 무작위) */
	TArray<class ACNF_CharacterBase*> ResolveTargetEnemies(
		const FGameplayEventData* TriggerEventData,
		bool bTargetAll,
		class ACNF_CharacterBase*& OutPrimaryTarget) const;

	/* 대상에게 실질 대미지 적용 및 막히지 않은 실제 체력 피해량 반환 (GE 또는 C++ 공식 연산) */
	float ApplyDamageToTarget(
		class ACNF_CharacterBase* TargetChar,
		float InDamage,
		TSubclassOf<UGameplayEffect> DamageEffectClass = nullptr);

	/* 시전자에게 방어도 획득 적용 (BaseBlock + Dexterity) */
	void ApplyBlockToSelf(
		float InBlock,
		TSubclassOf<UGameplayEffect> BlockEffectClass = nullptr);

	/* 시전자 손패 드로우 */
	void ApplyDrawCards(int32 Count);

	/* 시전자 에너지/마나 충전 */
	void ApplyGainEnergy(int32 EnergyAmount);

	/* 대상에게 약화/취약/표식 및 힘 감소 디버프 적용 (단일) */
	void ApplyDebuffsToTarget(
		class ACNF_CharacterBase* TargetChar,
		float WeakDuration,
		float VulnDuration,
		bool bApplyMark = false,
		float ReduceStrength = 0.0f);

	/* 대상의 현재 감전(Shock) 스택 수 반환 */
	float GetTargetShockStacks(class ACNF_CharacterBase* TargetChar) const;

	/* 대상에게 감전(Shock) 스택 추가 (+1 또는 지정 스택) */
	void ApplyShockToTarget(class ACNF_CharacterBase* TargetChar, float AddStacks = 1.0f);

	/* 대상의 감전(Shock) 스택을 모두 소모(0 초기화) */
	void ConsumeShockFromTarget(class ACNF_CharacterBase* TargetChar);

	/* 모든 생존 적에게 약화/취약 광역 부여 */
	void ApplyDebuffsToAllEnemies(
		float WeakDuration,
		float VulnDuration);

	/* 공통 페이로드 일괄 적용 (방어도 + 드로우 + 마나 + 약화/취약/표식) */
	void ApplyCommonCardPayload(
		class ACNF_CharacterBase* PrimaryTarget,
		bool bIsUpgraded);

	/* ⭐️ 카드 인챈트(마법 부여) 17종 트리거 일괄 실행 */
	void ExecuteCardEnchantmentEffects(class ACNF_CharacterBase* PrimaryTarget);

	/* ⭐️ 이번 활성화에서 CommitAbility가 성공적으로 통과했는지 여부 (원자성 롤백 추적용) */
	bool bAbilityCommitted = false;

private:
	bool bAttackAnimationPlayedThisActivation = false;

	/* 공격 카드고, 시전자에게 실제로 AttackSequence + Notify가 걸려있어서 이펙트/피격 반영을 타격시점까지 지연시켜도 안전한지 여부. 
	 * false면(폴백 없음) 즉시 반영해야 Notify 누락으로 인한 이펙트 유실/체력바 미갱신을 막을 수 있다. */
	bool CanDeferAttackEffects() const;

	/* 지연 VFX/SFX 스폰 (모션과 효과 반영 시점에 간격이 존재하는 경우) */
	void SpawnCardEffectsAt(const FVector& Location) const;

	/* 지연 카메라 쉐이킹을 대기열에 등록 (모션과 카메라 효과 시점에 간격이 존재하는 경우) */
	void QueueCameraShake(float Intensity);

	/* 실제 카메라 쉐이킹 실행 (QueueCameraShake의 큐잉을 거친 뒤 HandleAttackImpact에서 호출되거나, 즉시 호출됨) */
	void TriggerCameraShakeNow(float Intensity) const;

	/* 캐스터의 공격 모션 타격 시점(OnAttackImpact)에 호출되어, 대기열에 있는 이펙트/피격/카메라 쉐이킹을 일괄 반영한다. */
	void HandleAttackImpact();

	TArray<FVector> PendingEffectLocations;
	TArray<TWeakObjectPtr<class ACNF_CharacterBase>> PendingHitTargets;
	TArray<float> PendingCameraShakeIntensities;
	FDelegateHandle AttackImpactDelegateHandle;
};
