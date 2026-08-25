// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_AIController.h"
#include "Character/CNF_CharacterBase.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Core/CNF_BattleManager.h"
#include "Data/CNF_CardDataRow.h"
#include "Kismet/GameplayStatics.h"
#include "CodeNeonForge.h"

#include "Net/UnrealNetwork.h"

ACNF_AIController::ACNF_AIController()
{
	bReplicates = true;
}

void ACNF_AIController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACNF_AIController, CurrentIntent);
}

void ACNF_AIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	SelectNextIntent();
}

void ACNF_AIController::SelectNextIntent()
{
	if (MonsterData.IntentPattern.Num() == 0)
	{
		return;
	}

	// 의도 패턴 배열에서 무작위 선택
	const int32 RandomIndex = FMath::RandRange(0, MonsterData.IntentPattern.Num() - 1);
	CurrentIntent = MonsterData.IntentPattern[RandomIndex];

	if (ACNF_CharacterBase* ControlledChar = Cast<ACNF_CharacterBase>(GetPawn()))
	{
		ControlledChar->UpdateIntentWidget(CurrentIntent.IntentType, GetPreviewIntentDamage());
	}
}

void ACNF_AIController::ExecuteCurrentIntent()
{
	APawn* ControlledPawn = GetPawn();
	ACNF_CharacterBase* SelfChar = Cast<ACNF_CharacterBase>(ControlledPawn);
	if (!SelfChar)
	{
		return;
	}

	UWorld* World = GetWorld();
	ACNF_BattleManager* BM = World ? Cast<ACNF_BattleManager>(UGameplayStatics::GetActorOfClass(World, ACNF_BattleManager::StaticClass())) : nullptr;
	ACNF_CharacterBase* PlayerTarget = BM ? BM->PlayerCharacter : nullptr;

	UAbilitySystemComponent* SelfASC = SelfChar->GetAbilitySystemComponent();
	UAbilitySystemComponent* TargetASC = PlayerTarget ? PlayerTarget->GetAbilitySystemComponent() : nullptr;

	if (SelfASC)
	{
		const float StunVal = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetStunnedAttribute());
		if (StunVal > 0.0f)
		{
			SelfASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStunnedAttribute(), FMath::Max(0.0f, StunVal - 1.0f));
			UE_LOG(LogCNF, Warning, TEXT("[AIController] %s: 감전 행동불가(Stun) 상태로 인해 이번 턴 공격/행동 스킵! (남은 스턴 턴: %.0f)"),
				*SelfChar->GetName(), FMath::Max(0.0f, StunVal - 1.0f));
			SelectNextIntent();
			return;
		}
	}

	switch (CurrentIntent.IntentType)
	{
	case ECNF_EnemyIntentType::Attack:
	{
		if (TargetASC && SelfASC)
		{
			// Weak / Vulnerable 스탯 캡처 적용
			const float SelfWeak = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute());
			const float TargetVulnerable = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute());

			const float WeakMult = (SelfWeak > 0.0f) ? 0.5f : 1.0f;
			const float VulnerableMult = (TargetVulnerable > 0.0f) ? 1.5f : 1.0f;

			const float Strength = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
			const float EffectiveStrength = FMath::Max(0.0f, CurrentIntent.Value + Strength);
			const float TotalDamage = FMath::FloorToFloat(FMath::Max(0.0f, EffectiveStrength * WeakMult * VulnerableMult));
			const float TargetBlock = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());

			const float FinalDamage = FMath::Max(0.0f, TotalDamage - TargetBlock);
			const float RemainingBlock = FMath::Max(0.0f, TargetBlock - TotalDamage);

			TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), RemainingBlock);

			const float CurrentHealth = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Max(0.0f, CurrentHealth - FinalDamage));

			// (체력 감소 시 CNF_CharacterBase::HandleHealthAttributeChanged에서 피격 횟수가 1회 자동으로 올라갑니다)

			// 🌟 화염 장막 (FlameBarrier): 이번 턴 피격 시 공격자(몬스터)에게 4(6) 반사 대미지 즉시 적용
			if (PlayerTarget)
			{
				for (const FCNF_TurnTriggerBuff& Buff : PlayerTarget->ActiveTurnBuffs)
				{
					if (Buff.EffectType == ECNF_TurnBuffEffect::FlameBarrier && Buff.Value > 0.0f)
					{
						const float CurEnemyHP = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
						const float NewEnemyHP = FMath::Max(0.0f, CurEnemyHP - Buff.Value);
						SelfASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewEnemyHP);
						UE_LOG(LogCNF, Log, TEXT("[FlameBarrier] 화염 장막 반사: 몬스터(%s)에 %.1f 반사 피해 적용! (남은 HP: %.1f)"),
							*SelfChar->GetName(), Buff.Value, NewEnemyHP);
					}
				}
			}
		}
		break;
	}
	case ECNF_EnemyIntentType::Defend:
	{
		if (SelfASC)
		{
			// 몬스터 방어도 획득
			const float CurrentBlock = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
			SelfASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), CurrentBlock + CurrentIntent.Value);
		}
		break;
	}
	case ECNF_EnemyIntentType::Buff:
	{
		if (SelfASC)
		{
			// 몬스터 자신 힘(Strength) 버프 가산
			const float CurrentStrength = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
			SelfASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), CurrentStrength + CurrentIntent.Value);
		}
		break;
	}
	case ECNF_EnemyIntentType::Debuff:
	{
		if (TargetASC)
		{
			// 플레이어 대상 약화(Weak) 디버프 부여
			const float CurrentWeak = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute());
			TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetWeakAttribute(), CurrentWeak + CurrentIntent.Value);
		}
		break;
	}
	default:
		break;
	}
}

float ACNF_AIController::GetPreviewIntentDamage() const
{
	if (CurrentIntent.IntentType != ECNF_EnemyIntentType::Attack)
	{
		return CurrentIntent.Value;
	}

	const APawn* ControlledPawn = GetPawn();
	const ACNF_CharacterBase* SelfChar = Cast<ACNF_CharacterBase>(ControlledPawn);
	if (!SelfChar)
	{
		return CurrentIntent.Value;
	}

	const UWorld* World = GetWorld();
	const ACNF_BattleManager* BM = World ? Cast<ACNF_BattleManager>(UGameplayStatics::GetActorOfClass(World, ACNF_BattleManager::StaticClass())) : nullptr;
	const ACNF_CharacterBase* PlayerTarget = BM ? BM->PlayerCharacter : nullptr;

	const UAbilitySystemComponent* SelfASC = SelfChar->GetAbilitySystemComponent();
	const UAbilitySystemComponent* TargetASC = PlayerTarget ? PlayerTarget->GetAbilitySystemComponent() : nullptr;

	const float SelfWeak = SelfASC ? SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute()) : 0.0f;
	const float TargetVulnerable = TargetASC ? TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute()) : 0.0f;

	const float WeakMult = (SelfWeak > 0.0f) ? 0.5f : 1.0f;
	const float VulnerableMult = (TargetVulnerable > 0.0f) ? 1.5f : 1.0f;

	const float Strength = SelfASC ? SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute()) : 0.0f;
	const float EffectiveStrength = FMath::Max(0.0f, CurrentIntent.Value + Strength);
	const float TotalDamage = FMath::FloorToFloat(FMath::Max(0.0f, EffectiveStrength * WeakMult * VulnerableMult));

	return TotalDamage;
}
