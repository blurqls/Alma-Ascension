// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_GenericPower.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

UCNF_Ability_GenericPower::UCNF_Ability_GenericPower()
{
	ComboRole  = FName("Power");
	bExhausted = true;	// 파워 카드는 시전 후 ExhaustPile로 이동 (재사용 불가)
}

// ─────────────────────────────────────────────────────────────────────────────
// ActivateAbility
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_Ability_GenericPower::ActivateAbility(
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
	if (CurrentCardData.BaseDamage <= 0.0f && !CardDataHandle.RowName.IsNone() && CardDataHandle.DataTable)
	{
		if (const FCNF_CardDataRow* Row = CardDataHandle.DataTable->FindRow<FCNF_CardDataRow>(CardDataHandle.RowName, TEXT("GenericPower_Sync")))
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

	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (ASC)
	{
		// 데이터테이블의 BaseDamage 수치만큼 영구 Strength 가산
		const float CurrentStrength = ASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), CurrentStrength + CurrentCardData.BaseDamage);
	}

	// 정상 종료 — bExhausted=true 이므로 DeckComponent::OnCardPlayed가 ExhaustPile로 라우팅
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
