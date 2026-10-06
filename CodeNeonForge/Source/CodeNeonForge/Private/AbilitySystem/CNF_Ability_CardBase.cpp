// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "AbilitySystem/CNF_Ability_GenericSkill.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_GameMode.h"
#include "Core/CNF_GameInstance.h"
#include "Subsystem/CNF_SettingsSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Tags/CNFGameplayTags.h"
#include "CodeNeonForge.h"

UCNF_Ability_CardBase::UCNF_Ability_CardBase()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UCNF_Ability_CardBase::SetCardData(const FCNF_CardDataRow& InRow)
{
	// 이 어빌리티 인스턴스는 InstancedPerActor라서 다음 시전 때 재사용된다.
	// 직전 시전이 OnAttackImpact를 못 받았을 경우(PaperZDAnimSequence + Notify 누락 등) 지금이라도 강제로 반영해서
	// 대기 중인 이펙트/피격/카메라쉐이킹이 버려지고 메모리 누수 가드
	if (AttackImpactDelegateHandle.IsValid())
	{
		HandleAttackImpact();
	}

	CurrentCardData = InRow;
	ECNF_CardEnchantment ParsedEnc = FCNF_CardDataRow::ParseEnchantmentFromCardID(InRow.CardID);
	if (ParsedEnc != ECNF_CardEnchantment::None)
	{
		CurrentCardData.Enchantment = ParsedEnc;
	}
	bAttackAnimationPlayedThisActivation = false;
}

bool UCNF_Ability_CardBase::CanActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	OUT FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	// Out-of-Turn 해킹 방지: 플레이어 턴 여부 검증 (Fail-Closed)
	UWorld* World = (ActorInfo && ActorInfo->OwnerActor.IsValid()) ? ActorInfo->OwnerActor->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	const ACNF_BattleManager* BM = ACNF_BattleManager::Get(World);
	if (!BM || !BM->bIsPlayerTurn)
	{
		return false;
	}

	// 에너지(마나) 검증: 현재 마나 >= EffectiveCost
	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (!ASC)
	{
		return false;
	}

	FName BaseCardID;
	bool bIsUpgraded = false;
	int32 UpgradeLevel = 0;
	ECNF_CardEnchantment ParsedEnc = ECNF_CardEnchantment::None;
	FCNF_CardDataRow::ParseCardID(CurrentCardData.CardID, BaseCardID, bIsUpgraded, UpgradeLevel, ParsedEnc);
	const ECNF_CardEnchantment EffectiveEnc = (ParsedEnc != ECNF_CardEnchantment::None) ? ParsedEnc : CurrentCardData.Enchantment;

	const ACNF_CharacterBase* Caster = Cast<ACNF_CharacterBase>(ActorInfo->AvatarActor.Get());
	const int32 TimesDamaged = Caster ? Caster->GetTimesDamagedThisCombat() : 0;
	const int32 TurnCardsPlayed = BM ? BM->TurnCardsPlayedCount : 0;
	const int32 EffectiveCost = bBypassHandRollback ? 0 : CurrentCardData.GetEffectiveEnergyCost(bIsUpgraded, TimesDamaged, TurnCardsPlayed, EffectiveEnc);

	const float CurrentMana = ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
	return CurrentMana >= static_cast<float>(EffectiveCost);
}

