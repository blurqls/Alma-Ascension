// Fill out your copyright notice in the Description page of Project Settings.

#include "Component/CNF_RelicComponent.h"
#include "Character/CNF_CharacterBase.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_BattleManager.h"
#include "Component/CNF_DeckComponent.h"
#include "Data/CNF_CardDataRow.h"
#include "Kismet/GameplayStatics.h"
#include "Math/UnrealMathUtility.h"
#include "CodeNeonForge.h"

UCNF_RelicComponent::UCNF_RelicComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCNF_RelicComponent::ProcessOnAcquireEffects(const FCNF_RelicItem& Item)
{
	const FCNF_RelicDataRow* Row = FindRelicRow(Item.RelicID);
	if (!Row)
	{
		return;
	}

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	// 1. 유물 획득 즉시 골드 보너스 연산
	if (Row->AcquireGoldBonus != 0)
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(OwnerActor->GetGameInstance()))
		{
			GI->AddGold(Row->AcquireGoldBonus);
			UE_LOG(LogCNF, Log, TEXT("[RelicComponent] 유물(%s) 획득 즉시 골드 연산: %+d (최종 골드: %d)"),
				*Row->RelicName.ToString(), Row->AcquireGoldBonus, GI->PlayerGold);
		}
	}

	// 2. 유물 획득 즉시 최대 체력 영구 증가 및 체력 회복
	if (ACNF_CharacterBase* Char = Cast<ACNF_CharacterBase>(OwnerActor))
	{
		if (UAbilitySystemComponent* ASC = Char->GetAbilitySystemComponent())
		{
			UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(OwnerActor->GetGameInstance());

			if (Row->AcquireMaxHealthBonus != 0.f)
			{
				const float CurMax = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
				const float NewMax = FMath::Max(1.f, CurMax + Row->AcquireMaxHealthBonus);
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetMaxHealthAttribute(), NewMax);
				if (GI)
				{
					GI->PlayerMaxHP = NewMax;
				}
				UE_LOG(LogCNF, Log, TEXT("[RelicComponent] 유물(%s) 획득 즉시 MaxHP 영구 증가: %+.0f (최종 MaxHP: %.0f)"),
					*Row->RelicName.ToString(), Row->AcquireMaxHealthBonus, NewMax);
			}

			if (Row->AcquireHealBonus != 0.f)
			{
				const float CurMax = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
				const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
				const float NewHP = FMath::Clamp(CurHP + Row->AcquireHealBonus, 0.f, CurMax);
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewHP);
				if (GI)
				{
					GI->PlayerCurrentHP = NewHP;
				}
				UE_LOG(LogCNF, Log, TEXT("[RelicComponent] 유물(%s) 획득 즉시 HP 회복: %+.0f (최종 HP: %.0f)"),
					*Row->RelicName.ToString(), Row->AcquireHealBonus, NewHP);
			}
		}
	}
}

const FCNF_RelicDataRow* UCNF_RelicComponent::FindRelicRow(FName RelicID, bool bIsTimed) const
{
	UDataTable* Table = bIsTimed ? TimedRelicDataTable : RelicDataTable;
	if (!Table || RelicID.IsNone())
	{
		return nullptr;
	}
	return Table->FindRow<FCNF_RelicDataRow>(RelicID, TEXT("CNF_RelicComponent"));
}

TArray<FCNF_RelicItem> UCNF_RelicComponent::FilterRelicPool(const TArray<FCNF_RelicItem>& Pool) const
{
	TSet<FName> OwnedIDs;
	for (const FCNF_RelicItem& Owned : Relics)
	{
		OwnedIDs.Add(Owned.RelicID);
	}

	TArray<FCNF_RelicItem> Filtered;
	for (const FCNF_RelicItem& Item : Pool)
	{
		if (!Item.bIsRecipeExclusive && !OwnedIDs.Contains(Item.RelicID))
		{
			Filtered.Add(Item);
		}
	}
	return Filtered;
}

bool UCNF_RelicComponent::CheckRecipeMatch(const TArray<FName>& IngredientIDs, FName& OutResultID) const
{
	if (!RecipeDataTable || IngredientIDs.IsEmpty())
	{
		return false;
	}

	TArray<FName> SortedInput = IngredientIDs;
	SortedInput.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });

	bool bMatched = false;
	RecipeDataTable->ForeachRow<FCNF_RelicRecipeRow>(
		TEXT("CheckRecipeMatch"),
		[&](const FName& /*Key*/, const FCNF_RelicRecipeRow& Row)
		{
			if (bMatched || Row.IngredientRelicIDs.Num() != SortedInput.Num())
			{
				return;
			}

			TArray<FName> SortedRecipe = Row.IngredientRelicIDs;
			SortedRecipe.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });

			if (SortedRecipe == SortedInput)
			{
				OutResultID = Row.ResultRelicID;
				bMatched    = true;
			}
		});

	return bMatched;
}

