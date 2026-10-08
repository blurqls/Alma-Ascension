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
#include "Core/CNF_GameMode.h"
#include "Subsystem/CNF_UISFXSubsystem.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Engine.h"

static TWeakObjectPtr<ACNF_BattleManager> ActiveBattleManagerInstance = nullptr;

void ACNF_BattleManager::ResetActiveInstance()
{
	ActiveBattleManagerInstance.Reset();
}

ACNF_BattleManager* ACNF_BattleManager::Get(const UObject* WorldContextObject)
{
	if (WorldContextObject)
	{
		if (const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr)
		{
			if (ACNF_GameMode* GM = World->GetAuthGameMode<ACNF_GameMode>())
			{
				if (GM->BattleManagerInstance != ActiveBattleManagerInstance.Get())
				{
					ActiveBattleManagerInstance = GM->BattleManagerInstance;
				}
				return GM->BattleManagerInstance;
			}
		}
	}

	if (ActiveBattleManagerInstance.IsValid())
	{
		return ActiveBattleManagerInstance.Get();
	}

	return nullptr;
}

void ACNF_BattleManager::BeginPlay()
{
	Super::BeginPlay();
	if (!ActiveBattleManagerInstance.IsValid())
	{
		ActiveBattleManagerInstance = this;
	}
}

