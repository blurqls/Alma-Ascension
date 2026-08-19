// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_GenericPower.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Character/CNF_CharacterBase.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "CodeNeonForge.h"

UCNF_Ability_GenericPower::UCNF_Ability_GenericPower()
{
	// 파워 카드는 항상 시전 후 ExhaustPile로 이동 (재사용 불가). DataTable의 bExhaust와 무관하게
	// "이 어빌리티 클래스 자체가 파워 타입이다"라는 고정 규칙이라 CDO 기본값으로 유지.
	CurrentCardData.bExhaust = true;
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
	ACNF_CharacterBase* AvatarChar = Cast<ACNF_CharacterBase>(GetAvatarActorFromActorInfo());

	// 1. 턴 지속형 파워 버프인 경우 (TurnBuffEffect != None) -> 캐릭터의 ActiveTurnBuffs에 등록
	if (CurrentCardData.TurnBuffEffect != ECNF_TurnBuffEffect::None && AvatarChar)
	{
		const float PowerValue = (CurrentCardData.TurnBuffValue > 0.0f) ? CurrentCardData.TurnBuffValue : CurrentCardData.BaseDamage;
		AvatarChar->AddTurnBuff(CurrentCardData.TurnBuffEffect, PowerValue, CurrentCardData.CardID);
		UE_LOG(LogCNF, Log, TEXT("[GenericPower] 턴 지속 파워 등록: EffectType=%d, Value=%.1f, CardID=%s"),
			(int32)CurrentCardData.TurnBuffEffect, PowerValue, *CurrentCardData.CardID.ToString());
	}
	// 2. 즉시 발동형 파워인 경우 (예: 발화 등) -> 즉시 영구 힘 가산
	else if (ASC)
	{
		const float BuffVal = (CurrentCardData.BaseDamage > 0.0f) ? CurrentCardData.BaseDamage : CurrentCardData.TurnBuffValue;
		if (BuffVal > 0.0f)
		{
			const float CurrentStrength = ASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), CurrentStrength + BuffVal);
			UE_LOG(LogCNF, Log, TEXT("[GenericPower] 즉시 파워 발동: 영구 힘 +%.1f (현재 총 힘: %.1f)"),
				BuffVal, CurrentStrength + BuffVal);
		}
	}

	// 정상 종료 — bExhausted=true 이므로 DeckComponent::OnCardPlayed가 ExhaustPile로 라우팅
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
