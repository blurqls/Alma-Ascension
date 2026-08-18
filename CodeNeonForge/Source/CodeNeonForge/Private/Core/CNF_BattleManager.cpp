// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_BattleManager.h"
#include "CodeNeonForge.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_AIController.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Data/CNF_CardDataRow.h"
#include "Data/CNF_PotionDataRow.h"
#include "Core/CNF_GameInstance.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ACNF_BattleManager::ACNF_BattleManager()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	CurrentBattleState = ECNF_BattleState::None;

	static ConstructorHelpers::FObjectFinder<UDataTable> CardDTFinder(TEXT("/Game/Data/DT_CardData"));
	if (CardDTFinder.Succeeded()) CardDataTable = CardDTFinder.Object;

	static ConstructorHelpers::FObjectFinder<UDataTable> RelicDTFinder(TEXT("/Game/Data/DT_RelicData"));
	if (RelicDTFinder.Succeeded()) RelicDataTable = RelicDTFinder.Object;

	static ConstructorHelpers::FObjectFinder<UDataTable> PotionDTFinder(TEXT("/Game/Data/DT_PotionData"));
	if (PotionDTFinder.Succeeded()) PotionDataTable = PotionDTFinder.Object;
}

void ACNF_BattleManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ACNF_BattleManager, CurrentBattleState);
	DOREPLIFETIME(ACNF_BattleManager, bIsPlayerTurn);
	DOREPLIFETIME(ACNF_BattleManager, bBattleFinished);
	DOREPLIFETIME(ACNF_BattleManager, CurrentRoundNumber);
	DOREPLIFETIME(ACNF_BattleManager, Combatants);
	DOREPLIFETIME(ACNF_BattleManager, PlayerCharacter);
}

void ACNF_BattleManager::SetBattleState(ECNF_BattleState NewState)
{
	if (CurrentBattleState == NewState)
	{
		return;
	}

	const ECNF_BattleState OldState = CurrentBattleState;
	CurrentBattleState = NewState;

	// 하위 호환성 불리언 플래그 실시간 동기화
	bIsPlayerTurn = (CurrentBattleState == ECNF_BattleState::PlayerTurn);
	bBattleFinished = (CurrentBattleState == ECNF_BattleState::Victory || CurrentBattleState == ECNF_BattleState::Defeat || CurrentBattleState == ECNF_BattleState::Finished);

	UE_LOG(LogCNF, Log, TEXT("[BattleManager] FSM 상태 전이: %d ➔ %d (bIsPlayerTurn=%s, bBattleFinished=%s)"),
		(int32)OldState, (int32)NewState, bIsPlayerTurn ? TEXT("True") : TEXT("False"), bBattleFinished ? TEXT("True") : TEXT("False"));

	OnBattleStateChanged.Broadcast(CurrentBattleState);
}

void ACNF_BattleManager::OnRep_BattleState()
{
	bIsPlayerTurn = (CurrentBattleState == ECNF_BattleState::PlayerTurn);
	bBattleFinished = (CurrentBattleState == ECNF_BattleState::Victory || CurrentBattleState == ECNF_BattleState::Defeat || CurrentBattleState == ECNF_BattleState::Finished);
	OnBattleStateChanged.Broadcast(CurrentBattleState);
}

void ACNF_BattleManager::Multicast_OnTurnChanged_Implementation(bool bInIsPlayerTurn, int32 InCurrentRound)
{
	OnTurnChanged.Broadcast(bInIsPlayerTurn, InCurrentRound);
}