void ACNF_BattleManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearAllTimersForObject(this);
	GetWorldTimerManager().ClearTimer(EnemyTurnTimerHandle);
	GetWorldTimerManager().ClearTimer(PendingDeathVisualTimeoutHandle);
	GetWorldTimerManager().ClearTimer(ResultScreenMinDelayTimerHandle);

	// 🛡️ 레벨 전환 또는 액터 파괴 시 사망 비주얼 대기 중이던 캐릭터의 델리게이트 안전 해제 (댕글링 크래시 방어)
	for (TWeakObjectPtr<ACNF_CharacterBase> PendingChar : PendingDeathVisualCharacters)
	{
		if (PendingChar.IsValid())
		{
			PendingChar->OnDeathVisualFinished.RemoveAll(this);
		}
	}
	PendingDeathVisualCharacters.Empty();

	if (ActiveBattleManagerInstance.Get() == this)
	{
		ActiveBattleManagerInstance.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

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
	UCNF_UISFXSubsystem::Play(this, bInIsPlayerVictory ? ECNF_UISFXType::StageClearFanfare : ECNF_UISFXType::DefeatScreen);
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

		// 2. 직전 전투의 파워 카드 버프 및 턴 지속 버프, 상태이상 0 리셋
		for (const TObjectPtr<ACNF_CharacterBase>& Combatant : Combatants)
		{
			if (Combatant)
			{
				Combatant->ClearTurnBuffs();
			}
		}

		if (UAbilitySystemComponent* ASC = PlayerCharacter->GetAbilitySystemComponent())
		{
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetManaAttribute(), 0.0f);
			UE_LOG(LogCNF, Log, TEXT("[BattleManager] 새 전투 개시: 플레이어 마나 0 초기화 완료"));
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

	int32 ExtraDrawCount = 0;
	bool bPlayerIsStunnedThisTurn = false;

	if (UAbilitySystemComponent* ASC = PlayerCharacter->GetAbilitySystemComponent())
	{
		// MaxMana 기준 기본 마나 충전 (기본값 3.0f 이상 보장)
		const float MaxManaVal = FMath::Max(3.0f, ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxManaAttribute()));

		// 1라운드(전투 시작 첫 턴)에 성유물로부터 지급받은 보너스 마나(BonusMana)가 있다면 합산
		float TurnStartMana = MaxManaVal;
		if (CurrentRoundNumber == 1)
		{
			const float BattleStartBonusMana = ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
			if (BattleStartBonusMana > 0.0f)
			{
				TurnStartMana += BattleStartBonusMana;
				UE_LOG(LogCNF, Log, TEXT("[BattleManager] 성유물 전투 개시 보너스 마나 합산: +%.0f (총 턴 시작 마나: %.0f)"),
					BattleStartBonusMana, TurnStartMana);
			}
		}

		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetManaAttribute(), TurnStartMana);
		UE_LOG(LogCNF, Log, TEXT("[BattleManager] 플레이어 턴 시작 마나 완충: %.0f (MaxMana=%.0f)"), TurnStartMana, MaxManaVal);

		// 바리케이드 (Barricade) 영구 방어도 유지 여부 확인
		bool bHasBarricade = false;
		for (const FCNF_TurnTriggerBuff& Buff : PlayerCharacter->ActiveTurnBuffs)
		{
			if (Buff.EffectType == ECNF_TurnBuffEffect::Barricade)
			{
				bHasBarricade = true;
				break;
			}
		}

		if (!bHasBarricade && CurrentRoundNumber > 1)
		{
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), 0.0f);
		}
		else if (bHasBarricade)
		{
			UE_LOG(LogCNF, Log, TEXT("[BattleManager] 바리케이드(Barricade) 발동: 턴 시작 시 방어도 초기화 스킵 및 영구 유지 (현재 방어도: %.0f)"),
				ASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute()));
		}

		// 지난 턴에 사용했던 1턴 한정 장막(화염 장막 등) 제거 및 임시 힘(TempStrength) 회수
		for (int32 i = PlayerCharacter->ActiveTurnBuffs.Num() - 1; i >= 0; --i)
		{
			const FCNF_TurnTriggerBuff& Buff = PlayerCharacter->ActiveTurnBuffs[i];
			if (Buff.EffectType == ECNF_TurnBuffEffect::FlameBarrier)
			{
				PlayerCharacter->ActiveTurnBuffs.RemoveAt(i);
			}
			else if (Buff.EffectType == ECNF_TurnBuffEffect::TempStrength)
			{
				const float CurStr = ASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
				const float RestoredStr = CurStr - Buff.Value;
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), RestoredStr);
				UE_LOG(LogCNF, Log, TEXT("[BattleManager] 이번 턴 한정 임시 힘 회수: -%.1f (현재 힘: %.1f)"), Buff.Value, RestoredStr);
				PlayerCharacter->ActiveTurnBuffs.RemoveAt(i);
			}
		}

		// 🛡️ 적 몬스터에게 적용되었던 1턴 한정 임시 힘(TempStrength) 및 장막 회수 (무한 누적 밸런스 붕괴 방어)
		for (ACNF_CharacterBase* EnemyChar : Combatants)
		{
			if (EnemyChar && EnemyChar != PlayerCharacter && EnemyChar->IsAlive())
			{
				if (UAbilitySystemComponent* EnemyASC = EnemyChar->GetAbilitySystemComponent())
				{
					for (int32 i = EnemyChar->ActiveTurnBuffs.Num() - 1; i >= 0; --i)
					{
						const FCNF_TurnTriggerBuff& Buff = EnemyChar->ActiveTurnBuffs[i];
						if (Buff.EffectType == ECNF_TurnBuffEffect::FlameBarrier)
						{
							EnemyChar->ActiveTurnBuffs.RemoveAt(i);
						}
						else if (Buff.EffectType == ECNF_TurnBuffEffect::TempStrength)
						{
							const float CurStr = EnemyASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
							const float RestoredStr = CurStr - Buff.Value;
							EnemyASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), RestoredStr);
							UE_LOG(LogCNF, Log, TEXT("[BattleManager] 몬스터 %s 임시 힘 회수: -%.1f (현재 힘: %.1f)"),
								*EnemyChar->GetName(), Buff.Value, RestoredStr);
							EnemyChar->ActiveTurnBuffs.RemoveAt(i);
						}
					}
				}
			}
		}

		// 🌟 턴 지속형 파워 버프 일괄 자동 발동 (악마화, 금속화, 기계학습 등)
		for (const FCNF_TurnTriggerBuff& Buff : PlayerCharacter->ActiveTurnBuffs)
		{
			switch (Buff.EffectType)
			{
			case ECNF_TurnBuffEffect::AddStrength:
			{
				const float CurStrength = ASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), CurStrength + Buff.Value);
				UE_LOG(LogCNF, Log, TEXT("[BattleManager] 턴 파워 발동: 힘 +%.0f (현재 총 힘: %.0f, Source=%s)"),
					Buff.Value, CurStrength + Buff.Value, *Buff.BuffSourceID.ToString());
				break;
			}
			case ECNF_TurnBuffEffect::AddDexterity:
			{
				const float CurDex = ASC->GetNumericAttribute(UCNF_AttributeSet::GetDexterityAttribute());
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetDexterityAttribute(), CurDex + Buff.Value);
				UE_LOG(LogCNF, Log, TEXT("[BattleManager] 턴 파워 발동: 민첩 +%.0f"), Buff.Value);
				break;
			}
			case ECNF_TurnBuffEffect::AddBlock:
			{
				const float CurBlock = ASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), CurBlock + Buff.Value);
				UE_LOG(LogCNF, Log, TEXT("[BattleManager] 턴 파워 발동: 방어도 +%.0f (금속화)"), Buff.Value);
				break;
			}
			case ECNF_TurnBuffEffect::AddMana:
			{
				const float CurMana = ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetManaAttribute(), CurMana + Buff.Value);
				UE_LOG(LogCNF, Log, TEXT("[BattleManager] 턴 파워 발동: 추가 마나 +%.0f"), Buff.Value);
				break;
			}
			case ECNF_TurnBuffEffect::DrawExtraCards:
			{
				ExtraDrawCount += FMath::RoundToInt(Buff.Value);
				UE_LOG(LogCNF, Log, TEXT("[BattleManager] 턴 파워 발동: 추가 드로우 +%d장"), FMath::RoundToInt(Buff.Value));
				break;
			}
			case ECNF_TurnBuffEffect::DamageAllEnemies:
			{
				const TArray<TObjectPtr<ACNF_CharacterBase>> EnemiesSnapshot = Combatants;
				for (const TObjectPtr<ACNF_CharacterBase>& TargetEnemy : EnemiesSnapshot)
				{
					if (TargetEnemy && TargetEnemy->GetTeamID() != 0 && TargetEnemy->IsAlive())
					{
						if (UAbilitySystemComponent* TargetASC = TargetEnemy->GetAbilitySystemComponent())
						{
							const float TargetBlock = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
							const float RemainingBlock = FMath::Max(0.0f, TargetBlock - Buff.Value);
							const float DamageToHealth = FMath::Max(0.0f, Buff.Value - TargetBlock);
							TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), RemainingBlock);

							const float TargetHealth = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
							const float NewHealth = FMath::Max(0.0f, TargetHealth - DamageToHealth);
							TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewHealth);
							TargetEnemy->NotifyHitReceived();

							UE_LOG(LogCNF, Log, TEXT("[BattleManager] 턴 파워 발동(수은 모래시계): %s 전체 피해 %.0f (Block흡수: %.0f, 체력피해: %.0f)"),
								*TargetEnemy->GetName(), Buff.Value, TargetBlock - RemainingBlock, DamageToHealth);
						}
					}
				}
				break;
			}
			default:
				break;
			}
		}
	}
	
	PlayerCharacter->UpdateStatusEffectWidget();

	// 라운드 전이 시 모든 전투 참여자 상태이상(Weak, Vulnerable) 1턴씩 차감 & 몬스터 방어도 리셋 및 독소(Poison) 틱 피해
	// 🛡️ 사망 처리 시 TryRefillFromQueue에 의한 Combatants 추가가 발생할 수 있으므로 로컬 스냅샷 복사본을 순회
	const TArray<TObjectPtr<ACNF_CharacterBase>> CombatantsSnapshot = Combatants;
	for (const TObjectPtr<ACNF_CharacterBase>& Combatant : CombatantsSnapshot)
	{
		if (!Combatant || !Combatant->IsAlive())
		{
			continue;
		}

		if (UAbilitySystemComponent* CombatantASC = Combatant->GetAbilitySystemComponent())
		{
			if (Combatant->GetTeamID() != 0)
			{
				// 🛡️ [BUG-05] 1라운드 시작 시점에는 적 약화/취약 차감 제외 (첫 턴 유물/패시브로 부여된 1턴 디버프 보존)
				if (CurrentRoundNumber > 1)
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
				}
			}
			else
			{
				// ⭐️ 플레이어 취약(Vulnerable) 지속시간 1턴 차감 (적들의 공격 턴이 모두 종료된 라운드 마감 시점)
				const float CurVuln = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute());
				if (CurVuln > 0.0f)
				{
					CombatantASC->SetNumericAttributeBase(UCNF_AttributeSet::GetVulnerableAttribute(), FMath::Max(0.0f, CurVuln - 1.0f));
				}

				// ⚡ 플레이어 행동불가(Stun) 지속시간 확인 및 턴 스킵 플래그 활성화 (속성은 턴 종료 시 차감하여 대기 시간 중 우회 행동 차단)
				const float CurStun = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetStunnedAttribute());
				const float CurShock = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetShockAttribute());
				if (CurStun > 0.0f || CurShock >= 4.0f)
				{
					bPlayerIsStunnedThisTurn = true;
					if (CurShock >= 4.0f)
					{
						const float NewShock = CurShock - 1.0f;
						CombatantASC->SetNumericAttributeBase(UCNF_AttributeSet::GetShockAttribute(), NewShock);
						Combatant->UpdateStatusEffectWidget();
						UE_LOG(LogCNF, Warning, TEXT("[Battle] ⚡ 플레이어 감전 4스택 도달로 이번 턴 행동불가! 감전 스택 1 차감 -> %.0f"), NewShock);
					}
					UE_LOG(LogCNF, Warning, TEXT("[Battle] ⚡ 플레이어 감전 행동불가(Stun) 상태! 이번 턴 강제 스킵 (현재 스턴: %.0f)"), CurStun);
				}
			}

			// 3. 🧪 독소/중독(Poison) 틱 대미지 처리 (현재 독소 스택만큼 방어도 무시 체력 피해 후 1스택 감소)
			const float CurPoison = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetPoisonAttribute());
			if (CurPoison > 0.0f)
			{
				const float CurHP = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
				const float NewHP = FMath::Max(0.0f, CurHP - CurPoison);
				CombatantASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewHP);
				CombatantASC->SetNumericAttributeBase(UCNF_AttributeSet::GetPoisonAttribute(), FMath::Max(0.0f, CurPoison - 1.0f));

				Combatant->NotifyHitReceived();

				UE_LOG(LogCNF, Warning, TEXT("[Battle] 🧪 %s 독소 틱 피해 발동! -%.0f 피해 (남은 체력: %.1f, 남은 독소: %.0f스택)"),
					*Combatant->GetName(), CurPoison, NewHP, FMath::Max(0.0f, CurPoison - 1.0f));
			}

			const float CurHealth = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			const float MaxHealthVal = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
			const float CurBlockVal = CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
			UE_LOG(LogCNF, Log, TEXT("[Battle]   %s HP: %.1f/%.1f (Block=%.0f, Weak=%.0f, Vuln=%.0f, Poison=%.0f)"),
				*Combatant->GetName(), CurHealth, MaxHealthVal, CurBlockVal,
				CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute()),
				CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute()),
				CombatantASC->GetNumericAttribute(UCNF_AttributeSet::GetPoisonAttribute()));

			Combatant->UpdateStatusEffectWidget();
		}
	}

	// ⭐️ 턴 시작 피해(독소 틱 / 파워 버프 전체 공격)로 인해 승패가 결정되었는지 즉각 판정!
	if (CheckWinCondition())
	{
		UE_LOG(LogCNF, Log, TEXT("[BattleManager] 턴 시작 피해(독소 틱/파워 버프)로 전투 종료 ➔ 즉시 승리/패배 처리 및 손패 드로우 중단"));
		return;
	}

	// ⚡ 플레이어가 스턴 상태인 경우: 0마나 설정, 카드 미드로우, 1.2초 후 자동 턴 종료 진행
	if (bPlayerIsStunnedThisTurn)
	{
		if (UAbilitySystemComponent* PlayerASC = PlayerCharacter->GetAbilitySystemComponent())
		{
			PlayerASC->SetNumericAttributeBase(UCNF_AttributeSet::GetManaAttribute(), 0.0f);
		}
		UE_LOG(LogCNF, Warning, TEXT("[BattleManager] ⚡ 플레이어 스턴으로 인해 이번 턴 카드 드로우 중단 및 1.2초 후 자동 턴 종료"));
		FTimerHandle StunTurnTimerHandle;
		GetWorldTimerManager().SetTimer(StunTurnTimerHandle, this, &ACNF_BattleManager::EndPlayerTurn, 1.2f, false);
		return;
	}

	if (UCNF_DeckComponent* DeckComp = PlayerCharacter->FindComponentByClass<UCNF_DeckComponent>())
	{
		const int32 TotalDraw = 5 + ExtraDrawCount;
		DeckComp->DrawCards(TotalDraw);
	}
	
}

