// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_GenericSkill.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Tags/CNFGameplayTags.h"

UCNF_Ability_GenericSkill::UCNF_Ability_GenericSkill()
{
	ComboRole = FName("Guard");
}

// ─────────────────────────────────────────────────────────────────────────────
// ActivateAbility
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_Ability_GenericSkill::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	// CommitAbility — 마나 검증 및 차감. 실패 시 즉시 취소.
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	UWorld* World = (ActorInfo && ActorInfo->OwnerActor.IsValid())
		? ActorInfo->OwnerActor->GetWorld()
		: nullptr;

	// CardDataHandle 수치 자동 동기화
	if (CurrentCardData.BaseBlock <= 0.0f && !CardDataHandle.RowName.IsNone() && CardDataHandle.DataTable)
	{
		if (const FCNF_CardDataRow* Row = CardDataHandle.DataTable->FindRow<FCNF_CardDataRow>(CardDataHandle.RowName, TEXT("GenericSkill_Sync")))
		{
			CurrentCardData = *Row;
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

	//  VFX & SFX — 시전자 본인 위치에 스폰
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (AvatarActor && World)
	{
		const FVector EffectLocation = AvatarActor->GetActorLocation();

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

	// 방어도 연산: BaseBlock + Dexterity(민첩)
	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (ASC)
	{
		const float Dexterity = ASC->GetNumericAttribute(UCNF_AttributeSet::GetDexterityAttribute());
		const float GainedBlock = CurrentCardData.BaseBlock + Dexterity;

		if (GenericBlockEffectClass)
		{
			// GE_GenericBlock 적용 — SetByCaller "Data.Block"
			FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(
				GenericBlockEffectClass, 1.0f, ASC->MakeEffectContext());

			if (SpecHandle.IsValid())
			{
				SpecHandle.Data->SetSetByCallerMagnitude(
					CNFTags::CNFData::Data_Block, GainedBlock);

				ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			}
		}
		else
		{
			// Fallback: Direct C++ Attribute 가산
			const float CurrentBlock = ASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), CurrentBlock + GainedBlock);
		}
	}

	// 정상 종료
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