bool UCNF_Ability_CardBase::CommitAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	OUT FGameplayTagContainer* OptionalRelevantTags)
{
	if (!Super::CommitAbility(Handle, ActorInfo, ActivationInfo, OptionalRelevantTags))
	{
		return false;
	}

	ACNF_BattleManager* BM = GetBattleManager();

	FName BaseCardID;
	bool bIsUpgraded = false;
	int32 UpgradeLevel = 0;
	ECNF_CardEnchantment ParsedEnc = ECNF_CardEnchantment::None;
	FCNF_CardDataRow::ParseCardID(CurrentCardData.CardID, BaseCardID, bIsUpgraded, UpgradeLevel, ParsedEnc);
	const ECNF_CardEnchantment EffectiveEnc = (ParsedEnc != ECNF_CardEnchantment::None) ? ParsedEnc : CurrentCardData.Enchantment;

	const ACNF_CharacterBase* Caster = GetCasterCharacter();
	const int32 TimesDamaged = Caster ? Caster->GetTimesDamagedThisCombat() : 0;
	const int32 TurnCardsPlayed = BM ? BM->TurnCardsPlayedCount : 0;
	const int32 EffectiveCost = bBypassHandRollback ? 0 : CurrentCardData.GetEffectiveEnergyCost(bIsUpgraded, TimesDamaged, TurnCardsPlayed, EffectiveEnc);

	// 이번 턴 카드 사용 횟수 가산 (코스트 계산 후 가산하여 CheckCost와의 일관성 보장)
	if (BM)
	{
		++BM->TurnCardsPlayedCount;
	}

	// 마나 차감: GE_ManaCost 사용 (SetByCaller "Data.ManaCost")
	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (ASC && ManaCostEffectClass)
	{
		const float CostValue = static_cast<float>(EffectiveCost);
		FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(ManaCostEffectClass, 1.0f, ASC->MakeEffectContext());
		if (SpecHandle.IsValid())
		{
			SpecHandle.Data->SetSetByCallerMagnitude(CNFTags::CNFData::Data_ManaCost, -CostValue);
			ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		}
	}
	else if (ASC)
	{
		// 폴백: CostGameplayEffectClass 지정 안 되었을 시 직접 차감
		const float CurrentMana = ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetManaAttribute(),
			FMath::Max(0.0f, CurrentMana - static_cast<float>(EffectiveCost)));
	}

	// 유물(RelicComponent)에 카드 시전 통보 (공격 카드의 경우 카운터 증가 및 펜촉 등 대미지 배율 발동)
	if (ACNF_CharacterBase* NonConstCaster = const_cast<ACNF_CharacterBase*>(Caster))
	{
		if (UCNF_RelicComponent* RelicComp = NonConstCaster->FindComponentByClass<UCNF_RelicComponent>())
		{
			RelicComp->OnCardPlayed(CurrentCardData.CardType == ECNF_CardType::Attack);
		}
	}

	bAbilityCommitted = true;
	return true;
}

void UCNF_Ability_CardBase::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	bAbilityCommitted = false;
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UCNF_Ability_CardBase::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	if (bWasCancelled)
	{
		// 🛡️ 취소된 경우에만 대기열 등록 타깃들의 피격 카운터를 해소하고 즉시 정리
		if (AttackImpactDelegateHandle.IsValid())
		{
			if (ACNF_CharacterBase* Caster = GetCasterCharacter())
			{
				Caster->OnAttackImpact.Remove(AttackImpactDelegateHandle);
			}
			AttackImpactDelegateHandle.Reset();
		}

		for (const TWeakObjectPtr<ACNF_CharacterBase>& WeakTarget : PendingHitTargets)
		{
			if (ACNF_CharacterBase* Target = WeakTarget.Get())
			{
				Target->NotifyHitReceived();
			}
		}
		PendingHitTargets.Reset();
		PendingEffectLocations.Reset();
		PendingCameraShakeIntensities.Reset();

		if (!bAbilityCommitted && !bBypassHandRollback)
		{
			if (UCNF_DeckComponent* DeckComp = GetCasterDeckComponent())
			{
				const FName CardID = CurrentCardData.CardID;
				if (!CardID.IsNone())
				{
					UE_LOG(LogCNF, Warning, TEXT("[Ability_CardBase] 커밋 전 어빌리티 취소 발생 (%s): 손패 롤백(Rollback) 수행"), *CardID.ToString());
					if (!DeckComp->DiscardPile.IsEmpty() && DeckComp->DiscardPile.Last() == CardID)
					{
						DeckComp->DiscardPile.Pop();
					}
					else
					{
						DeckComp->DiscardPile.RemoveSingle(CardID);
						DeckComp->ExhaustPile.RemoveSingle(CardID);
					}
					DeckComp->Hand.Add(CardID);
					DeckComp->OnCardDrawn.Broadcast(CardID);
				}
			}
		}
	}

	// 🛡️ 플래그 리셋 (InstancedPerActor 인스턴스 재사용 대비 - 정상 완료/취소 모두 항상 리셋)
	bBypassHandRollback = false;
	bAttackAnimationPlayedThisActivation = false;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// ─────────────────────────────────────────────────────────────────────────────
// Shared Helpers (Clean Architecture)
// ─────────────────────────────────────────────────────────────────────────────

ACNF_BattleManager* UCNF_Ability_CardBase::GetBattleManager() const
{
	if (CurrentActorInfo && CurrentActorInfo->OwnerActor.IsValid())
	{
		return ACNF_BattleManager::Get(CurrentActorInfo->OwnerActor.Get());
	}
	return ACNF_BattleManager::Get(this);
}

ACNF_CharacterBase* UCNF_Ability_CardBase::GetCasterCharacter() const
{
	return Cast<ACNF_CharacterBase>(GetAvatarActorFromActorInfo());
}

UAbilitySystemComponent* UCNF_Ability_CardBase::GetCasterASC() const
{
	return CurrentActorInfo ? CurrentActorInfo->AbilitySystemComponent.Get() : nullptr;
}