// ─────────────────────────────────────────────────────────────────────────────
// EndPlayerTurn
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_BattleManager::EndPlayerTurn()
{
	if (!HasAuthority() || !PlayerCharacter || !bIsPlayerTurn || bBattleFinished || CurrentBattleState != ECNF_BattleState::PlayerTurn)
	{
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[BattleManager] ===== 플레이어 턴 종료 (라운드 %d, 사용카드=%d장) ====="),
		CurrentRoundNumber, TurnCardsPlayedCount);

	SetBattleState(ECNF_BattleState::EnemyTurn);

	// ⭐️ 플레이어 공격 턴이 종료되었으므로 플레이어의 약화(Weak) 및 기절(Stun) 지속시간 1턴 차감 (취약은 적 공격 후 EndRound에서 차감)
	if (UAbilitySystemComponent* PlayerASC = PlayerCharacter->GetAbilitySystemComponent())
	{
		const float CurWeak = PlayerASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute());
		if (CurWeak > 0.0f)
		{
			PlayerASC->SetNumericAttributeBase(UCNF_AttributeSet::GetWeakAttribute(), FMath::Max(0.0f, CurWeak - 1.0f));
		}

		const float CurStun = PlayerASC->GetNumericAttribute(UCNF_AttributeSet::GetStunnedAttribute());
		if (CurStun > 0.0f)
		{
			PlayerASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStunnedAttribute(), FMath::Max(0.0f, CurStun - 1.0f));
		}

		PlayerCharacter->UpdateStatusEffectWidget();
	}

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
	if (!HasAuthority() || bBattleFinished)
	{
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[BattleManager] ===== 적 턴 시작 (순차 진행 준비) ====="));

	GetWorldTimerManager().ClearTimer(EnemyTurnTimerHandle);
	PendingEnemyActionQueue.Empty();

	// 생존한 적들을 큐에 등록하고 직전 턴 방어도(Block) 0 리셋 (슬더스 표준 규칙)
	for (const TObjectPtr<ACNF_CharacterBase>& Combatant : Combatants)
	{
		if (!Combatant || Combatant->GetTeamID() == 0)
		{
			continue;
		}

		if (Combatant->IsAlive())
		{
			// 적 턴 시작 시 방어도 0 리셋 (바리케이드 버프 보유 시 방어도 유지)
			bool bHasBarricade = false;
			for (const FCNF_TurnTriggerBuff& Buff : Combatant->ActiveTurnBuffs)
			{
				if (Buff.EffectType == ECNF_TurnBuffEffect::Barricade)
				{
					bHasBarricade = true;
					break;
				}
			}

			if (!bHasBarricade)
			{
				if (UAbilitySystemComponent* EnemyASC = Combatant->GetAbilitySystemComponent())
				{
					EnemyASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), 0.0f);
				}
			}
			else
			{
				UE_LOG(LogCNF, Log, TEXT("[BattleManager] 몬스터(%s) 바리케이드 발동: 턴 시작 시 방어도 유지"), *Combatant->GetName());
			}

			PendingEnemyActionQueue.Add(Combatant);
		}
	}

	if (PendingEnemyActionQueue.IsEmpty())
	{
		// 살아있는 적이 없으면 즉시 종료 검사
		FinishEnemyTurnAndStartPlayerTurn();
		return;
	}

	// 턴 시작 후 0.3초 여유를 두고 첫 번째 몬스터 행동 개시
	GetWorldTimerManager().SetTimer(
		EnemyTurnTimerHandle,
		this,
		&ACNF_BattleManager::ProcessNextEnemyAction,
		0.3f,
		false);
}