void ACNF_BattleManager::Multicast_OnBattleFinished_Implementation(bool bInIsPlayerVictory, const FCNF_BattleReward& InRewardData)
{
	OnBattleFinished.Broadcast(bInIsPlayerVictory, InRewardData);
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

	UE_LOG(LogCNF, Log, TEXT("[BattleManager] 배틀 참여하는 사람 등록: %s (TeamID=%d), 총 플레이어=%d명"),
		*NewCombatant->GetName(), NewCombatant->GetTeamID(), Combatants.Num());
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

	const int32 AllyCount  = Combatants.FilterByPredicate([](const TObjectPtr<ACNF_CharacterBase>& C){ return C && C->GetTeamID() == 0; }).Num();
	const int32 EnemyCount = Combatants.Num() - AllyCount;
	UE_LOG(LogCNF, Log, TEXT("[BattleManager] ===== 전투 시작 ===== 플레이어=%d명 (아군=%d, 적=%d)"),
		Combatants.Num(), AllyCount, EnemyCount);

	if (Combatants.IsEmpty())
	{
		UE_LOG(LogCNF, Warning, TEXT("[BattleManager] StartBattle: Combatants가 비어있음 - RegisterCombatant가 호출됐는지 확인"));
	}

	SetBattleState(ECNF_BattleState::Initializing);
	CurrentRoundNumber = 1;

	if (PlayerCharacter)
	{
		// 1. 전투 시작 시 덱 전체 초기화 (MasterDeck에서 새로 셔플, Discard/Exhaust/Hand 초기화)
		if (UCNF_DeckComponent* DeckComp = PlayerCharacter->FindComponentByClass<UCNF_DeckComponent>())
		{
			DeckComp->InitDeck();
		}

		// 2. 직전 전투의 파워 카드 버프(Strength) 및 전투 상태이상(Weak, Vulnerable, Block) 0 리셋
		if (UAbilitySystemComponent* ASC = PlayerCharacter->GetAbilitySystemComponent())
		{
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), 0.0f);
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), 0.0f);
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetWeakAttribute(), 0.0f);
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetVulnerableAttribute(), 0.0f);
			UE_LOG(LogCNF, Log, TEXT("[BattleManager] 새 전투 개시: 플레이어 힘/방어도/상태이상 0 초기화 완료"));
		}

		// 3. 성유물 전투 개시 효과 발동
		if (UCNF_RelicComponent* RelicComp = PlayerCharacter->FindComponentByClass<UCNF_RelicComponent>())
		{
			RelicComp->OnBattleStart();
		}
	}

	StartPlayerTurn();
}