UCNF_DeckComponent* UCNF_Ability_CardBase::GetCasterDeckComponent() const
{
	if (ACNF_CharacterBase* Caster = GetCasterCharacter())
	{
		return Caster->FindComponentByClass<UCNF_DeckComponent>();
	}
	return nullptr;
}

void UCNF_Ability_CardBase::PlayCardCastMontage() const
{
	if (ACNF_CharacterBase* Caster = GetCasterCharacter())
	{
		Caster->PlayAttackAnimation(CurrentCardData.CastAnimation);
	}
}

void UCNF_Ability_CardBase::PlayAttackAnimationOnce()
{
	if (bAttackAnimationPlayedThisActivation || CurrentCardData.CardType != ECNF_CardType::Attack)
	{
		return;
	}
	bAttackAnimationPlayedThisActivation = true;

	if (ACNF_CharacterBase* Caster = GetCasterCharacter())
	{
		if (CanDeferAttackEffects())
		{
			AttackImpactDelegateHandle = Caster->OnAttackImpact.AddUObject(this, &UCNF_Ability_CardBase::HandleAttackImpact);
		}
		Caster->PlayAttackAnimation(CurrentCardData.CastAnimation);
	}
}

bool UCNF_Ability_CardBase::CanDeferAttackEffects() const
{
	if (CurrentCardData.CardType != ECNF_CardType::Attack)
	{
		return false;
	}

	const ACNF_CharacterBase* Caster = GetCasterCharacter();
	return Caster && Caster->CanDeferAttackImpactToNotify();
}

void UCNF_Ability_CardBase::HandleAttackImpact()
{
	if (ACNF_CharacterBase* Caster = GetCasterCharacter())
	{
		Caster->OnAttackImpact.Remove(AttackImpactDelegateHandle);
	}
	AttackImpactDelegateHandle.Reset();

	for (const FVector& Location : PendingEffectLocations)
	{
		SpawnCardEffectsAt(Location);
	}
	PendingEffectLocations.Reset();

	for (const TWeakObjectPtr<ACNF_CharacterBase>& WeakTarget : PendingHitTargets)
	{
		if (ACNF_CharacterBase* Target = WeakTarget.Get())
		{
			Target->NotifyHitReceived();
		}
	}
	PendingHitTargets.Reset();

	for (const float Intensity : PendingCameraShakeIntensities)
	{
		TriggerCameraShakeNow(Intensity);
	}
	PendingCameraShakeIntensities.Reset();
}

void UCNF_Ability_CardBase::PlayCardEffects(const FVector& Location)
{
	// 공격 카드고 시전자에게 AttackSequence + Notify가 있을 때만 모션과 Effect 사이 간격을 두고 큐잉한다.
	// 그렇지 않으면(비공격 카드, 또는 AttackSequence 미등록) Notify를 못 받으므로 즉시 재생한다.
	if (CanDeferAttackEffects())
	{
		PendingEffectLocations.Add(Location);
	}
	else
	{
		SpawnCardEffectsAt(Location);
	}
}

void UCNF_Ability_CardBase::SpawnCardEffectsAt(const FVector& Location) const
{
	UWorld* World = (CurrentActorInfo && CurrentActorInfo->OwnerActor.IsValid())
		? CurrentActorInfo->OwnerActor->GetWorld()
		: nullptr;
	if (!World) return;

	if (!CurrentCardData.CardVFX.IsNull())
	{
		if (UNiagaraSystem* VFXSystem = CurrentCardData.CardVFX.LoadSynchronous())
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, VFXSystem, Location);
		}
	}

	if (!CurrentCardData.CardSFX.IsNull())
	{
		if (USoundBase* SFX = CurrentCardData.CardSFX.LoadSynchronous())
		{
			float EffectiveSFXVolume = 1.0f;
			if (UGameInstance* GI = World->GetGameInstance())
			{
				if (UCNF_SettingsSubsystem* SettingsSub = GI->GetSubsystem<UCNF_SettingsSubsystem>())
				{
					EffectiveSFXVolume = SettingsSub->GetEffectiveSFXVolume();
				}
			}

			UGameplayStatics::SpawnSoundAtLocation(World, SFX, Location, FRotator::ZeroRotator, EffectiveSFXVolume);
		}
	}
}

void UCNF_Ability_CardBase::QueueCameraShake(float Intensity)
{
	// PlayCardEffects()와 동일한 기준: AttackSequence + Notify가 있을 때만 큐잉, 아니면 즉시.
	if (CanDeferAttackEffects())
	{
		PendingCameraShakeIntensities.Add(Intensity);
	}
	else
	{
		TriggerCameraShakeNow(Intensity);
	}
}