void ACNF_BattleManager::ProcessNextEnemyAction()
{
	if (!HasAuthority() || bBattleFinished)
	{
		return;
	}

	if (PendingEnemyActionQueue.IsEmpty())
	{
		// 모든 적의 행동이 끝났으므로 0.6초 텀을 두고 플레이어 턴으로 전환
		GetWorldTimerManager().SetTimer(
			EnemyTurnTimerHandle,
			this,
			&ACNF_BattleManager::FinishEnemyTurnAndStartPlayerTurn,
			0.6f,
			false);
		return;
	}

	TWeakObjectPtr<ACNF_CharacterBase> CurrentEnemyPtr = PendingEnemyActionQueue[0];
	PendingEnemyActionQueue.RemoveAt(0);

	float ActionDuration = 0.0f;

	if (CurrentEnemyPtr.IsValid())
	{
		ACNF_CharacterBase* EnemyChar = CurrentEnemyPtr.Get();
		if (EnemyChar && EnemyChar->IsAlive())
		{
			bool bIsStunned = false;
			if (UAbilitySystemComponent* ASC = EnemyChar->GetAbilitySystemComponent())
			{
				bIsStunned = (ASC->GetNumericAttribute(UCNF_AttributeSet::GetStunnedAttribute()) > 0.0f)
					|| (ASC->GetNumericAttribute(UCNF_AttributeSet::GetShockAttribute()) >= 4.0f);
			}

			ACNF_AIController* AI = Cast<ACNF_AIController>(EnemyChar->GetController());

			// 1. 의도별 모션 재생 (Buff만 버프 모션, 스턴이면 생략)
			if (!bIsStunned)
			{
				const bool bIsBuffIntent = AI && AI->CurrentIntent.IntentType == ECNF_EnemyIntentType::Buff;
				ActionDuration = bIsBuffIntent ? EnemyChar->PlayBuffAnimation() : EnemyChar->PlayAttackAnimation();
			}
			else
			{
				ActionDuration = 0.6f;
			}

			// 2. 의도(Intent) 행동 실행 및 다음 턴 의도 예고 갱신
			if (AI)
			{
				AI->ExecuteCurrentIntent();

				// 공격 반사 피해 등으로 이번 행동 도중 몬스터가 사망했을 수 있으므로 생존 여부 및 컨트롤러 소유 재확인
				if (EnemyChar && EnemyChar->IsAlive() && EnemyChar->GetController() == AI)
				{
					AI->SelectNextIntent();
				}
			}

			// 플레이어가 이번 공격으로 사망했는지 중간 점검
			if (CheckWinCondition())
			{
				GetWorldTimerManager().ClearTimer(EnemyTurnTimerHandle);
				return;
			}
		}
	}

	// 🛡️ [DEAD-03] 이미 사망했거나 소멸한 적은 0.6초 대기 없이 즉시 다음 적 순회
	if (!CurrentEnemyPtr.IsValid() || !CurrentEnemyPtr->IsAlive())
	{
		ProcessNextEnemyAction();
		return;
	}

	// 이번 몬스터의 모션/딜레이(기본 0.6초)가 끝난 후 다음 몬스터 행동 실행
	// 🛡️ 몽타주 누락 또는 0초 반환으로 인한 타이머 클리어 및 적 턴 영구 멈춤(소프트락) 방지 불변식 보장
	const float SafeActionDuration = FMath::Max(0.25f, ActionDuration);
	GetWorldTimerManager().SetTimer(
		EnemyTurnTimerHandle,
		this,
		&ACNF_BattleManager::ProcessNextEnemyAction,
		SafeActionDuration,
		false);
}

