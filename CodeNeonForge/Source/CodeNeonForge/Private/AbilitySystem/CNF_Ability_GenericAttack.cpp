// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_GenericAttack.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_GameInstance.h"
#include "AbilitySystemComponent.h"
#include "Tags/CNFGameplayTags.h"
#include "CodeNeonForge.h"

void UCNF_Ability_GenericAttack::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	FName BaseCardID;
	bool bIsUpgraded = false;
	FCNF_CardDataRow::ParseCardID(CurrentCardData.CardID, BaseCardID, bIsUpgraded);

	ACNF_BattleManager* BM = GetBattleManager();
	const int32 CardsPlayed = BM ? BM->TurnCardsPlayedCount : 1;
	const int32 EffectiveHitCount = CurrentCardData.GetEffectiveHitCount(bIsUpgraded);
	UAbilitySystemComponent* SourceASC = GetCasterASC();

	// 성유물 대미지 배율 소비 (예: 촉수 펜 10회 주기 2.0x, 아카베코 등)
	float RelicMultiplier = 1.0f;
	if (ACNF_CharacterBase* CasterChar = GetCasterCharacter())
	{
		if (UCNF_RelicComponent* RelicComp = CasterChar->FindComponentByClass<UCNF_RelicComponent>())
		{
			RelicMultiplier = RelicComp->ConsumeAttackDamageMultiplier();
		}
	}

	ACNF_CharacterBase* PrimaryTarget = nullptr;
	TArray<ACNF_CharacterBase*> TargetList = ResolveTargetEnemies(TriggerEventData, CurrentCardData.bTargetAllEnemies, PrimaryTarget);

	const bool bIsFiendFire = (CurrentCardData.ComboRole == ECNF_ComboRole::FiendFire);
	const bool bIsReaper = (CurrentCardData.ComboRole == ECNF_ComboRole::Reaper);
	const bool bIsOniSoraizan = (CurrentCardData.ComboRole == ECNF_ComboRole::OniSoraizan);
	const bool bIsOniChisouDenpa = (CurrentCardData.ComboRole == ECNF_ComboRole::OniChisouDenpa);
	const bool bIsOniSoraisen = (CurrentCardData.ComboRole == ECNF_ComboRole::OniSoraisen);
	const bool bIsOniTsuiraimou = (CurrentCardData.ComboRole == ECNF_ComboRole::OniTsuiraimou);

	// ─── 1. 공격 실행 (단일 / 광역 / 랜덤 다단 타격 / 악마의 피 / 사신의 낫) ───
	if (bIsFiendFire)
	{
		// 🛡️ 손패를 소멸시키기 전에 타겟 유효성 검증 및 기본 타겟 폴백 선행 (타겟 부재 시 손패 증발 방어)
		if (!PrimaryTarget || !PrimaryTarget->IsAlive())
		{
			if (BM)
			{
				PrimaryTarget = BM->GetDefaultEnemyTarget();
			}
		}

		if (!PrimaryTarget || !PrimaryTarget->IsAlive())
		{
			UE_LOG(LogCNF, Warning, TEXT("[GenericAttack] 악마의 피(FiendFire) 대상이 없어 시전 중단 (손패 소멸 방어)"));
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}

		if (UCNF_DeckComponent* DeckComp = GetCasterDeckComponent())
		{
			const TArray<FName> CardsToExhaust = DeckComp->Hand;
			DeckComp->Hand.Empty();
			const int32 HandCountToExhaust = CardsToExhaust.Num();

			for (const FName& CardToExhaust : CardsToExhaust)
			{
				DeckComp->ExhaustPile.Add(CardToExhaust);
				DeckComp->HandleCardExhaustedEffects(CardToExhaust);
			}

			// 🛡️ 손패가 모두 소멸되었으므로 UI 손패 위젯을 즉시 리프레시하여 유령 카드 잔류 방지
			DeckComp->OnCardDrawn.Broadcast(NAME_None);

			// 소멸시킨 카드 개수만큼 타겟 연타 공격
			for (int32 HitIdx = 0; HitIdx < HandCountToExhaust; ++HitIdx)
			{
				if (!PrimaryTarget || !PrimaryTarget->IsAlive()) break;

				PlayCardEffects(PrimaryTarget->GetActorLocation());
				const float Dmg = CalculateDamage(PrimaryTarget, SourceASC, CardsPlayed, RelicMultiplier);
				ApplyDamageToTarget(PrimaryTarget, Dmg, GenericDamageEffectClass);
			}

			UE_LOG(LogCNF, Log, TEXT("[GenericAttack] 악마의 피(FiendFire) 시전: %d장 손패 카드 소멸 ➔ %d회 연타 성공"),
				HandCountToExhaust, HandCountToExhaust);
		}
	}
	else if (bIsOniSoraizan)
	{
		if (PrimaryTarget && PrimaryTarget->IsAlive())
		{
			PlayCardEffects(PrimaryTarget->GetActorLocation());
			const float Dmg = CalculateDamage(PrimaryTarget, SourceASC, CardsPlayed, RelicMultiplier);
			ApplyDamageToTarget(PrimaryTarget, Dmg, GenericDamageEffectClass);
			ApplyShockToTarget(PrimaryTarget, 1.0f);
			UE_LOG(LogCNF, Log, TEXT("[GenericAttack] 귀창뢰참(OniSoraizan) 시전: 대상 %s에게 대미지 %.1f 및 감전 +1스택 부여"), *PrimaryTarget->GetName(), Dmg);
		}
	}
	else if (bIsOniChisouDenpa)
	{
		for (ACNF_CharacterBase* Enemy : GetAliveEnemies())
		{
			if (Enemy && Enemy->IsAlive())
			{
				PlayCardEffects(Enemy->GetActorLocation());
				const float Dmg = CalculateDamage(Enemy, SourceASC, CardsPlayed, RelicMultiplier);
				ApplyDamageToTarget(Enemy, Dmg, GenericDamageEffectClass);
				ApplyShockToTarget(Enemy, 1.0f);
				UE_LOG(LogCNF, Log, TEXT("[GenericAttack] 귀지주전파(OniChisouDenpa): 대상 %s에게 대미지 %.1f 및 감전 +1스택 부여"), *Enemy->GetName(), Dmg);
			}
		}
		UE_LOG(LogCNF, Log, TEXT("[GenericAttack] 귀지주전파(OniChisouDenpa) 시전 완료: 적 전체 광역 대미지 및 감전 +1스택 일괄 부여"));
	}
	else if (bIsOniSoraisen)
	{
		if (PrimaryTarget && PrimaryTarget->IsAlive())
		{
			PlayCardEffects(PrimaryTarget->GetActorLocation());
			const float ShockStacks = GetTargetShockStacks(PrimaryTarget);
			const float StackMultiplier = 1.0f + ShockStacks;
			const float Dmg = CalculateDamage(PrimaryTarget, SourceASC, CardsPlayed, RelicMultiplier) * StackMultiplier;
			ApplyDamageToTarget(PrimaryTarget, Dmg, GenericDamageEffectClass);
			ConsumeShockFromTarget(PrimaryTarget);
			UE_LOG(LogCNF, Log, TEXT("[GenericAttack] 귀쌍뢰섬(OniSoraisen) 시전: 대상 %s (감전 %.0f스택 비례 %.1fx 증폭) 대미지 %.1f 폭발! 감전 스택 소모 완료"),
				*PrimaryTarget->GetName(), ShockStacks, StackMultiplier, Dmg);
		}
	}
	else if (bIsOniTsuiraimou)
	{
		int32 HitCount = 0;
		for (ACNF_CharacterBase* Enemy : GetAliveEnemies())
		{
			if (Enemy && Enemy->IsAlive())
			{
				const float ShockStacks = GetTargetShockStacks(Enemy);
				if (ShockStacks > 0.0f)
				{
					HitCount++;
					PlayCardEffects(Enemy->GetActorLocation());
					const float StackMultiplier = 1.0f + ShockStacks;
					const float Dmg = CalculateDamage(Enemy, SourceASC, CardsPlayed, RelicMultiplier) * StackMultiplier;
					ApplyDamageToTarget(Enemy, Dmg, GenericDamageEffectClass);
					ConsumeShockFromTarget(Enemy);
					UE_LOG(LogCNF, Log, TEXT("[GenericAttack] 귀추뢰맹(OniTsuiraimou): 감전 대상 %s (%.0f스택 비례 %.1fx 증폭) 대미지 %.1f 폭발 및 감전 소모"),
						*Enemy->GetName(), ShockStacks, StackMultiplier, Dmg);
				}
			}
		}
		UE_LOG(LogCNF, Log, TEXT("[GenericAttack] 귀추뢰맹(OniTsuiraimou) 시전: 감전 상태 적 %d명에게 필중 폭발 대미지 시전 및 감전 스택 소모 완료"), HitCount);
	}
	else if (CurrentCardData.bTargetAllEnemies || bIsReaper)
	{
		float TotalUnblockedDmgHealed = 0.0f;
		TArray<ACNF_CharacterBase*> EnemiesToHit = TargetList;
		if (bIsReaper && EnemiesToHit.Num() == 0)
		{
			EnemiesToHit = GetAliveEnemies();
		}

		for (ACNF_CharacterBase* Enemy : EnemiesToHit)
		{
			if (Enemy && Enemy->IsAlive())
			{
				PlayCardEffects(Enemy->GetActorLocation());
				const float Dmg = CalculateDamage(Enemy, SourceASC, CardsPlayed, RelicMultiplier);
				const float UnblockedDmg = ApplyDamageToTarget(Enemy, Dmg, GenericDamageEffectClass);
				TotalUnblockedDmgHealed += UnblockedDmg;
			}
		}

		// 🌟 사신의 낫 (Reaper): 방어도에 막히지 않고 적 체력에 들어간 피해만큼 시전자 체력 회복
		if (bIsReaper && TotalUnblockedDmgHealed > 0.0f && SourceASC)
		{
			ACNF_CharacterBase* CasterChar = GetCasterCharacter();
			if (CasterChar && CasterChar->HasAuthority())
			{
				const float CurHP = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
				const float MaxHP = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
				const float NewHP = FMath::Min(MaxHP, CurHP + TotalUnblockedDmgHealed);
				SourceASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewHP);

				if (CasterChar->GetTeamID() == 0)
				{
					if (UWorld* World = GetWorld())
					{
						if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
						{
							GI->PlayerCurrentHP = NewHP;
						}
					}
				}

				UE_LOG(LogCNF, Log, TEXT("[GenericAttack] 사신의 낫(Reaper) 흡혈: 적 전체 %.1f 실제 체력 피해 흡수 ➔ HP 회복 (%.1f / %.1f)"),
					TotalUnblockedDmgHealed, NewHP, MaxHP);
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
			const float Dmg = CalculateDamage(HitTarget, SourceASC, CardsPlayed, RelicMultiplier);
			ApplyDamageToTarget(HitTarget, Dmg, GenericDamageEffectClass);

			// 🛡️ 표식 피니셔의 경우 첫 타격 즉시 표식을 소모하여 후속 다단 타격에 2배 대미지가 중복 적용되는 버그 방어
			if (CurrentCardData.ComboRole == ECNF_ComboRole::MarkFinisher && HitTarget)
			{
				if (UAbilitySystemComponent* TargetASC = HitTarget->GetAbilitySystemComponent())
				{
					if (TargetASC->HasMatchingGameplayTag(CNFTags::CNFStates::Status::Status_Mark))
					{
						TargetASC->RemoveLooseGameplayTag(CNFTags::CNFStates::Status::Status_Mark);
						HitTarget->UpdateStatusEffectWidget();
					}
				}
			}
		}
	}

	// ─── 2. 공통 카드 효과 일괄 적용 (방어도, 드로우, 마나, 디버프) ──────────────
	ApplyCommonCardPayload(PrimaryTarget, bIsUpgraded);

	// ─── 3. 조건부 연계 보상 (드롭킥 / 뒤꿈치 걸기) ────────────────────────────
	if (PrimaryTarget && PrimaryTarget->GetAbilitySystemComponent())
	{
		UAbilitySystemComponent* TargetASC = PrimaryTarget->GetAbilitySystemComponent();

		const bool bIsDropkick = (CurrentCardData.ComboRole == ECNF_ComboRole::Dropkick);
		const bool bIsHeelHook = (CurrentCardData.ComboRole == ECNF_ComboRole::HeelHook);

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

	// ─── 4. 표식 피니셔 (MarkFinisher) 시전 완료 후 표식 소모 ─────────────────
	if (CurrentCardData.ComboRole == ECNF_ComboRole::MarkFinisher && PrimaryTarget)
	{
		if (UAbilitySystemComponent* TargetASC = PrimaryTarget->GetAbilitySystemComponent())
		{
			TargetASC->RemoveLooseGameplayTag(CNFTags::CNFStates::Status::Status_Mark);
			PrimaryTarget->UpdateStatusEffectWidget();
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// ─────────────────────────────────────────────────────────────────────────────
// CalculateDamage
// ─────────────────────────────────────────────────────────────────────────────
float UCNF_Ability_GenericAttack::CalculateDamage(
	ACNF_CharacterBase* TargetChar, UAbilitySystemComponent* SourceASC, int32 TurnCardsPlayed, float RelicMultiplier) const
{
	FName BaseCardID;
	bool bIsUpgraded = false;
	int32 UpgradeLevel = 0;
	FCNF_CardDataRow::ParseCardID(CurrentCardData.CardID, BaseCardID, bIsUpgraded, UpgradeLevel);

	float BaseDmg = CurrentCardData.GetEffectiveDamage(UpgradeLevel);

	// 1. 표식 소비 피니셔 (MarkFinisher): 표식 소지 시 2배 대미지 (순수 계산 함수이므로 태그 소모는 ActivateAbility에서 실행)
	if (CurrentCardData.ComboRole == ECNF_ComboRole::MarkFinisher)
	{
		const FGameplayTag MarkTag = CNFTags::CNFStates::Status::Status_Mark;
		UAbilitySystemComponent* TargetASC = TargetChar ? TargetChar->GetAbilitySystemComponent() : nullptr;
		if (TargetASC && TargetASC->HasMatchingGameplayTag(MarkTag))
		{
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
	case ECNF_DamageScalingType::ExhaustPileCount:
	{
		if (const UCNF_DeckComponent* DeckComp = GetCasterDeckComponent())
		{
			const int32 ExhaustCount = DeckComp->ExhaustPile.Num();
			BaseDmg += (static_cast<float>(ExhaustCount) * Multiplier);
		}
		break;
	}
	case ECNF_DamageScalingType::MissingHealth:
	{
		if (SourceASC)
		{
			const float CurHP = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			const float MaxHP = SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
			const float MissingHP = FMath::Max(0.0f, MaxHP - CurHP);
			BaseDmg += (MissingHP * Multiplier);
		}
		break;
	}
	default:
		break;
	}

	// 3. 성유물 대미지 배율 적용 (촉수 펜 / 아카베코 등 공격 주기 증폭)
	if (RelicMultiplier > 0.0f && !FMath::IsNearlyEqual(RelicMultiplier, 1.0f))
	{
		const float Strength = SourceASC ? SourceASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute()) : 0.0f;
		// Slay the Spire 룰: 성유물 배율(펜 촉 2배 등)은 시전자의 힘(Strength)을 포함한 총 공격력에 적용됨
		BaseDmg = (BaseDmg + Strength) * RelicMultiplier - Strength;
		BaseDmg = FMath::Max(0.0f, BaseDmg);
		UE_LOG(LogCNF, Log, TEXT("[GenericAttack] 성유물 대미지 배율 적용 (힘 %.1f 반영): x%.2f ➔ 최종 BaseDmg=%.1f"), Strength, RelicMultiplier, BaseDmg);
	}

	return BaseDmg;
}