void UCNF_RelicComponent::ConsumeIngredients(const TArray<int32>& IngredientIndices)
{
	TArray<int32> UniqueSorted = IngredientIndices;
	// 중복 인덱스 제거 후 내림차순 정렬하여 안전하게 RemoveAt 실행
	UniqueSorted.Sort([](int32 A, int32 B) { return A > B; });

	int32 LastIdx = -1;
	for (int32 Idx : UniqueSorted)
	{
		if (Idx != LastIdx && Relics.IsValidIndex(Idx))
		{
			Relics.RemoveAt(Idx);
			LastIdx = Idx;
		}
	}
}

FCNF_RelicItem UCNF_RelicComponent::MakeRelicItem(FName RelicID) const
{
	FCNF_RelicItem Item;
	Item.RelicID = RelicID;

	if (const FCNF_RelicDataRow* Row = FindRelicRow(RelicID))
	{
		Item.bIsRecipeExclusive = Row->bIsRecipeExclusive;
	}

	return Item;
}



FCNF_RelicItem UCNF_RelicComponent::SynthesizeWithRecipe(
	const TArray<int32>&          IngredientIndices,
	const TArray<FCNF_RelicItem>& RandomFallbackPool)
{
	
	TArray<FName> IngredientIDs;
	for (int32 Idx : IngredientIndices)
	{
		if (Relics.IsValidIndex(Idx))
		{
			IngredientIDs.Add(Relics[Idx].RelicID);
		}
	}

	FCNF_RelicItem ResultRelic;
	FName ResultID;

	
	if (CheckRecipeMatch(IngredientIDs, ResultID))
	{
		ResultRelic = MakeRelicItem(ResultID);
	}
	else
	{
		
		TArray<FCNF_RelicItem> ValidPool = FilterRelicPool(RandomFallbackPool);
		if (ValidPool.Num() > 0)
		{
			ResultRelic = ValidPool[FMath::RandRange(0, ValidPool.Num() - 1)];
		}
	}

	// 🛡️ 유효한 합성 결과 유물이 없으면 플레이어의 3개 재료 유물 소모를 중단하고 반환 (영구 증발 결함 방어)
	if (ResultRelic.RelicID.IsNone())
	{
		UE_LOG(LogCNF, Warning, TEXT("[RelicComponent] SynthesizeWithRecipe: 유효한 합성 결과 유물이 없어 재료 소모를 중단합니다."));
		return ResultRelic;
	}

	ConsumeIngredients(IngredientIndices);

	if (!ResultRelic.RelicID.IsNone())
	{
		Relics.Add(ResultRelic);
		CardPlayCounters.Add(ResultRelic.RelicID, 0);
		ProcessOnAcquireEffects(ResultRelic);
		OnRelicObtained.Broadcast(ResultRelic);

		// GameInstance 세션 동기화
		if (const AActor* OwnerActor = GetOwner())
		{
			if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(OwnerActor->GetGameInstance()))
			{
				for (const FName& InID : IngredientIDs)
				{
					GI->AcquiredRelicIDs.RemoveSingle(InID);
				}
				GI->AcquiredRelicIDs.AddUnique(ResultRelic.RelicID);
				GI->SaveSession();
			}
		}
	}

	return ResultRelic;
}



FCNF_RelicItem UCNF_RelicComponent::GrantRandomRelic(const TArray<FCNF_RelicItem>& CandidatePool)
{
	TArray<FCNF_RelicItem> ValidPool = FilterRelicPool(CandidatePool);

	FCNF_RelicItem ResultRelic;
	if (ValidPool.Num() > 0)
	{
		ResultRelic = ValidPool[FMath::RandRange(0, ValidPool.Num() - 1)];
		Relics.Add(ResultRelic);
		CardPlayCounters.Add(ResultRelic.RelicID, 0);
		ProcessOnAcquireEffects(ResultRelic);
		OnRelicObtained.Broadcast(ResultRelic);

		// GameInstance 세션 동기화
		if (const AActor* OwnerActor = GetOwner())
		{
			if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(OwnerActor->GetGameInstance()))
			{
				GI->AcquiredRelicIDs.AddUnique(ResultRelic.RelicID);
				GI->SaveSession();
			}
		}
	}

	return ResultRelic;
}