void ACNF_BattleManager::FinishEnemyTurnAndStartPlayerTurn()
{
	if (!HasAuthority() || bBattleFinished)
	{
		return;
	}

	// 모든 적 행동 종료 후 승패 미정일 때만 다음 라운드 진입
	if (CheckWinCondition())
	{
		return;
	}

	// 🛡️ 필드에 살아있는 적이 없으나 대기열에 증원 몬스터가 남아있는 경우:
	// 플레이어 턴으로 즉시 넘어가지 않고 증원 몬스터가 스폰될 때까지 대기 (무한 턴/파워 파밍 방어)
	if (ACNF_GameMode* GameMode = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(this)))
	{
		const bool bAnyEnemyAlive = Combatants.ContainsByPredicate([](const TObjectPtr<ACNF_CharacterBase>& C)
		{
			return C && C->GetTeamID() != 0 && C->IsAlive();
		});

		if (GameMode->HasPendingMonsters() && !bAnyEnemyAlive)
		{
			// 🛡️ 예약된 리필이 없으면 대기가 끝나지 않으므로 직접 증원을 요청
			if (!GameMode->HasActiveRefillTimer())
			{
				UE_LOG(LogCNF, Warning, TEXT("[BattleManager] FinishEnemyTurnAndStartPlayerTurn: 예약된 리필 없음 ➔ 증원 즉시 요청"));
				GameMode->TryRefillFromQueue(INDEX_NONE);
			}

			UE_LOG(LogCNF, Log, TEXT("[BattleManager] FinishEnemyTurnAndStartPlayerTurn: 필드 적 전멸 + 증원 대기열 존재 ➔ 스폰 대기 후 0.4초 뒤 재시도"));
			GetWorldTimerManager().SetTimer(
				EnemyTurnTimerHandle,
				this,
				&ACNF_BattleManager::FinishEnemyTurnAndStartPlayerTurn,
				0.4f,
				false);
			return;
		}
	}

	++CurrentRoundNumber;
	UE_LOG(LogCNF, Log, TEXT("[BattleManager] 적 턴 종료 ➔ 다음 라운드 진입: %d (플레이어 턴 개시)"), CurrentRoundNumber);
	StartPlayerTurn();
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

		// 🛡️ bDeathHandled 상태 및 체력(Health > 0)을 모두 확인하는 IsAlive()를 사용하여 일관된 생존 판정 수행
		if (!Combatant->IsAlive())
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

		if (ACNF_GameMode* GameMode = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(this)))
		{
			GameMode->CancelPendingRefill();
		}

		// 🛡️ 전투 패배 시에도 잔여 턴 버프 및 손패 안전 정리 + 디스크 런 진행 데이터 완전 정리
		if (PlayerCharacter)
		{
			PlayerCharacter->ClearTurnBuffs();
			if (UCNF_DeckComponent* DeckComp = PlayerCharacter->FindComponentByClass<UCNF_DeckComponent>())
			{
				DeckComp->DiscardHand();
			}
		}

		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
		{
			if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
			{
				SaveSub->ClearRunProgress();
			}
		}

		bPendingIsVictory = false;
		PendingBattleReward = FCNF_BattleReward{};
		BeginPendingBattleEnd();
		return true;
	}

	if (AliveEnemies == 0)
	{
		if (ACNF_GameMode* GameMode = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(this)))
		{
			if (GameMode->HasPendingMonsters())
			{
				UE_LOG(LogCNF, Log, TEXT("[BattleManager] 필드 적 전멸했으나 대기열 증원 몬스터 잔여(%d마리) ➔ 예약된 리필 대기, 승패 판정 보류"),
					GameMode->PendingMonsterQueue.Num());
				return false;
			}
			else
			{
				GameMode->CancelPendingRefill();
			}
		}

		UE_LOG(LogCNF, Log, TEXT("[BattleManager] ===== 전투 승리 ====="));
		SetBattleState(ECNF_BattleState::Victory);

		// 전투 승리 시 즉시 잔여 버프/방어도 및 손패 정리
		if (PlayerCharacter)
		{
			PlayerCharacter->ClearTurnBuffs();

			// 전투 승리 유물 효과 발동 (예: 체력 회복 등)
			if (UCNF_RelicComponent* RelicComp = PlayerCharacter->FindComponentByClass<UCNF_RelicComponent>())
			{
				RelicComp->OnBattleEnd();
			}

			if (UAbilitySystemComponent* ASC = PlayerCharacter->GetAbilitySystemComponent())
			{
				// 전투 승리 후 최종 체력을 GameInstance에 동기화 (다음 노드/세이브로 영구 보존)
				if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
				{
					GI->PlayerCurrentHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
					GI->PlayerMaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
					UE_LOG(LogCNF, Log, TEXT("[BattleManager] 전투 승리 후 플레이어 HP 동기화: %.0f / %.0f"), GI->PlayerCurrentHP, GI->PlayerMaxHP);
					GI->SaveSession();
				}
			}
			if (UCNF_DeckComponent* DeckComp = PlayerCharacter->FindComponentByClass<UCNF_DeckComponent>())
			{
				DeckComp->DiscardHand();
			}
		}

		bPendingIsVictory = true;
		PendingBattleReward = GenerateBattleReward();
		BeginPendingBattleEnd();
		return true;
	}

	return false;
}