void UCNF_Ability_CardBase::TriggerCameraShakeNow(float Intensity) const
{
	UWorld* World = (CurrentActorInfo && CurrentActorInfo->OwnerActor.IsValid())
		? CurrentActorInfo->OwnerActor->GetWorld()
		: nullptr;
	if (!World) return;

	if (ACNF_GameMode* GM = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(World)))
	{
		GM->PlayBattleCameraShake(Intensity);
	}
}

TArray<ACNF_CharacterBase*> UCNF_Ability_CardBase::GetAliveEnemies() const
{
	TArray<ACNF_CharacterBase*> Enemies;
	if (ACNF_BattleManager* BM = GetBattleManager())
	{
		for (ACNF_CharacterBase* Combatant : BM->Combatants)
		{
			if (Combatant && Combatant->GetTeamID() != 0 && Combatant->IsAlive())
			{
				Enemies.Add(Combatant);
			}
		}
	}
	return Enemies;
}

TArray<ACNF_CharacterBase*> UCNF_Ability_CardBase::ResolveTargetEnemies(
	const FGameplayEventData* TriggerEventData,
	bool bTargetAll,
	ACNF_CharacterBase*& OutPrimaryTarget) const
{
	TArray<ACNF_CharacterBase*> Targets;
	OutPrimaryTarget = nullptr;

	ACNF_BattleManager* BM = GetBattleManager();

	if (TriggerEventData && TriggerEventData->Target != nullptr)
	{
		OutPrimaryTarget = const_cast<ACNF_CharacterBase*>(Cast<ACNF_CharacterBase>(TriggerEventData->Target.Get()));
	}
	if ((!OutPrimaryTarget || !OutPrimaryTarget->IsAlive()) && BM)
	{
		OutPrimaryTarget = BM->PendingTargetCharacter.Get();
		if (!OutPrimaryTarget || !OutPrimaryTarget->IsAlive())
		{
			OutPrimaryTarget = BM->GetDefaultEnemyTarget();
		}
	}

	// 🌀 [광풍 / Tempest]: 인챈트 적용 시 광역 전체 공격으로 전환
	const bool bHasTempest = (CurrentCardData.Enchantment == ECNF_CardEnchantment::Tempest) || CurrentCardData.EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Tempest);
	const bool bEffectiveTargetAll = bTargetAll || bHasTempest || CurrentCardData.bTargetAllEnemies;

	if (bEffectiveTargetAll)
	{
		Targets = GetAliveEnemies();
	}
	else if (OutPrimaryTarget)
	{
		Targets.Add(OutPrimaryTarget);
	}

	return Targets;
}

float UCNF_Ability_CardBase::ApplyDamageToTarget(
	ACNF_CharacterBase* TargetChar,
	float InDamage,
	TSubclassOf<UGameplayEffect> DamageEffectClass)
{
	if (InDamage <= 0.0f || !TargetChar || !TargetChar->IsAlive()) return 0.0f;

	UAbilitySystemComponent* SourceASC = GetCasterASC();
	UAbilitySystemComponent* TargetASC = TargetChar->GetAbilitySystemComponent();
	if (!SourceASC || !TargetASC) return 0.0f;

	PlayAttackAnimationOnce();

	// 공격 카드고 시전자에게 AttackSequence + Notify가 있을 때만 타격 시점까지 미룬다. 시전자의 공격
	const bool bCanDefer = CanDeferAttackEffects();
	if (bCanDefer)
	{
		// 방어도/체력 반영 전에 미리 예약해서 피격 모션과 체력바 숫자도 타격 시점까지 같이 미룬다
		TargetChar->ReserveDeferredHitVisual();
		PendingHitTargets.Add(TargetChar);
	}

	// C++ 대미지 연산 (막히지 않고 적 체력에 직접 들어가는 실제 피해 계산)
	const float Strength = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
	const float Weak = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute());
	const float Vulnerable = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute());
	const float WeakMult = (Weak > 0.0f) ? 0.75f : 1.0f;
	const float VulnMult = (Vulnerable > 0.0f) ? 1.5f : 1.0f;

	const float EffectiveBase = FMath::Max(0.0f, InDamage + Strength);
	const float TotalDamage = FMath::FloorToFloat(FMath::Max(0.0f, EffectiveBase * WeakMult * VulnMult));
	const float TargetBlock = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());

	const float FinalDamage = FMath::Max(0.0f, TotalDamage - TargetBlock);
	const float CurrentHealth = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
	const float ActualHealthDamage = FMath::Min(CurrentHealth, FinalDamage);

	if (DamageEffectClass)
	{
		FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(
			DamageEffectClass, 1.0f, SourceASC->MakeEffectContext());
		if (SpecHandle.IsValid())
		{
			SpecHandle.Data->SetSetByCallerMagnitude(CNFTags::CNFData::Data_Damage, InDamage);
			SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
		}
	}
	else
	{
		const float RemainingBlock = FMath::Max(0.0f, TargetBlock - TotalDamage);
		TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), RemainingBlock);
		TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Max(0.0f, CurrentHealth - FinalDamage));
	}

	// 🛡️ 비-지연 공격 시: 체력 피해는 HandleHealthAttributeChanged가 자동으로 피격 비주얼을 트리거하므로,
	// 전액 방어도에 흡수된 경우(FinalDamage <= 0)에만 명시적으로 피격 비주얼 1회 재생 (중복 2회 재생 방어)
	if (!bCanDefer && FinalDamage <= 0.0f && TotalDamage > 0.0f)
	{
		TargetChar->NotifyHitReceived();
	}

	// 순수 공격이 명중했을 때만 흔들림(흡혈/반사 피해 등 다른 경로는 대상 아님).
	// 방어도로 완전히 막혔으면 1/3 세기로, 체력까지 깎였으면 정상 세기로.
	if (TotalDamage > 0.0f)
	{
		const float ShakeIntensity = (FinalDamage > 0.0f) ? 1.0f : (1.0f / 3.0f);
		QueueCameraShake(ShakeIntensity);
	}

	return ActualHealthDamage;
}

