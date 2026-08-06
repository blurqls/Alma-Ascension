// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_BattleManager.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_AIController.h"
#include "Component/CNF_DeckComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Data/CNF_CardDataRow.h"

ACNF_BattleManager::ACNF_BattleManager()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
}

// ─────────────────────────────────────────────────────────────────────────────
// RegisterCombatant
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_BattleManager::RegisterCombatant(ACNF_CharacterBase* NewCombatant)
{
	if (!NewCombatant || Combatants.Contains(NewCombatant))
	{
		return;
	}

	Combatants.Add(NewCombatant);

	if (NewCombatant->GetTeamID() == 0)
	{
		PlayerCharacter = NewCombatant;
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// StartBattle
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_BattleManager::StartBattle()
{
	if (!HasAuthority())
	{
		return;
	}

	CurrentRoundNumber = 1;

	// TODO: PlayerCharacter->RelicComponent->OnBattleStart() 유물 패시브 트리거

	StartPlayerTurn();
}

// ─────────────────────────────────────────────────────────────────────────────
// StartPlayerTurn
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_BattleManager::StartPlayerTurn()
{
	if (!HasAuthority() || !PlayerCharacter)
	{
		return;
	}

	bIsPlayerTurn = true;
	TurnCardsPlayedCount  = 0;
	PendingTargetCharacter = nullptr;
	OnTurnChanged.Broadcast(true, CurrentRoundNumber);

	if (UAbilitySystemComponent* ASC = PlayerCharacter->GetAbilitySystemComponent())
	{
		// 마나 3으로 완충, 방어도 0 리셋
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetManaAttribute(), 3.0f);
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), 0.0f);
	}

	if (UCNF_DeckComponent* DeckComp = PlayerCharacter->FindComponentByClass<UCNF_DeckComponent>())
	{
		DeckComp->DrawCards(5);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// EndPlayerTurn
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_BattleManager::EndPlayerTurn()
{
	if (!HasAuthority() || !PlayerCharacter)
	{
		return;
	}

	bIsPlayerTurn = false;

	if (UCNF_DeckComponent* DeckComp = PlayerCharacter->FindComponentByClass<UCNF_DeckComponent>())
	{
		DeckComp->DiscardHand();
	}

	OnTurnChanged.Broadcast(false, CurrentRoundNumber);

	ExecuteEnemyIntents();
}

// ─────────────────────────────────────────────────────────────────────────────
// ExecuteEnemyIntents
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_BattleManager::ExecuteEnemyIntents()
{
	if (!HasAuthority())
	{
		return;
	}

	for (TObjectPtr<ACNF_CharacterBase> Combatant : Combatants)
	{
		if (!Combatant || Combatant->GetTeamID() == 0)
		{
			continue;
		}

		// 적 몬스터 AI 의도 행동 실행 및 다음 턴 의도 예고 선택
		if (ACNF_AIController* AI = Cast<ACNF_AIController>(Combatant->GetController()))
		{
			AI->ExecuteCurrentIntent();
			AI->SelectNextIntent();
		}
	}

	CheckWinCondition();
}

// ─────────────────────────────────────────────────────────────────────────────
// CheckWinCondition
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_BattleManager::CheckWinCondition()
{
	if (!HasAuthority() || bBattleFinished)
	{
		return;
	}

	int32 AliveAllies  = 0;
	int32 AliveEnemies = 0;

	for (TObjectPtr<ACNF_CharacterBase> Combatant : Combatants)
	{
		if (!Combatant)
		{
			continue;
		}

		float Health = 0.0f;
		if (UAbilitySystemComponent* ASC = Combatant->GetAbilitySystemComponent())
		{
			Health = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
		}

		if (Health <= 0.0f)
		{
			continue;
		}

		if (Combatant->GetTeamID() == 0)
		{
			++AliveAllies;
		}
		else
		{
			++AliveEnemies;
		}
	}

	if (AliveAllies == 0)
	{
		bBattleFinished = true;
		OnBattleFinished.Broadcast(false, FCNF_BattleReward{});
		return;
	}

	if (AliveEnemies == 0)
	{
		bBattleFinished = true;
		OnBattleFinished.Broadcast(true, GenerateBattleReward());
		return;
	}

	// 승패 미정: 다음 라운드
	++CurrentRoundNumber;
	StartPlayerTurn();
}

// ─────────────────────────────────────────────────────────────────────────────
// GenerateBattleReward
// ─────────────────────────────────────────────────────────────────────────────
FCNF_BattleReward ACNF_BattleManager::GenerateBattleReward()
{
	FCNF_BattleReward Reward;

	// Gold: 15~25 난수
	Reward.GoldReward = FMath::RandRange(15, 25);

	// 카드 드래프트: CardDataTable에서 중복 없이 3장 무작위 선택
	if (CardDataTable)
	{
		TArray<FName> RowNames = CardDataTable->GetRowNames();

		// Fisher-Yates 셔플로 순서 무작위화
		for (int32 i = RowNames.Num() - 1; i > 0; --i)
		{
			const int32 j = FMath::RandRange(0, i);
			RowNames.Swap(i, j);
		}

		const int32 DrawCount = FMath::Min(3, RowNames.Num());
		for (int32 i = 0; i < DrawCount; ++i)
		{
			if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(
				RowNames[i], TEXT("GenerateBattleReward")))
			{
				if (Row->AbilityClass)
				{
					Reward.CardDraftOptions.Add(Row->AbilityClass);
				}
			}
		}
	}

	// 물약 동적 드롭 판정 (Pity System)
	// Roll <= CurrentPotionDropChance 이면 드롭 성공
	const float Roll = FMath::RandRange(0.0f, 100.0f);
	if (Roll <= CurrentPotionDropChance)
	{
		Reward.bHasPotionReward = true;
		// None(0) 제외, HealthPotion(1)~BombPotion(4) 중 무작위
		Reward.PotionReward = static_cast<ECNFPotionType>(FMath::RandRange(1, 4));
		// 연속 드롭 방지: 확률 10% 감소 (하한 10%)
		CurrentPotionDropChance = FMath::Max(10.0f, CurrentPotionDropChance - 10.0f);
	}
	else
	{
		Reward.bHasPotionReward = false;
		Reward.PotionReward     = ECNFPotionType::None;
		// 미드롭 보정: 확률 10% 증가 (상한 90%)
		CurrentPotionDropChance = FMath::Min(90.0f, CurrentPotionDropChance + 10.0f);
	}

	return Reward;
}