void UCNF_RelicComponent::GrantTimedRelic(FName TimedRelicID)
{
	const FCNF_RelicDataRow* Row = FindRelicRow(TimedRelicID, true);
	if (!Row)
	{
		UE_LOG(LogCNF, Warning, TEXT("[RelicComponent] GrantTimedRelic 실패: TimedRelicDataTable에서 %s 를 찾을 수 없음"),
			*TimedRelicID.ToString());
		return;
	}

	AActor* OwnerActor = GetOwner();
	UCNF_GameInstance* GI = OwnerActor ? Cast<UCNF_GameInstance>(OwnerActor->GetGameInstance()) : nullptr;

	FCNF_RelicItem Item;
	Item.RelicID = TimedRelicID;
	Item.bIsTimed = true;
	Item.bIsActive = true;
	Item.RemainingTriggers = (Row->ExpireScope == ECNF_TimedRelicExpireScope::BattleCount) ? Row->MaxTriggerCount : -1;
	Item.GrantedAtFloor = GI ? GI->CurrentBabelFloor : -1;

	Relics.Add(Item);
	CardPlayCounters.Add(Item.RelicID, 0);

	if (GI)
	{
		FCNF_TimedRelicState State;
		State.RelicID = Item.RelicID;
		State.RemainingTriggers = Item.RemainingTriggers;
		State.GrantedAtFloor = Item.GrantedAtFloor;
		GI->ActiveTimedRelics.Add(State);
	}

	// 의식류 유물: 지급 즉시 최대 체력을 깎는다(제물). 영구 소실 - 유물이 만료되어도 복구되지 않는다.
	if (Row->SacrificeMaxHealthDelta != 0.f)
	{
		if (ACNF_CharacterBase* Char = Cast<ACNF_CharacterBase>(OwnerActor))
		{
			if (UAbilitySystemComponent* ASC = Char->GetAbilitySystemComponent())
			{
				const float CurMax = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
				const float NewMax = FMath::Max(1.f, CurMax + Row->SacrificeMaxHealthDelta);
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetMaxHealthAttribute(), NewMax);

				const float CurHealth = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
				const float NewHealth = FMath::Clamp(CurHealth + Row->SacrificeMaxHealthDelta, 0.f, NewMax);
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewHealth);

				if (GI)
				{
					GI->PlayerMaxHP = NewMax;
					GI->PlayerCurrentHP = NewHealth;
					GI->SaveSession();
				}
			}
		}
	}

	OnRelicObtained.Broadcast(Item);
}