void UCNF_Ability_CardBase::ApplyBlockToSelf(
	float InBlock,
	TSubclassOf<UGameplayEffect> BlockEffectClass)
{
	UAbilitySystemComponent* SourceASC = GetCasterASC();
	if (InBlock <= 0.0f || !SourceASC) return;

	const float Dexterity = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetDexterityAttribute());
	const float GainedBlock = FMath::Max(0.f, InBlock + Dexterity);

	if (BlockEffectClass)
	{
		FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(
			BlockEffectClass, 1.0f, SourceASC->MakeEffectContext());
		if (SpecHandle.IsValid())
		{
			SpecHandle.Data->SetSetByCallerMagnitude(CNFTags::CNFData::Data_Block, GainedBlock);
			SourceASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		}
	}
	else
	{
		const float CurrentBlock = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
		SourceASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), CurrentBlock + GainedBlock);
	}
	UE_LOG(LogCNF, Log, TEXT("[CardBase] 방어도 획득: +%.1f"), GainedBlock);
}

void UCNF_Ability_CardBase::ApplyDrawCards(int32 Count)
{
	if (Count <= 0) return;
	if (UCNF_DeckComponent* DeckComp = GetCasterDeckComponent())
	{
		DeckComp->DrawCards(Count);
		UE_LOG(LogCNF, Log, TEXT("[CardBase] 카드 %d장 드로우"), Count);
	}
}

void UCNF_Ability_CardBase::ApplyGainEnergy(int32 EnergyAmount)
{
	if (EnergyAmount <= 0) return;
	if (UAbilitySystemComponent* SourceASC = GetCasterASC())
	{
		const float CurMana = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
		SourceASC->SetNumericAttributeBase(UCNF_AttributeSet::GetManaAttribute(), CurMana + EnergyAmount);
		UE_LOG(LogCNF, Log, TEXT("[CardBase] 에너지(마나) 획득: +%d (현재 마나: %.1f)"),
			EnergyAmount, CurMana + EnergyAmount);
	}
}

void UCNF_Ability_CardBase::ApplyDebuffsToTarget(
	ACNF_CharacterBase* TargetChar,
	float WeakDuration,
	float VulnDuration,
	bool bApplyMark,
	float ReduceStrength)
{
	if (!TargetChar || !TargetChar->IsAlive()) return;
	UAbilitySystemComponent* TargetASC = TargetChar->GetAbilitySystemComponent();
	if (!TargetASC) return;

	if (WeakDuration > 0.0f)
	{
		const float CurWeak = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute());
		TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetWeakAttribute(), CurWeak + WeakDuration);
	}
	if (VulnDuration > 0.0f)
	{
		const float CurVuln = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute());
		TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetVulnerableAttribute(), CurVuln + VulnDuration);
	}
	if (bApplyMark)
	{
		TargetASC->AddLooseGameplayTag(CNFTags::CNFStates::Status::Status_Mark);
	}
	if (ReduceStrength > 0.0f)
	{
		const float CurStr = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
		TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), CurStr - ReduceStrength);
		UE_LOG(LogCNF, Log, TEXT("[CardBase] 대상 힘 영구 감소 (무장 해제 등): -%.1f (현재 힘: %.1f)"),
			ReduceStrength, CurStr - ReduceStrength);
	}
}

