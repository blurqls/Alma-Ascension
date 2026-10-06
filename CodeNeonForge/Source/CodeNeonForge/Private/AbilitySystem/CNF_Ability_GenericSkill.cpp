// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_Ability_GenericSkill.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_AIController.h"
#include "Component/CNF_DeckComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Tags/CNFGameplayTags.h"
#include "CodeNeonForge.h"

UCNF_Ability_GenericSkill::UCNF_Ability_GenericSkill()
{
}

void UCNF_Ability_GenericSkill::ActivateAbility(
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

	if (ACNF_CharacterBase* Caster = GetCasterCharacter())
	{
		PlayCardEffects(Caster->GetActorLocation());
	}

	FName BaseCardID;
	bool bIsUpgraded = false;
	FCNF_CardDataRow::ParseCardID(CurrentCardData.CardID, BaseCardID, bIsUpgraded);

	ACNF_CharacterBase* PrimaryTarget = nullptr;
	ResolveTargetEnemies(TriggerEventData, CurrentCardData.bTargetAllEnemies, PrimaryTarget);

	// 1. 공통 스킬 효과 일괄 적용 (방어도 + 드로우 + 마나 + 단일/광역 디버프 및 힘 감소)
	ApplyCommonCardPayload(PrimaryTarget, bIsUpgraded);

	// 2. 표식 폭파 (MarkDetonation): 표식이 있는 모든 적을 폭파하여 피해 적용 후 표식 소모
	if (CurrentCardData.ComboRole == ECNF_ComboRole::MarkDetonation || CurrentCardData.CardID.ToString().Contains(TEXT("MarkDetonation")))
	{
		const float Dmg = (CurrentCardData.BaseDamage > 0.0f) ? CurrentCardData.GetEffectiveDamage(bIsUpgraded) : (bIsUpgraded ? 26.0f : 20.0f);
		const FGameplayTag MarkTag = CNFTags::CNFStates::Status::Status_Mark;
		for (ACNF_CharacterBase* Enemy : GetAliveEnemies())
		{
			if (Enemy && Enemy->IsAlive() && Enemy->GetAbilitySystemComponent())
			{
				UAbilitySystemComponent* TargetASC = Enemy->GetAbilitySystemComponent();
				if (TargetASC && TargetASC->HasMatchingGameplayTag(MarkTag))
				{
					TargetASC->RemoveLooseGameplayTag(MarkTag);
					PlayCardEffects(Enemy->GetActorLocation());
					ApplyDamageToTarget(Enemy, Dmg);
					UE_LOG(LogCNF, Log, TEXT("[GenericSkill] 표식 폭파 발동: %s 대상 %.1f 피해"), *Enemy->GetName(), Dmg);
				}
			}
		}
	}

	// 3. 무장 강화 (Armaments): 손패의 미강화 카드를 1장 (강화 시 손패 전체) 이번 전투 동안 강화
	if (CurrentCardData.ComboRole == ECNF_ComboRole::Armaments)
	{
		if (UCNF_DeckComponent* DeckComp = GetCasterDeckComponent())
		{
			TArray<int32> UpgradeableIndices;
			for (int32 i = 0; i < DeckComp->Hand.Num(); ++i)
			{
				const FName CardID = DeckComp->Hand[i];
				FName DummyBaseID;
				bool bCardIsUpgraded = false;
				FCNF_CardDataRow::ParseCardID(CardID, DummyBaseID, bCardIsUpgraded);

				if (!bCardIsUpgraded && !CardID.IsNone())
				{
					UpgradeableIndices.Add(i);
				}
			}

			if (UpgradeableIndices.Num() > 0)
			{
				UAbilitySystemComponent* CasterASC = GetCasterASC();
				ACNF_CharacterBase* CasterChar = GetCasterCharacter();

				auto UpgradeSingleCard = [&](int32 HandIdx)
				{
					const FName OldID = DeckComp->Hand[HandIdx];
					const FName UpgradedID = FCNF_CardDataRow::MakeUpgradedCardID(OldID);
					DeckComp->Hand[HandIdx] = UpgradedID;

					// 새 강화 카드의 GAS 어빌리티 동적 즉시 등록
					if (CasterASC && DeckComp->CardDataTable)
					{
						FName CardBaseID;
						bool bUpgraded = false;
						FCNF_CardDataRow::ParseCardID(UpgradedID, CardBaseID, bUpgraded);
						if (const FCNF_CardDataRow* Row = DeckComp->CardDataTable->FindRow<FCNF_CardDataRow>(CardBaseID, TEXT("ArmamentsUpgrade")))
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
								if (!bHasAbility)
								{
									if (CasterChar && CasterChar->HasAuthority())
									{
										FGameplayAbilitySpec AbilitySpec(Row->AbilityClass, 1, -1, CasterChar);
										CasterASC->GiveAbility(AbilitySpec);
									}
								}
							}
						}
					}
					UE_LOG(LogCNF, Log, TEXT("[GenericSkill] 무장 강화: 손패 카드 강화 %s -> %s"), *OldID.ToString(), *UpgradedID.ToString());
				};

				if (bIsUpgraded)
				{
					// 강화된 C_33_Armaments+ : 손패의 모든 미강화 카드 강화
					for (int32 HandIdx : UpgradeableIndices)
					{
						UpgradeSingleCard(HandIdx);
					}
				}
				else
				{
					// 기본 C_33_Armaments : 손패 미강화 카드 중 무작위 1장 강화
					const int32 RandIdx = FMath::RandRange(0, UpgradeableIndices.Num() - 1);
					UpgradeSingleCard(UpgradeableIndices[RandIdx]);
				}

				// UI 손패 갱신 브로드캐스트
				DeckComp->OnCardDrawn.Broadcast(NAME_None);
			}
		}
	}

	// 4. 화염 장막 (FlameBarrier): 방어도 획득 및 이번 턴 피격 시 반사 4딜 (강화 시 6딜)
	if (CurrentCardData.TurnBuffEffect == ECNF_TurnBuffEffect::FlameBarrier)
	{
		const float RetaliationDmg = bIsUpgraded ? 6.0f : 4.0f;
		if (ACNF_CharacterBase* Caster = GetCasterCharacter())
		{
			Caster->AddTurnBuff(ECNF_TurnBuffEffect::FlameBarrier, RetaliationDmg, CurrentCardData.CardID);
			UE_LOG(LogCNF, Log, TEXT("[GenericSkill] 화염 장막 활성화: 이번 턴 피격당할 때마다 공격자에게 %.1f 반사 피해"), RetaliationDmg);
		}
	}

	// 5. 약점 포착 (SpotWeakness): 대상 적이 공격 의도일 경우 이번 턴 한정 힘 +3 (강화 시 +4) 임시 획득
	if (CurrentCardData.ComboRole == ECNF_ComboRole::SpotWeakness)
	{
		if (PrimaryTarget)
		{
			bool bIsEnemyAttacking = false;
			if (ACNF_AIController* AIC = Cast<ACNF_AIController>(PrimaryTarget->GetController()))
			{
				bIsEnemyAttacking = (AIC->CurrentIntent.IntentType == ECNF_EnemyIntentType::Attack);
			}

			// 🛡️ 대상 적이 스턴이거나 감전 4스택 이상인 경우 이번 턴 공격이 확정 스킵되므로 약점 포착 발동 방어
			if (UAbilitySystemComponent* TargetASC = PrimaryTarget->GetAbilitySystemComponent())
			{
				const float StunVal = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetStunnedAttribute());
				const float ShockVal = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetShockAttribute());
				if (StunVal > 0.0f || ShockVal >= 4.0f)
				{
					bIsEnemyAttacking = false;
				}
			}

			if (bIsEnemyAttacking)
			{
				const float TempStrValue = bIsUpgraded ? 4.0f : 3.0f;
				if (ACNF_CharacterBase* Caster = GetCasterCharacter())
				{
					if (Caster->HasAuthority())
					{
						if (UAbilitySystemComponent* CasterASC = GetCasterASC())
						{
							const float CurStr = CasterASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
							CasterASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), CurStr + TempStrValue);
							Caster->AddTurnBuff(ECNF_TurnBuffEffect::TempStrength, TempStrValue, CurrentCardData.CardID);
							UE_LOG(LogCNF, Log, TEXT("[GenericSkill] 약점 포착 성공: 대상(%s) 공격 의도 확인 ➔ 이번 턴 한정 임시 힘 +%.1f 부여"),
								*PrimaryTarget->GetName(), TempStrValue);
						}
					}
				}
			}
			else
			{
				UE_LOG(LogCNF, Log, TEXT("[GenericSkill] 약점 포착 실패: 대상(%s)이 공격 의도가 아님"), *PrimaryTarget->GetName());
			}
		}
	}

	// 6. 아수라장 (Havoc): 뽑을 카드 더미(Deck) 맨 위 카드를 마나 비용 없이 무료 시전 후 소멸(Exhaust)
	if (CurrentCardData.ComboRole == ECNF_ComboRole::Havoc)
	{
		if (UCNF_DeckComponent* DeckComp = GetCasterDeckComponent())
		{
			// 덱이 비어있다면 버림 더미를 셔플하여 덱 재생성
			if (DeckComp->Deck.Num() == 0 && DeckComp->DiscardPile.Num() > 0)
			{
				DeckComp->ShuffleDiscardPileIntoDeck();
			}

			if (DeckComp->Deck.Num() > 0)
			{
				// 덱 맨 위 카드 추출
				const FName TopCardID = DeckComp->Deck.Pop();

				FName TopBaseID;
				bool bTopCardUpgraded = false;
				FCNF_CardDataRow::ParseCardID(TopCardID, TopBaseID, bTopCardUpgraded);

				if (DeckComp->CardDataTable)
				{
					if (const FCNF_CardDataRow* Row = DeckComp->CardDataTable->FindRow<FCNF_CardDataRow>(TopBaseID, TEXT("HavocTopCardPlay")))
					{
						if (Row->AbilityClass)
						{
							UAbilitySystemComponent* CasterASC = GetCasterASC();
							ACNF_CharacterBase* CasterChar = GetCasterCharacter();

							if (CasterASC)
							{
								FGameplayAbilitySpec* Spec = CasterASC->FindAbilitySpecFromClass(Row->AbilityClass);
								if (!Spec && CasterChar && CasterChar->HasAuthority())
								{
									const FGameplayAbilitySpecHandle NewHandle = CasterASC->GiveAbility(FGameplayAbilitySpec(Row->AbilityClass, 1, -1, CasterChar));
									Spec = CasterASC->FindAbilitySpecFromHandle(NewHandle);
								}

								if (Spec)
								{
									// 마나 코스트 0 무료 시전 데이터 주입
									UCNF_Ability_CardBase* AbilityInstance = Cast<UCNF_Ability_CardBase>(Spec->GetPrimaryInstance());
									if (!AbilityInstance && Spec->Ability)
									{
										// 아직 인스턴스화되지 않은 InstancedPerActor 어빌리티를 사전 인스턴스화
										AbilityInstance = NewObject<UCNF_Ability_CardBase>(CasterChar, Spec->Ability->GetClass());
										Spec->NonReplicatedInstances.Add(AbilityInstance);
										AbilityInstance->OnGiveAbility(CasterASC->AbilityActorInfo.Get(), *Spec);
									}

									if (AbilityInstance)
									{
										FCNF_CardDataRow EffectiveRow = *Row;
										EffectiveRow.CardID = TopCardID;
										EffectiveRow.EnergyCost = 0;
										AbilityInstance->SetCardData(EffectiveRow);
										AbilityInstance->bBypassHandRollback = true;
									}

									FGameplayEventData EventData;
									EventData.Target = PrimaryTarget;
									EventData.Instigator = CasterChar;

									CasterASC->TriggerAbilityFromGameplayEvent(Spec->Handle, CasterASC->AbilityActorInfo.Get(), FGameplayTag(), &EventData, *CasterASC);
								}
							}
						}
					}
				}

				// 시전 후 무조건 소멸(Exhaust) 덱으로 이동
				DeckComp->ExhaustPile.Add(TopCardID);
				DeckComp->HandleCardExhaustedEffects(TopCardID);

				UE_LOG(LogCNF, Log, TEXT("[GenericSkill] 아수라장(Havoc) 성공: 덱 맨 위 카드(%s) 무료 시전 후 소멸!"), *TopCardID.ToString());
			}
			else
			{
				UE_LOG(LogCNF, Warning, TEXT("[GenericSkill] 아수라장(Havoc) 실패: 덱과 버림 더미에 카드가 없음"));
			}
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


