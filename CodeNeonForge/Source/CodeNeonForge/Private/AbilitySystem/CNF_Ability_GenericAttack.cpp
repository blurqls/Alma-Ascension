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

	// CardDataHandle 수치 자동 동기화
	if (CurrentCardData.BaseDamage <= 0.0f && !CardDataHandle.RowName.IsNone() && CardDataHandle.DataTable)
	{
		if (const FCNF_CardDataRow* Row = CardDataHandle.DataTable->FindRow<FCNF_CardDataRow>(CardDataHandle.RowName, TEXT("GenericAttack_Sync")))
		{
			CurrentCardData = *Row;
		}
	}

	// TriggerEventData.Target 우선, 없으면 BM->PendingTargetCharacter
	ACNF_CharacterBase* TargetChar = nullptr;
	if (TriggerEventData && TriggerEventData->Target != nullptr)
	{
		TargetChar = const_cast<ACNF_CharacterBase*>(
			Cast<ACNF_CharacterBase>(TriggerEventData->Target.Get()));
	}
	if (!TargetChar && BM)
	{
		TargetChar = BM->PendingTargetCharacter.Get();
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
		else
		{
			UE_LOG(LogCNF, Warning, TEXT("[GenericAttack] 대미지 적용 스킵: SourceASC=%s, TargetASC=%s"),
				SourceASC ? TEXT("OK") : TEXT("null"), TargetASC ? TEXT("OK") : TEXT("null"));
		}
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[GenericAttack] 대미지 적용 블록 스킵: TargetChar=%s, GenericDamageEffectClass=%s"),
			TargetChar ? *TargetChar->GetName() : TEXT("null"),
			GenericDamageEffectClass ? TEXT("OK") : TEXT("null"));
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// ─────────────────────────────────────────────────────────────────────────────
// CalculateDamage
// ─────────────────────────────────────────────────────────────────────────────
float UCNF_Ability_GenericAttack::CalculateDamage(
	ACNF_CharacterBase* TargetChar, UAbilitySystemComponent* SourceASC, int32 TurnCardsPlayed) const
{
	static const FName MarkFinisher   = "MarkFinisher";
	static const FName ShieldFinisher = "ShieldFinisher";
	static const FName ChainFinisher  = "ChainFinisher";

	// 표식 참멸 일섬: 표식 소지 시 (BaseDamage * 2.0f) (표식 소비), 미소지 시 BaseDamage
	if (CurrentCardData.ComboRole == MarkFinisher)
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

	// 방패 밀쳐내기: 플레이어 현재 Block×2
	if (CurrentCardData.ComboRole == ShieldFinisher)
	{
		const float CurrentBlock = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
		return CurrentBlock * 2.0f;
	}

	// 연쇄 격동: BaseDamage + (이번 턴 시전 횟수 × 4.0f)
	if (CurrentCardData.ComboRole == ChainFinisher)
	{
		return CurrentCardData.BaseDamage + (static_cast<float>(TurnCardsPlayed) * 4.0f);
	}

	// 기본 공격: 데이터테이블 BaseDamage (Strength 가산은 CNF_DamageExecution 에제 전담)
	return CurrentCardData.BaseDamage;
}
