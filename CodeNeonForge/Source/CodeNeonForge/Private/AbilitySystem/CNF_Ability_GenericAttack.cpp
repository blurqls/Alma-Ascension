// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_GenericAttack.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Character/CNF_CharacterBase.h"
#include "Core/CNF_BattleManager.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Tags/CNFGameplayTags.h"
#include "CodeNeonForge.h"

// ─────────────────────────────────────────────────────────────────────────────
// ActivateAbility
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_Ability_GenericAttack::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	//  CommitAbility — 마나 차감. 실패 시 즉시 취소.
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	UWorld* World = (ActorInfo && ActorInfo->OwnerActor.IsValid())
		? ActorInfo->OwnerActor->GetWorld()
		: nullptr;

	// BattleManager에서 대상 & 카운터 조회
	ACNF_BattleManager* BM = World
		? Cast<ACNF_BattleManager>(UGameplayStatics::GetActorOfClass(World, ACNF_BattleManager::StaticClass()))
		: nullptr;

	if (BM)
	{
		++BM->TurnCardsPlayedCount;
	}

	// TriggerEventData.Target 우선, 없으면 BM->PendingTargetCharacter, 최종적으로 GetDefaultEnemyTarget
	ACNF_CharacterBase* TargetChar = nullptr;
	if (TriggerEventData && TriggerEventData->Target != nullptr)
	{
		TargetChar = const_cast<ACNF_CharacterBase*>(
			Cast<ACNF_CharacterBase>(TriggerEventData->Target.Get()));
	}
	if (!TargetChar && BM)
	{
		TargetChar = BM->PendingTargetCharacter.Get();
		if (!TargetChar)
		{
			TargetChar = BM->GetDefaultEnemyTarget();
		}
	}

	//  시전 애니메이션 재생
	if (!CurrentCardData.CastAnimation.IsNull())
	{
		if (UAnimMontage* Montage = CurrentCardData.CastAnimation.LoadSynchronous())
		{
			if (ACharacter* AvatarChar = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
			{
				AvatarChar->PlayAnimMontage(Montage);
			}
		}
	}

	//  VFX & SFX — 대상 위치에 스폰
	if (TargetChar && World)
	{
		const FVector EffectLocation = TargetChar->GetActorLocation();

		if (!CurrentCardData.CardVFX.IsNull())
		{
			if (UNiagaraSystem* VFXSystem = CurrentCardData.CardVFX.LoadSynchronous())
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, VFXSystem, EffectLocation);
			}
		}

		if (!CurrentCardData.CardSFX.IsNull())
		{
			if (USoundBase* SFX = CurrentCardData.CardSFX.LoadSynchronous())
			{
				UGameplayStatics::SpawnSoundAtLocation(World, SFX, EffectLocation);
			}
		}
	}

	// GE_GenericDamage 적용 — SetByCaller "Data.Damage"
	if (TargetChar && GenericDamageEffectClass)
	{
		UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
		UAbilitySystemComponent* TargetASC = TargetChar->GetAbilitySystemComponent();

		if (SourceASC && TargetASC)
		{
			const int32 CardsPlayed = BM ? BM->TurnCardsPlayedCount : 1;
			const float Damage = CalculateDamage(TargetChar, SourceASC, CardsPlayed);

			UE_LOG(LogCNF, Log, TEXT("[GenericAttack] %s → %s 대미지 적용 시도: CalculateDamage=%.1f (BaseDamage=%.1f, ComboRole=%s)"),
				*GetAvatarActorFromActorInfo()->GetName(), *TargetChar->GetName(), Damage,
				CurrentCardData.BaseDamage, *CurrentCardData.ComboRole.ToString());

			FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(
				GenericDamageEffectClass, 1.0f, SourceASC->MakeEffectContext());

			if (SpecHandle.IsValid())
			{
				SpecHandle.Data->SetSetByCallerMagnitude(
					CNFTags::CNFData::Data_Damage, Damage);

				SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
			}
			else
			{
				UE_LOG(LogCNF, Warning, TEXT("[GenericAttack] MakeOutgoingSpec 실패: GenericDamageEffectClass=%s"),
					*GenericDamageEffectClass->GetName());
			}
		}
	}
	else if (TargetChar)
	{
		// C++ Fallback: GenericDamageEffectClass 미설정 시 직접 속성 기반 대미지 연산 적용
		UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
		UAbilitySystemComponent* TargetASC = TargetChar->GetAbilitySystemComponent();

		if (SourceASC && TargetASC)
		{
			const int32 CardsPlayed = BM ? BM->TurnCardsPlayedCount : 1;
			const float BaseDmg = CalculateDamage(TargetChar, SourceASC, CardsPlayed);

			const float Strength = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
			const float Weak = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute());
			const float Vulnerable = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute());
			const float WeakMult = (Weak > 0.0f) ? 0.75f : 1.0f;
			const float VulnMult = (Vulnerable > 0.0f) ? 1.5f : 1.0f;

			const float EffectiveBase = FMath::Max(0.0f, BaseDmg + Strength);
			const float TotalDamage = FMath::Max(0.0f, EffectiveBase * WeakMult * VulnMult);
			const float TargetBlock = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());

			const float FinalDamage = FMath::Max(0.0f, TotalDamage - TargetBlock);
			const float RemainingBlock = FMath::Max(0.0f, TargetBlock - TotalDamage);

			TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), RemainingBlock);

			const float CurrentHealth = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Max(0.0f, CurrentHealth - FinalDamage));

			UE_LOG(LogCNF, Log, TEXT("[GenericAttack] C++ Fallback 대미지 적용 완료: Base=%.1f, Total=%.1f, Final=%.1f (남은 Block=%.1f, 남은 HP=%.1f)"),
				BaseDmg, TotalDamage, FinalDamage, RemainingBlock, FMath::Max(0.0f, CurrentHealth - FinalDamage));
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// ─────────────────────────────────────────────────────────────────────────────
// CalculateDamage
// ─────────────────────────────────────────────────────────────────────────────
float UCNF_Ability_GenericAttack::CalculateDamage(
	ACNF_CharacterBase* TargetChar, UAbilitySystemComponent* SourceASC, int32 TurnCardsPlayed) const
{
	static const FName MarkFinisherName   = TEXT("MarkFinisher");
	static const FName ShieldFinisherName = TEXT("ShieldFinisher");
	static const FName ChainFinisherName  = TEXT("ChainFinisher");

	// 1. 표식 참멸 일섬 (MarkFinisher): 표식 소지 시 2배 대미지 및 표식 소모
	if (CurrentCardData.ComboRole == MarkFinisherName)
	{
		const FGameplayTag MarkTag = CNFTags::CNFStates::Status::Status_Mark;
		UAbilitySystemComponent* TargetASC = TargetChar ? TargetChar->GetAbilitySystemComponent() : nullptr;
		if (TargetASC && TargetASC->HasMatchingGameplayTag(MarkTag))
		{
			TargetASC->RemoveLooseGameplayTag(MarkTag);
			return CurrentCardData.BaseDamage * 2.0f;
		}
		return CurrentCardData.BaseDamage;
	}

	// 2. 방패 밀쳐내기 (ShieldFinisher): 플레이어 현재 Block × 2 (최소 BaseDamage 보장)
	if (CurrentCardData.ComboRole == ShieldFinisherName)
	{
		const float CurrentBlock = SourceASC ? SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute()) : 0.0f;
		return FMath::Max(CurrentCardData.BaseDamage, CurrentBlock * 2.0f);
	}

	// 3. 연쇄 격동 (ChainFinisher): BaseDamage + (이번 턴 시전 횟수 × 4.0f)
	if (CurrentCardData.ComboRole == ChainFinisherName)
	{
		return CurrentCardData.BaseDamage + (static_cast<float>(TurnCardsPlayed) * 4.0f);
	}

	// 기본 공격: 데이터테이블 BaseDamage
	return CurrentCardData.BaseDamage;
}