// ─────────────────────────────────────────────────────────────────────────────
// RegisterPendingDeathVisual / OnDeathVisualObserved / FinalizeBattleEnd
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_BattleManager::RegisterPendingDeathVisual(ACNF_CharacterBase* Character)
{
	if (!HasAuthority() || !Character || PendingDeathVisualCharacters.Contains(Character))
	{
		return;
	}

	PendingDeathVisualCharacters.Add(Character);
	Character->OnDeathVisualFinished.AddUObject(this, &ACNF_BattleManager::OnDeathVisualObserved, TWeakObjectPtr<ACNF_CharacterBase>(Character));

	// 콘텐츠 누락 등으로 이 등록(들)이 영원히 안 풀리는 걸 막는 안전장치. 등록될 때마다 새로 갱신한다.
	GetWorldTimerManager().SetTimer(PendingDeathVisualTimeoutHandle, this, &ACNF_BattleManager::OnPendingDeathVisualTimeout, 6.0f, false);
}

void ACNF_BattleManager::OnDeathVisualObserved(TWeakObjectPtr<ACNF_CharacterBase> Character)
{
	if (ACNF_CharacterBase* ResolvedCharacter = Character.Get())
	{
		ResolvedCharacter->OnDeathVisualFinished.RemoveAll(this);
	}
	PendingDeathVisualCharacters.RemoveSingleSwap(Character);

	if (PendingDeathVisualCharacters.IsEmpty())
	{
		GetWorldTimerManager().ClearTimer(PendingDeathVisualTimeoutHandle);
		TryFinalizePendingBattleEnd();
	}
}