void UCNF_Ability_CardBase::ApplyDebuffsToAllEnemies(
	float WeakDuration,
	float VulnDuration)
{
	for (ACNF_CharacterBase* Enemy : GetAliveEnemies())
	{
		ApplyDebuffsToTarget(Enemy, WeakDuration, VulnDuration, false);
	}
}

float UCNF_Ability_CardBase::GetTargetShockStacks(ACNF_CharacterBase* TargetChar) const
{
	if (!TargetChar) return 0.0f;
	if (UAbilitySystemComponent* TargetASC = TargetChar->GetAbilitySystemComponent())
	{
		return TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetShockAttribute());
	}
	return 0.0f;
}

void UCNF_Ability_CardBase::ApplyShockToTarget(ACNF_CharacterBase* TargetChar, float AddStacks)
{
	if (!TargetChar || !TargetChar->IsAlive() || AddStacks <= 0.0f) return;
	if (UAbilitySystemComponent* TargetASC = TargetChar->GetAbilitySystemComponent())
	{
		const float CurrentShock = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetShockAttribute());
		const float NewShock = CurrentShock + AddStacks;
		TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetShockAttribute(), NewShock);
		TargetChar->UpdateStatusEffectWidget();
		UE_LOG(LogCNF, Log, TEXT("[CardBase] %s에게 감전(Shock) +%.0f 스택 부여! (현재 감전 스택: %.0f)"),
			*TargetChar->GetName(), AddStacks, NewShock);
	}
}

void UCNF_Ability_CardBase::ConsumeShockFromTarget(ACNF_CharacterBase* TargetChar)
{
	if (!TargetChar) return;
	if (UAbilitySystemComponent* TargetASC = TargetChar->GetAbilitySystemComponent())
	{
		TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetShockAttribute(), 0.0f);
		TargetChar->UpdateStatusEffectWidget();
		UE_LOG(LogCNF, Log, TEXT("[CardBase] %s의 감전(Shock) 스택 모두 소모(0 초기화)"), *TargetChar->GetName());
	}
}

