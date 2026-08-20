// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_GenericAttack.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Core/CNF_BattleManager.h"
#include "AbilitySystemComponent.h"
#include "Tags/CNFGameplayTags.h"
#include "CodeNeonForge.h"

void UCNF_Ability_GenericAttack::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	PlayCardCastMontage();

	FName BaseCardID;
	bool bIsUpgraded = false;
	FCNF_CardDataRow::ParseCardID(CurrentCardData.CardID, BaseCardID, bIsUpgraded);

	ACNF_BattleManager* BM = GetBattleManager();
	const int32 CardsPlayed = BM ? BM->TurnCardsPlayedCount : 1;
	const int32 EffectiveHitCount = CurrentCardData.GetEffectiveHitCount(bIsUpgraded);
	UAbilitySystemComponent* SourceASC = GetCasterASC();

	ACNF_CharacterBase* PrimaryTarget = nullptr;
	TArray<ACNF_CharacterBase*> TargetList = ResolveTargetEnemies(TriggerEventData, CurrentCardData.bTargetAllEnemies, PrimaryTarget);

	// ─── 1. 공격 실행 (단일 / 광역 / 랜덤 다단 타격) ──────────────────────────
	if (CurrentCardData.bTargetAllEnemies)
	{
		for (ACNF_CharacterBase* Enemy : TargetList)
		{
			if (Enemy && Enemy->IsAlive())
			{
				PlayCardEffects(Enemy->GetActorLocation());
				const float Dmg = CalculateDamage(Enemy, SourceASC, CardsPlayed);
				ApplyDamageToTarget(Enemy, Dmg, GenericDamageEffectClass);
			}
		}
	}
	else
	{
		for (int32 HitIdx = 0; HitIdx < EffectiveHitCount; ++HitIdx)
		{
			ACNF_CharacterBase* HitTarget = PrimaryTarget;
			if (CurrentCardData.bRandomEnemyTarget)
			{
				TArray<ACNF_CharacterBase*> AliveEnemies = GetAliveEnemies();
				if (AliveEnemies.Num() > 0)
				{
					HitTarget = AliveEnemies[FMath::RandRange(0, AliveEnemies.Num() - 1)];
				}
			}

			if (!HitTarget || !HitTarget->IsAlive()) break;

			PlayCardEffects(HitTarget->GetActorLocation());
			const float Dmg = CalculateDamage(HitTarget, SourceASC, CardsPlayed);
			ApplyDamageToTarget(HitTarget, Dmg, GenericDamageEffectClass);
		}
	}

	// ─── 2. 공통 카드 효과 일괄 적용 (방어도, 드로우, 마나, 디버프) ──────────────
	ApplyCommonCardPayload(PrimaryTarget, bIsUpgraded);

	// ─── 3. 조건부 연계 보상 (드롭킥 / 뒤꿈치 걸기) ────────────────────────────
	if (PrimaryTarget && PrimaryTarget->GetAbilitySystemComponent())
	{
		UAbilitySystemComponent* TargetASC = PrimaryTarget->GetAbilitySystemComponent();
		static const FName DropkickName = TEXT("Dropkick");
		static const FName HeelHookName = TEXT("HeelHook");

		const bool bIsDropkick = (CurrentCardData.ComboRole == DropkickName || CurrentCardData.CardID.ToString().Contains(TEXT("Dropkick")));
		const bool bIsHeelHook = (CurrentCardData.ComboRole == HeelHookName || CurrentCardData.CardID.ToString().Contains(TEXT("HeelHook")));

		if (bIsDropkick && TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute()) > 0.0f)
		{
			ApplyGainEnergy(1);
			ApplyDrawCards(1);
			UE_LOG(LogCNF, Log, TEXT("[GenericAttack] 드롭킥 조건 만족: +1 에너지, +1 드로우"));
		}
		else if (bIsHeelHook && TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute()) > 0.0f)
		{
			ApplyGainEnergy(1);
			ApplyDrawCards(1);
			UE_LOG(LogCNF, Log, TEXT("[GenericAttack] 뒤꿈치 걸기 조건 만족: +1 에너지, +1 드로우"));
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
	FName BaseCardID;
	bool bIsUpgraded = false;
	int32 UpgradeLevel = 0;
	FCNF_CardDataRow::ParseCardID(CurrentCardData.CardID, BaseCardID, bIsUpgraded, UpgradeLevel);

	float BaseDmg = CurrentCardData.GetEffectiveDamage(UpgradeLevel);

	// 1. 표식 소비 피니셔 (MarkFinisher): 표식 소지 시 2배 대미지 및 표식 소모
	static const FName MarkFinisherName = TEXT("MarkFinisher");
	if (CurrentCardData.ComboRole == MarkFinisherName)
	{
		const FGameplayTag MarkTag = CNFTags::CNFStates::Status::Status_Mark;
		UAbilitySystemComponent* TargetASC = TargetChar ? TargetChar->GetAbilitySystemComponent() : nullptr;
		if (TargetASC && TargetASC->HasMatchingGameplayTag(MarkTag))
		{
			TargetASC->RemoveLooseGameplayTag(MarkTag);
			BaseDmg *= 2.0f;
		}
	}

	// 2. 범용 데이터 주도형 스케일링 규칙 (Data-Driven Damage Scaling)
	const float Multiplier = CurrentCardData.GetEffectiveScaleMultiplier(bIsUpgraded);

	switch (CurrentCardData.ScalingType)
	{
	case ECNF_DamageScalingType::CurrentBlock:
	{
		const float CurrentBlock = SourceASC ? SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute()) : 0.0f;
		BaseDmg += (CurrentBlock * Multiplier);
		break;
	}
	case ECNF_DamageScalingType::DeckKeywordCount:
	{
		if (const UCNF_DeckComponent* DeckComp = GetCasterDeckComponent())
		{
			int32 MatchCount = 0;
			const FString Keyword = CurrentCardData.ScaleKeyword.IsEmpty() ? TEXT("Strike") : CurrentCardData.ScaleKeyword;
			for (const FName& CardID : DeckComp->MasterDeck)
			{
				if (CardID.ToString().Contains(Keyword))
				{
					MatchCount++;
				}
			}
			BaseDmg += (MatchCount * Multiplier);
		}
		break;
	}
	case ECNF_DamageScalingType::StrengthMultiplier:
	{
		const float Strength = SourceASC ? SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute()) : 0.0f;
		BaseDmg += FMath::Max(0.0f, Strength * FMath::Max(0.0f, Multiplier - 1.0f));
		break;
	}
	case ECNF_DamageScalingType::TurnCardsPlayed:
	{
		BaseDmg += (static_cast<float>(TurnCardsPlayed) * Multiplier);
		break;
	}
	default:
		// 레거시 ComboRole 호환 지원
		static const FName ShieldFinisherName = TEXT("ShieldFinisher");
		static const FName ChainFinisherName  = TEXT("ChainFinisher");

		if (CurrentCardData.ComboRole == ShieldFinisherName)
		{
			const float CurrentBlock = SourceASC ? SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute()) : 0.0f;
			BaseDmg = FMath::Max(BaseDmg, CurrentBlock * 2.0f);
		}
		else if (CurrentCardData.ComboRole == ChainFinisherName)
		{
			BaseDmg += (static_cast<float>(TurnCardsPlayed) * 4.0f);
		}
		break;
	}

	return BaseDmg;
}

