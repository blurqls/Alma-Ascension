// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_BattleManager.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"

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
	OnTurnChanged.Broadcast(true, CurrentRoundNumber);

	if (UAbilitySystemComponent* ASC = PlayerCharacter->GetAbilitySystemComponent())
	{
		// 마나 3으로 완충
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetManaAttribute(), 3.0f);
		// TODO: Block 어트리뷰트 AttributeSet 추가 후 SetNumericAttributeBase(GetBlockAttribute(), 0.0f)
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

		// TODO: 적 Intent 시스템 구현 후 Combatant->ExecuteIntent() 호출
	}

	CheckWinCondition();
}

// ─────────────────────────────────────────────────────────────────────────────
// CheckWinCondition
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_BattleManager::CheckWinCondition()
{
	if (!HasAuthority())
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
		OnBattleFinished.Broadcast(false);
		return;
	}

	if (AliveEnemies == 0)
	{
		// TODO: PlayerCharacter->RelicComponent->OnBattleEnd() 전투 종료 유물 효과 트리거
		OnBattleFinished.Broadcast(true);
		return;
	}

	// 승패 미정: 다음 라운드
	++CurrentRoundNumber;
	StartPlayerTurn();
}