void UCNF_Ability_CardBase::ApplyCommonCardPayload(
	ACNF_CharacterBase* PrimaryTarget,
	bool bIsUpgraded)
{
	// 1. 방어도 획득 (스킬 카드에 GE_GenericBlock 등 전용 GameplayEffect가 등록된 경우 이를 통해 방어도 적용)
	TSubclassOf<UGameplayEffect> BlockEffectClass = nullptr;
	if (const UCNF_Ability_GenericSkill* SkillAbility = Cast<UCNF_Ability_GenericSkill>(this))
	{
		BlockEffectClass = SkillAbility->GenericBlockEffectClass;
	}
	ApplyBlockToSelf(CurrentCardData.GetEffectiveBlock(bIsUpgraded, CurrentCardData.Enchantment), BlockEffectClass);

	// 2. 드로우
	ApplyDrawCards(CurrentCardData.GetEffectiveDrawCount(bIsUpgraded));

	// 3. 마나 충전
	ApplyGainEnergy(CurrentCardData.GetEffectiveGainEnergy(bIsUpgraded));

	// 4. 디버프 (약화 / 취약 / 표식 / 힘 감소)
	const float EffectiveWeak = CurrentCardData.GetEffectiveWeak(bIsUpgraded, CurrentCardData.Enchantment);
	const float EffectiveVuln = CurrentCardData.GetEffectiveVulnerable(bIsUpgraded);
	const float EffectiveReduceStr = CurrentCardData.GetEffectiveReduceTargetStrength(bIsUpgraded);

	if (CurrentCardData.bTargetAllEnemies)
	{
		ApplyDebuffsToAllEnemies(EffectiveWeak, EffectiveVuln);
	}
	else if (PrimaryTarget)
	{
		ApplyDebuffsToTarget(PrimaryTarget, EffectiveWeak, EffectiveVuln, CurrentCardData.bApplyMark, EffectiveReduceStr);
	}

	// 5. ⭐️ 17대 카드 인챈트(마법 부여) 효과 일괄 판정 및 시전
	ExecuteCardEnchantmentEffects(PrimaryTarget);

	// 6. 데이터 주도형 페널티/상태이상/저주 카드 주입 (부상, 어지러움, 슬라임 등)
	if (CurrentCardData.InjectCardCount > 0 && !CurrentCardData.InjectCardID.IsNone())
	{
		if (UCNF_DeckComponent* DeckComp = GetCasterDeckComponent())
		{
			UAbilitySystemComponent* CasterASC = GetCasterASC();
			ACNF_CharacterBase* CasterChar = GetCasterCharacter();

			for (int32 i = 0; i < CurrentCardData.InjectCardCount; ++i)
			{
				switch (CurrentCardData.InjectDestination)
				{
				case ECNF_InjectDestination::DiscardPile:
					DeckComp->DiscardPile.Add(CurrentCardData.InjectCardID);
					break;
				case ECNF_InjectDestination::DrawPile:
					DeckComp->Deck.Add(CurrentCardData.InjectCardID);
					break;
				case ECNF_InjectDestination::Hand:
				default:
					if (DeckComp->Hand.Num() < DeckComp->MaxHandSize)
					{
						DeckComp->Hand.Add(CurrentCardData.InjectCardID);
					}
					else
					{
						DeckComp->DiscardPile.Add(CurrentCardData.InjectCardID);
					}
					break;
				}

				// 생성된 카드의 GAS 어빌리티 동적 등록 검증
				if (CasterASC && DeckComp->CardDataTable)
				{
					FName CardBaseID;
					bool bUpgraded = false;
					FCNF_CardDataRow::ParseCardID(CurrentCardData.InjectCardID, CardBaseID, bUpgraded);
					if (const FCNF_CardDataRow* Row = DeckComp->CardDataTable->FindRow<FCNF_CardDataRow>(CardBaseID, TEXT("InjectCardAbility")))
					{
						if (Row->AbilityClass)
						{
							bool bHasAbility = false;
							for (const FGameplayAbilitySpec& Spec : CasterASC->GetActivatableAbilities())
							{
								if (Spec.Ability && Spec.Ability->GetClass() == Row->AbilityClass)
								{
									bHasAbility = true;
									break;
								}
							}
							if (!bHasAbility && CasterChar && CasterChar->HasAuthority())
							{
								FGameplayAbilitySpec AbilitySpec(Row->AbilityClass, 1, -1, CasterChar);
								CasterASC->GiveAbility(AbilitySpec);
							}
						}
					}
				}
			}
			DeckComp->OnCardDrawn.Broadcast(NAME_None); // UI 손패 갱신
			DeckComp->OnCardDiscarded.Broadcast(NAME_None); // UI 버림 더미 카운터 갱신
			UE_LOG(LogCNF, Log, TEXT("[CardBase] 데이터 주도형 상태이상/저주 카드 주입 완료: %s x %d장"),
				*CurrentCardData.InjectCardID.ToString(), CurrentCardData.InjectCardCount);
		}
	}
}