// ─────────────────────────────────────────────────────────────────────────────
// StartPlayerTurn
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_BattleManager::StartPlayerTurn()
{
	if (!HasAuthority() || !PlayerCharacter)
	{
		UE_LOG(LogCNF, Warning, TEXT("[BattleManager] StartPlayerTurn 스킵: Authority=%s, PlayerCharacter=%s"),
			HasAuthority() ? TEXT("OK") : TEXT("없음"),
			PlayerCharacter ? TEXT("OK") : TEXT("null"));
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[BattleManager] ===== 플레이어 턴 시작 (라운드 %d) ====="), CurrentRoundNumber);

	SetBattleState(ECNF_BattleState::PlayerTurn);
	TurnCardsPlayedCount  = 0;
	PendingTargetCharacter = nullptr;
	Multicast_OnTurnChanged(true, CurrentRoundNumber);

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

	// 라운드 전이 시 모든 전투 참여자 상태이상(Weak, Vulnerable) 1턴씩 차감 & 몬스터 방어도 리셋
	for (const TObjectPtr<ACNF_CharacterBase>& Combatant : Combatants)
	{
		if (!Combatant)
		{
			continue;
		}

		if (UAbilitySystemComponent* CombatantASC = Combatant->GetAbilitySystemComponent())
		{
			// 1. 약화(Weak) 지속시간 1턴 차감
			const float CurWeak = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute());
			if (CurWeak > 0.0f)
			{
				CombatantASC->SetNumericAttributeBase(UCNF_AttributeSet::GetWeakAttribute(), FMath::Max(0.0f, CurWeak - 1.0f));
			}

			// 2. 취약(Vulnerable) 지속시간 1턴 차감
			const float CurVuln = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute());
			if (CurVuln > 0.0f)
			{
				CombatantASC->SetNumericAttributeBase(UCNF_AttributeSet::GetVulnerableAttribute(), FMath::Max(0.0f, CurVuln - 1.0f));
			}

			// 3. 몬스터(적군) 방어도 0으로 리셋 (플레이어는 상단에서 리셋됨)
			if (Combatant->GetTeamID() != 0)
			{
				CombatantASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), 0.0f);
			}

			const float CurHealth = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			const float MaxHealthVal = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
			UE_LOG(LogTemp, Log, TEXT("[Battle]   %s HP: %.1f/%.1f (Weak=%.0f, Vuln=%.0f)"),
				*Combatant->GetName(), CurHealth, MaxHealthVal,
				CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute()),
				CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute()));
		}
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

	UE_LOG(LogCNF, Log, TEXT("[BattleManager] ===== 플레이어 턴 종료 (라운드 %d, 사용카드=%d장) ====="),
		CurrentRoundNumber, TurnCardsPlayedCount);

	SetBattleState(ECNF_BattleState::EnemyTurn);

	if (UCNF_DeckComponent* DeckComp = PlayerCharacter->FindComponentByClass<UCNF_DeckComponent>())
	{
		DeckComp->DiscardHand();
	}

	Multicast_OnTurnChanged(false, CurrentRoundNumber);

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

	UE_LOG(LogCNF, Log, TEXT("[BattleManager] ===== 적 턴 시작 (플레이어=%d명) ====="), Combatants.Num());

	// 배열 복사본을 순회한다: 몹의 공격으로 플레이어(또는 다른 몹)가 죽으면 그 사망 처리 콜백이
	// 동기적으로 Combatants 를 변형시킬 가능성이 있는데(과거 실제로 크래시난 적 있음),
	// 원본 배열이 아닌 복사본을 순회하면 그 변형과 무관하게 안전하게 끝까지 순회할 수 있다.
	const TArray<TObjectPtr<ACNF_CharacterBase>> CombatantsSnapshot = Combatants;
	for (const TObjectPtr<ACNF_CharacterBase>& Combatant : CombatantsSnapshot)
	{
		if (!Combatant || Combatant->GetTeamID() == 0)
		{
			continue;
		}

		// 몬스터 체력 캡처 후 생존 여부 검증 (죽은 몬스터 행동 방지)
		if (UAbilitySystemComponent* ASC = Combatant->GetAbilitySystemComponent())
		{
			const float Health = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			if (Health <= 0.0f)
			{
				continue;
			}
		}

		// 살아있는 적 몬스터 AI 의도 행동 실행 및 다음 턴 의도 예고 선택
		if (ACNF_AIController* AI = Cast<ACNF_AIController>(Combatant->GetController()))
		{
			AI->ExecuteCurrentIntent();
			AI->SelectNextIntent();
		}

		// 적 공격 중 플레이어가 사망했는지 중간 점검
		if (CheckWinCondition())
		{
			return;
		}
	}

	// 모든 적 행동 종료 후 승패 미정일 때만 정상적으로 다음 라운드 전이
	if (!CheckWinCondition())
	{
		++CurrentRoundNumber;
		UE_LOG(LogCNF, Log, TEXT("[BattleManager] 적 턴 종료 → 다음 라운드 진입: %d"), CurrentRoundNumber);
		StartPlayerTurn();
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// CheckWinCondition
// ─────────────────────────────────────────────────────────────────────────────
bool ACNF_BattleManager::CheckWinCondition()
{
	if (!HasAuthority() || bBattleFinished)
	{
		return true;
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

	UE_LOG(LogCNF, Log, TEXT("[BattleManager] 승패 판정: 생존 아군=%d, 생존 적=%d"), AliveAllies, AliveEnemies);

	if (AliveAllies == 0)
	{
		UE_LOG(LogCNF, Log, TEXT("[BattleManager] ===== 전투 패배 ====="));
		SetBattleState(ECNF_BattleState::Defeat);
		Multicast_OnBattleFinished(false, FCNF_BattleReward{});
		return true;
	}

	if (AliveEnemies == 0)
	{
		UE_LOG(LogCNF, Log, TEXT("[BattleManager] ===== 전투 승리 ====="));
		SetBattleState(ECNF_BattleState::Victory);

		// 전투 승리 시 즉시 잔여 버프/방어도 및 손패 정리
		if (PlayerCharacter)
		{
			// 전투 승리 유물 효과 발동 (예: 체력 회복 등)
			if (UCNF_RelicComponent* RelicComp = PlayerCharacter->FindComponentByClass<UCNF_RelicComponent>())
			{
				RelicComp->OnBattleEnd();
			}

			if (UAbilitySystemComponent* ASC = PlayerCharacter->GetAbilitySystemComponent())
			{
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), 0.0f);
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), 0.0f);
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetWeakAttribute(), 0.0f);
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetVulnerableAttribute(), 0.0f);
			}
			if (UCNF_DeckComponent* DeckComp = PlayerCharacter->FindComponentByClass<UCNF_DeckComponent>())
			{
				DeckComp->DiscardHand();
			}
		}

		Multicast_OnBattleFinished(true, GenerateBattleReward());
		return true;
	}

	return false;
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
			Reward.CardDraftOptions.Add(RowNames[i]);
		}
	}

	// 물약 동적 드롭 판정 (Pity System)
	// Roll <= CurrentPotionDropChance 이면 드롭 성공
	const float Roll = FMath::RandRange(0.0f, 100.0f);
	if (Roll <= CurrentPotionDropChance)
	{
		Reward.bHasPotionReward = true;

		// DT_PotionData에서 실제 유효한 행(RowName: Potion1, Potion2...)을 무작위 추출
		if (!PotionDataTable)
		{
			PotionDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_PotionData")));
		}

		if (PotionDataTable)
		{
			TArray<FName> PotionRows = PotionDataTable->GetRowNames();
			if (PotionRows.Num() > 0)
			{
				const int32 RandIdx = FMath::RandRange(0, PotionRows.Num() - 1);
				Reward.PotionIDReward = PotionRows[RandIdx];

				if (const FCNF_PotionDataRow* PRow = PotionDataTable->FindRow<FCNF_PotionDataRow>(Reward.PotionIDReward, TEXT("")))
				{
					switch (PRow->EffectType)
					{
					case ECNF_PotionEffectType::Heal:       Reward.PotionReward = ECNFPotionType::HealthPotion; break;
					case ECNF_PotionEffectType::Energy:     Reward.PotionReward = ECNFPotionType::ManaPotion;   break;
					case ECNF_PotionEffectType::DebuffWeak: Reward.PotionReward = ECNFPotionType::PoisonPotion; break;
					case ECNF_PotionEffectType::BombDamage: Reward.PotionReward = ECNFPotionType::BombPotion;   break;
					default:                                Reward.PotionReward = ECNFPotionType::HealthPotion; break;
					}
				}
			}
		}

		if (Reward.PotionIDReward.IsNone())
		{
			Reward.PotionIDReward = FName("Potion1");
			Reward.PotionReward = ECNFPotionType::HealthPotion;
		}

		// 연속 드롭 방지: 확률 10% 감소 (하한 10%)
		CurrentPotionDropChance = FMath::Max(10.0f, CurrentPotionDropChance - 10.0f);
	}
	else
	{
		Reward.bHasPotionReward = false;
		Reward.PotionReward     = ECNFPotionType::None;
		Reward.PotionIDReward   = NAME_None;
		// 미드롭 보정: 확률 10% 증가 (상한 90%)
		CurrentPotionDropChance = FMath::Min(90.0f, CurrentPotionDropChance + 10.0f);
	}

	// 유물 드랍 (엘리트/보스 전투 한정)
	if (bIsEliteBattle && PlayerCharacter)
	{
		if (!RelicDataTable)
		{
			RelicDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_RelicData")));
		}

		if (RelicDataTable)
		{
			// 현재 보유 중인 성유물 목록 수집
			TSet<FName> OwnedRelicIDs;
			if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
			{
				OwnedRelicIDs.Append(GI->AcquiredRelicIDs);
			}
			if (UCNF_RelicComponent* RelicComp = PlayerCharacter->FindComponentByClass<UCNF_RelicComponent>())
			{
				for (const FCNF_RelicItem& Owned : RelicComp->Relics)
				{
					OwnedRelicIDs.Add(Owned.RelicID);
				}
			}

			// 미보유 및 레시피 전용이 아닌 성유물 후보 풀 구성
			TArray<FName> CandidatePool;
			for (const FName& RowName : RelicDataTable->GetRowNames())
			{
				if (const FCNF_RelicDataRow* Row = RelicDataTable->FindRow<FCNF_RelicDataRow>(RowName, TEXT("")))
				{
					if (!Row->bIsRecipeExclusive && !OwnedRelicIDs.Contains(RowName))
					{
						CandidatePool.Add(RowName);
					}
				}
			}

			if (CandidatePool.Num() > 0)
			{
				const int32 RandIdx = FMath::RandRange(0, CandidatePool.Num() - 1);
				Reward.bHasRelicReward = true;
				Reward.RelicReward.RelicID = CandidatePool[RandIdx];
				Reward.RelicReward.bIsRecipeExclusive = false;
				UE_LOG(LogCNF, Log, TEXT("[BattleManager] 엘리트/보스 성유물 보상 후보 생성: %s"), *Reward.RelicReward.RelicID.ToString());
			}
		}
	}

	return Reward;
}

// ─────────────────────────────────────────────────────────────────────────────
// GetDefaultEnemyTarget
// ─────────────────────────────────────────────────────────────────────────────
ACNF_CharacterBase* ACNF_BattleManager::GetDefaultEnemyTarget() const
{
	ACNF_CharacterBase* BestTarget = nullptr;
	float LowestHealth = TNumericLimits<float>::Max();

	for (const TObjectPtr<ACNF_CharacterBase>& Combatant : Combatants)
	{
		if (!Combatant || Combatant->GetTeamID() == 0)
		{
			continue;
		}

		const UAbilitySystemComponent* ASC = Combatant->GetAbilitySystemComponent();
		if (!ASC)
		{
			continue;
		}

		const float Health = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
		if (Health <= 0.0f)
		{
			continue;
		}

		if (Health < LowestHealth)
		{
			LowestHealth = Health;
			BestTarget = Combatant;
		}
	}

	return BestTarget;
}