void ACNF_BattleManager::OnPendingDeathVisualTimeout()
{
	UE_LOG(LogCNF, Warning, TEXT("[BattleManager] 사망 비주얼 완료 신호(OnDeathVisualFinished)가 제때 오지 않아 강제로 정리함"));

	for (const TWeakObjectPtr<ACNF_CharacterBase>& WeakCharacter : PendingDeathVisualCharacters)
	{
		if (ACNF_CharacterBase* Character = WeakCharacter.Get())
		{
			Character->OnDeathVisualFinished.RemoveAll(this);
		}
	}
	PendingDeathVisualCharacters.Empty();

	TryFinalizePendingBattleEnd();
}

void ACNF_BattleManager::OnResultScreenMinDelayElapsed()
{
	bResultScreenMinDelayElapsed = true;
	TryFinalizePendingBattleEnd();
}

void ACNF_BattleManager::BeginPendingBattleEnd()
{
	bHasPendingBattleEnd = true;
	bResultScreenMinDelayElapsed = false;
	GetWorldTimerManager().SetTimer(ResultScreenMinDelayTimerHandle, this, &ACNF_BattleManager::OnResultScreenMinDelayElapsed, ResultScreenMinDelay, false);
}

void ACNF_BattleManager::TryFinalizePendingBattleEnd()
{
	PendingDeathVisualCharacters.RemoveAll([](const TWeakObjectPtr<ACNF_CharacterBase>& Ptr)
	{
		return !Ptr.IsValid();
	});

	if (bHasPendingBattleEnd && bResultScreenMinDelayElapsed && PendingDeathVisualCharacters.IsEmpty())
	{
		FinalizeBattleEnd();
	}
}