void UCNF_Ability_CardBase::ExecuteCardEnchantmentEffects(ACNF_CharacterBase* PrimaryTarget)
{
	ACNF_CharacterBase* TargetEnemy = PrimaryTarget;
	if (!TargetEnemy)
	{
		if (ACNF_BattleManager* BM = GetBattleManager())
		{
			TargetEnemy = BM->PendingTargetCharacter.Get();
			if (!TargetEnemy)
			{
				TargetEnemy = BM->GetDefaultEnemyTarget();
			}
		}
	}

	// Enum 및 GameplayTag 이중 판정 (하위 호환성 100% 보장)
	const bool bHasVenom = (CurrentCardData.Enchantment == ECNF_CardEnchantment::Venom) || CurrentCardData.EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Venom);
	const bool bHasFlex = (CurrentCardData.Enchantment == ECNF_CardEnchantment::Flex) || CurrentCardData.EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Flex);
	const bool bHasRegrowth = (CurrentCardData.Enchantment == ECNF_CardEnchantment::Regrowth) || CurrentCardData.EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Regrowth);
	const bool bHasAffluence = (CurrentCardData.Enchantment == ECNF_CardEnchantment::Affluence) || CurrentCardData.EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Affluence);
	const bool bHasManaInfuse = (CurrentCardData.Enchantment == ECNF_CardEnchantment::ManaInfuse) || CurrentCardData.EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_ManaInfuse);
	const bool bHasOrmaEmber = (CurrentCardData.Enchantment == ECNF_CardEnchantment::OrmaEmber) || CurrentCardData.EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_OrmaEmber);
	const bool bHasEcho = (CurrentCardData.Enchantment == ECNF_CardEnchantment::Echo) || CurrentCardData.EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Echo);
	const bool bHasVitality = (CurrentCardData.Enchantment == ECNF_CardEnchantment::Vitality) || CurrentCardData.EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Vitality);
	const bool bHasSoulAwaken = (CurrentCardData.Enchantment == ECNF_CardEnchantment::SoulAwaken) || CurrentCardData.EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_SoulAwaken);

	// 🧪 [독소 / Venom]: 대상 적에게 독소(Poison) +3스택 부여 (약화/취약 제외, 매 턴 시작 틱 대미지 발동)
	if (bHasVenom && TargetEnemy && TargetEnemy->IsAlive())
	{
		if (UAbilitySystemComponent* TargetASC = TargetEnemy->GetAbilitySystemComponent())
		{
			const float CurPoison = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetPoisonAttribute());
			TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetPoisonAttribute(), CurPoison + 3.0f);
			UE_LOG(LogCNF, Log, TEXT("[Enchantment] 독소 발동: %s에게 독소 +3스택 부여 (현재 독소: %.0f스택)"),
				*TargetEnemy->GetName(), CurPoison + 3.0f);
		}
		TargetEnemy->UpdateStatusEffectWidget();
	}

	// 🛡️ Note: Reflex (+3 Block) is applied in ApplyCommonCardPayload via GetEffectiveBlock

	// 🍃 [유연 / Flex]: 시전 시 카드 1장 추가 드로우
	if (bHasFlex)
	{
		ApplyDrawCards(1);
	}

	// 🌿 [재생 / Regrowth]: 시전 시 플레이어 체력 2 회복
	if (bHasRegrowth)
	{
		if (UAbilitySystemComponent* ASC = GetCasterASC())
		{
			const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Min(MaxHP, CurHP + 2.0f));
		}
	}

	// 💥 [기혈 / Vitality]: 플레이어 힘 +4 획득
	if (bHasVitality)
	{
		if (ACNF_CharacterBase* CasterChar = GetCasterCharacter())
		{
			if (CasterChar->HasAuthority())
			{
				if (UAbilitySystemComponent* ASC = GetCasterASC())
				{
					const float CurStr = ASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
					ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), CurStr + 4.0f);
					CasterChar->UpdateStatusEffectWidget();
					UE_LOG(LogCNF, Log, TEXT("[Enchantment] 기혈 발동: 플레이어 힘 +4 획득 (현재 힘: %.1f)"), CurStr + 4.0f);
				}
			}
		}
	}

	// 👻 [영혼 각성 / SoulAwaken]: 플레이어 Max HP +2 & 현재 체력 +2 획득
	if (bHasSoulAwaken)
	{
		if (ACNF_CharacterBase* CasterChar = GetCasterCharacter())
		{
			if (CasterChar->HasAuthority() && CasterChar->GetTeamID() == 0)
			{
				if (UAbilitySystemComponent* ASC = GetCasterASC())
				{
					const float CurMaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
					const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
					ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetMaxHealthAttribute(), CurMaxHP + 2.0f);
					ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), CurHP + 2.0f);
					if (UWorld* World = GetWorld())
					{
						if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
						{
							GI->PlayerMaxHP = CurMaxHP + 2.0f;
							GI->PlayerCurrentHP = CurHP + 2.0f;
							GI->SaveSession();
						}
					}
					UE_LOG(LogCNF, Log, TEXT("[Enchantment] 영혼 각성 발동: Max HP +2 획득 (현재 Max HP: %.1f)"), CurMaxHP + 2.0f);
				}
			}
		}
	}

	// 💎 [부유 / Affluence]: 골드 +10 획득
	if (bHasAffluence)
	{
		if (ACNF_CharacterBase* CasterChar = GetCasterCharacter())
		{
			if (CasterChar->HasAuthority() && CasterChar->GetTeamID() == 0)
			{
				if (UWorld* World = GetWorld())
				{
					if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
					{
						GI->AddGold(10);
					}
				}
			}
		}
	}

	// 🔮 [마력 주입 / ManaInfuse]: 마나 +1 획득
	if (bHasManaInfuse)
	{
		ApplyGainEnergy(1);
	}

	// 🕸️ Note: Binding (+1 Weak) is applied in ApplyCommonCardPayload via GetEffectiveWeak

	// 🔥 [오르마의 화염 / OrmaEmber]: 적 전체 5 대미지
	if (bHasOrmaEmber)
	{
		for (ACNF_CharacterBase* Enemy : GetAliveEnemies())
		{
			if (Enemy)
			{
				ApplyDamageToTarget(Enemy, 5.0f);
			}
		}
	}

	// 👥 [잔상 / Echo]: 이 카드의 복사본 1장을 버린 더미에 추가
	if (bHasEcho)
	{
		if (UCNF_DeckComponent* DeckComp = GetCasterDeckComponent())
		{
			DeckComp->DiscardPile.Add(CurrentCardData.CardID);
			DeckComp->OnCardDiscarded.Broadcast(NAME_None);
		}
	}
}