void UCNF_RelicComponent::OnBattleStart()
{
	CardPlayCounters.Empty();

	AActor* OwnerActor = GetOwner();
	UCNF_GameInstance* GI = OwnerActor ? Cast<UCNF_GameInstance>(OwnerActor->GetGameInstance()) : nullptr;

	// 저주 유물의 "적에게 취약 부여" 처럼 적을 대상으로 하는 효과에 쓸 생존 적 목록을 미리 수집
	TArray<ACNF_CharacterBase*> AliveEnemies;
	if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
	{
		for (const TObjectPtr<ACNF_CharacterBase>& Combatant : BM->Combatants)
		{
			if (Combatant && Combatant->GetTeamID() != 0 && Combatant->IsAlive())
			{
				AliveEnemies.Add(Combatant);
			}
		}
	}

	// 저주류 유물처럼 자기 자신을 대상으로 하는 효과에 쓸 타겟(자기 자신 1명)
	TArray<ACNF_CharacterBase*> SelfTarget;
	if (ACNF_CharacterBase* SelfChar = Cast<ACNF_CharacterBase>(OwnerActor))
	{
		SelfTarget.Add(SelfChar);
	}

	PendingAttackDamageMultiplier = 1.0f;
	FCNF_RelicBattleBonus TotalBonus;

	for (FCNF_RelicItem& Item : Relics)
	{
		CardPlayCounters.Add(Item.RelicID, 0);

		// 저주 유물의 "다음 층까지" 만료 판정 (지연 체크: 지급받은 층을 벗어났으면 여기서 비활성화)
		if (Item.bIsTimed && Item.bIsActive)
		{
			const FCNF_RelicDataRow* TimedRow = FindRelicRow(Item.RelicID, true);
			if (TimedRow && TimedRow->ExpireScope == ECNF_TimedRelicExpireScope::UntilNextFloor
				&& GI && GI->CurrentBabelFloor != Item.GrantedAtFloor)
			{
				Item.bIsActive = false;
				if (GI)
				{
					GI->ActiveTimedRelics.RemoveAll([&Item](const FCNF_TimedRelicState& State) { return State.RelicID == Item.RelicID; });
				}
			}
		}

		if (Item.bIsTimed && !Item.bIsActive)
		{
			continue;
		}

		const FCNF_RelicDataRow* Row = FindRelicRow(Item.RelicID, Item.bIsTimed);
		if (!Row)
		{
			continue;
		}

		TotalBonus.BonusMana     += Row->BonusMana;
		TotalBonus.BonusBlock    += Row->BonusBlock;
		TotalBonus.BonusStrength += Row->BonusStrength;

		if (Item.bIsTimed)
		{
			auto ApplyStatusToTargets = [](const TArray<ACNF_CharacterBase*>& Targets, const FGameplayAttribute& Attribute, float Value)
			{
				if (Value <= 0.f)
				{
					return;
				}
				for (ACNF_CharacterBase* Target : Targets)
				{
					if (Target)
					{
						if (Target->HasAuthority())
						{
							if (UAbilitySystemComponent* TargetASC = Target->GetAbilitySystemComponent())
							{
								const float CurValue = TargetASC->GetNumericAttribute(Attribute);
								TargetASC->SetNumericAttributeBase(Attribute, CurValue + Value);
							}
						}
						Target->UpdateStatusEffectWidget();
					}
				}
			};

			ApplyStatusToTargets(AliveEnemies, UCNF_AttributeSet::GetVulnerableAttribute(), Row->ApplyVulnerableToEnemies);
			ApplyStatusToTargets(AliveEnemies, UCNF_AttributeSet::GetWeakAttribute(), Row->ApplyWeakToEnemies);
			ApplyStatusToTargets(AliveEnemies, UCNF_AttributeSet::GetShockAttribute(), Row->ApplyShockToEnemies);

			ApplyStatusToTargets(SelfTarget, UCNF_AttributeSet::GetVulnerableAttribute(), Row->ApplyVulnerableToSelf);
			ApplyStatusToTargets(SelfTarget, UCNF_AttributeSet::GetWeakAttribute(), Row->ApplyWeakToSelf);
			ApplyStatusToTargets(SelfTarget, UCNF_AttributeSet::GetShockAttribute(), Row->ApplyShockToSelf);

			if (Row->bTempUpgradeAllCardsOnBattleStart)
			{
				if (UCNF_DeckComponent* DeckComp = OwnerActor->FindComponentByClass<UCNF_DeckComponent>())
				{
					for (FName& CardID : DeckComp->Deck)
					{
						CardID = FCNF_CardDataRow::MakeUpgradedCardID(CardID);
					}
				}
			}
		}
	}

	OnRelicBattleStartBonus.Broadcast(TotalBonus);

	// 만료된 시한부 유물 정리(Prune) 및 UI 갱신
	PruneInactiveRelics();

	// 전투 개시 시점(폰 빙의·유물 주입·HUD 생성 모두 완료된 이후)에 UI 강제 갱신 → 시작 유물이 바에 안 뜨던 문제 해결
	OnRelicsChanged.Broadcast();
}


float UCNF_RelicComponent::ConsumeAttackDamageMultiplier()
{
	const float Multiplier = PendingAttackDamageMultiplier;
	PendingAttackDamageMultiplier = 1.0f;
	return Multiplier;
}

void UCNF_RelicComponent::OnCardPlayed(bool bIsAttackCard)
{
	if (!bIsAttackCard)
	{
		return;
	}

	for (const FCNF_RelicItem& Item : Relics)
	{
		if (Item.bIsTimed && !Item.bIsActive)
		{
			continue;
		}

		const FCNF_RelicDataRow* Row = FindRelicRow(Item.RelicID, Item.bIsTimed);
		if (!Row || Row->CardTriggerInterval <= 0)
		{
			continue;
		}

		int32& Counter = CardPlayCounters.FindOrAdd(Item.RelicID);
		++Counter;

		if (Counter >= Row->CardTriggerInterval)
		{
			Counter = 0;
			PendingAttackDamageMultiplier *= Row->AttackDamageMultiplier;
			OnRelicDamageMultiplier.Broadcast(Item.RelicID, Row->AttackDamageMultiplier);
			UE_LOG(LogCNF, Log, TEXT("[RelicComponent] 공격 유물 발동: %s -> 배율 x%.2f (예약 배율: x%.2f)"),
				*Item.RelicID.ToString(), Row->AttackDamageMultiplier, PendingAttackDamageMultiplier);
		}
	}
}