void ACNF_BattleManager::FinalizeBattleEnd()
{
	bHasPendingBattleEnd = false;
	GetWorldTimerManager().ClearTimer(ResultScreenMinDelayTimerHandle);
	Multicast_OnBattleFinished(bPendingIsVictory, PendingBattleReward);
}

// ─────────────────────────────────────────────────────────────────────────────
// GenerateBattleReward
// ─────────────────────────────────────────────────────────────────────────────
FCNF_BattleReward ACNF_BattleManager::GenerateBattleReward()
{
	FCNF_BattleReward Reward;

	// Gold: 15~25 난수
	Reward.GoldReward = FMath::RandRange(15, 25);

	// 카드 드래프트: CardDataTable에서 Basic 및 Status/Curse 제외하고 가중치(Common 60%, Uncommon 30%, Rare 10%) 무작위 3장 선택
	if (CardDataTable)
	{
		TArray<FName> CommonPool;
		TArray<FName> UncommonPool;
		TArray<FName> RarePool;

		FName SelectedCharID = FName("OA");
		if (UWorld* World = GetWorld())
		{
			if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
			{
				SelectedCharID = GI->SelectedCharacterID;
			}
		}

		for (const FName& RowName : CardDataTable->GetRowNames())
		{
			if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(RowName, TEXT("RewardDraftFilter")))
			{
				if (Row->CardRarity == ECNF_CardRarity::Basic ||
					Row->CardType == ECNF_CardType::Status ||
					Row->CardType == ECNF_CardType::Curse)
				{
					continue; // 기본(Basic) 카드 및 상태이상/저주 카드는 보상 목록에서 제외
				}

				// 🎭 1번 캐릭터(OA), 2번 캐릭터(OB), 3번 캐릭터(OC) 전용 카드 및 공용(Common) 카드만 필터링!
				if (!FCNF_CardDataRow::IsCardMatchingCharacter(RowName, SelectedCharID, Row))
				{
					continue;
				}

				switch (Row->CardRarity)
				{
				case ECNF_CardRarity::Rare:     RarePool.Add(RowName);     break;
				case ECNF_CardRarity::Uncommon: UncommonPool.Add(RowName); break;
				case ECNF_CardRarity::Common:   CommonPool.Add(RowName);   break;
				default:                                                   break;
				}
			}
		}

		for (int32 i = 0; i < 3; ++i)
		{
			const float RollVal = FMath::RandRange(0.0f, 100.0f);
			FName ChosenCard = NAME_None;

			if (RollVal > 90.0f && RarePool.Num() > 0)
			{
				const int32 Idx = FMath::RandRange(0, RarePool.Num() - 1);
				ChosenCard = RarePool[Idx];
				RarePool.RemoveAt(Idx);
			}
			else if (RollVal > 60.0f && UncommonPool.Num() > 0)
			{
				const int32 Idx = FMath::RandRange(0, UncommonPool.Num() - 1);
				ChosenCard = UncommonPool[Idx];
				UncommonPool.RemoveAt(Idx);
			}
			else if (CommonPool.Num() > 0)
			{
				const int32 Idx = FMath::RandRange(0, CommonPool.Num() - 1);
				ChosenCard = CommonPool[Idx];
				CommonPool.RemoveAt(Idx);
			}

			if (ChosenCard.IsNone() && RarePool.Num() > 0)
			{
				ChosenCard = RarePool.Pop();
			}

			if (!ChosenCard.IsNone() && !Reward.CardDraftOptions.Contains(ChosenCard))
			{
				Reward.CardDraftOptions.Add(ChosenCard);
			}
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
			if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
			{
				PotionDataTable = GI->GetPotionDataTable();
			}
		}

		if (PotionDataTable)
		{
			TArray<FName> PotionRows = PotionDataTable->GetRowNames();
			if (PotionRows.Num() > 0)
			{
				const int32 RandIdx = FMath::RandRange(0, PotionRows.Num() - 1);
				Reward.PotionIDReward = PotionRows[RandIdx];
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
			if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
			{
				RelicDataTable = GI->GetRelicDataTable();
			}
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
		if (!Combatant || Combatant->GetTeamID() == 0 || !Combatant->IsAlive())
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