void UCNF_RelicComponent::OnBattleEnd()
{
	PendingAttackDamageMultiplier = 1.0f;
	float TotalHeal = 0.f;

	AActor* OwnerActor = GetOwner();
	UCNF_GameInstance* GI = OwnerActor ? Cast<UCNF_GameInstance>(OwnerActor->GetGameInstance()) : nullptr;

	for (FCNF_RelicItem& Item : Relics)
	{
		const FCNF_RelicDataRow* Row = FindRelicRow(Item.RelicID, Item.bIsTimed);
		if (!Row)
		{
			continue;
		}

		if (!Item.bIsTimed)
		{
			TotalHeal += Row->EndBattleHealAmount;
			continue;
		}

		// 저주 유물(BattleCount 스코프): 전투 종료 시 잔여 발동 횟수 차감, 소진되면 OFF 처리
		if (Item.bIsActive && Row->ExpireScope == ECNF_TimedRelicExpireScope::BattleCount)
		{
			Item.RemainingTriggers = FMath::Max(0, Item.RemainingTriggers - 1);
			if (Item.RemainingTriggers <= 0)
			{
				Item.bIsActive = false;
				UE_LOG(LogCNF, Log, TEXT("[RelicComponent] 저주 유물(%s) 발동 횟수 소진 - 비활성화"), *Item.RelicID.ToString());
				// 제물로 깎은 최대 체력은 영구 소실 - 만료되어도 복구하지 않는다.
			}

			if (GI)
			{
				if (Item.bIsActive)
				{
					if (FCNF_TimedRelicState* State = GI->ActiveTimedRelics.FindByPredicate(
						[&Item](const FCNF_TimedRelicState& S) { return S.RelicID == Item.RelicID; }))
					{
						State->RemainingTriggers = Item.RemainingTriggers;
					}
				}
				else
				{
					GI->ActiveTimedRelics.RemoveAll([&Item](const FCNF_TimedRelicState& S) { return S.RelicID == Item.RelicID; });
				}
			}
		}
	}

	OnRelicBattleEndHeal.Broadcast(TotalHeal);
	PruneInactiveRelics();
}

bool UCNF_RelicComponent::TryConsumeResurrectRelic(float MaxHealth, float& OutHealAmount, FName& OutRelicID)
{
	if (!RelicDataTable)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			RelicDataTable = GI->GetRelicDataTable();
		}
	}

	for (FCNF_RelicItem& Item : Relics)
	{
		if (!Item.bIsActive || Item.RelicID.IsNone())
		{
			continue;
		}

		const FCNF_RelicDataRow* Row = FindRelicRow(Item.RelicID, Item.bIsTimed);
		const bool bCanResurrect = (Row && Row->bCanResurrect) || Item.RelicID.ToString().Contains(TEXT("LizardTail"));

		if (bCanResurrect)
		{
			OutRelicID = Item.RelicID;
			const float Ratio = Row ? FMath::Clamp(Row->ResurrectHealPercent, 0.05f, 1.0f) : 0.5f;
			OutHealAmount = FMath::Max(1.0f, MaxHealth * Ratio);

			const bool bShouldConsume = (!Row || Row->bConsumeRelicOnResurrect);
			if (bShouldConsume)
			{
				Item.bIsActive = false;

				// GameInstance 세션 동기화: 1회용 소모성 유물이면 영구 소모 처리
				if (const AActor* OwnerActor = GetOwner())
				{
					if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(OwnerActor->GetGameInstance()))
					{
						GI->AcquiredRelicIDs.RemoveSingle(Item.RelicID);
						GI->SaveSession();
					}
				}
			}

			UE_LOG(LogCNF, Warning, TEXT("[RelicComponent] 부활 성유물(%s) 발동! 회복량=%.0f (소모 여부=%s)"),
				*OutRelicID.ToString(), OutHealAmount, bShouldConsume ? TEXT("True") : TEXT("False"));

			if (bShouldConsume)
			{
				PruneInactiveRelics();
			}
			else
			{
				OnRelicsChanged.Broadcast();
			}
			return true;
		}
	}

	return false;
}

void UCNF_RelicComponent::PruneInactiveRelics()
{
	bool bPruned = false;
	for (int32 i = Relics.Num() - 1; i >= 0; --i)
	{
		if (!Relics[i].bIsActive)
		{
			CardPlayCounters.Remove(Relics[i].RelicID);
			Relics.RemoveAt(i);
			bPruned = true;
		}
	}

	if (bPruned)
	{
		UE_LOG(LogCNF, Log, TEXT("[RelicComponent] 비활성화/만료된 유물 정리(Prune) 완료 (남은 유물: %d개)"), Relics.Num());
		OnRelicsChanged.Broadcast();
	}
}
