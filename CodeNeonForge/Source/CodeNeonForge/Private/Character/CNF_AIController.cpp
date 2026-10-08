// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_AIController.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_GameMode.h"
#include "Core/CNF_NodeManager.h"
#include "Subsystem/CNF_SettingsSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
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
	DOREPLIFETIME(ACNF_AIController, CurrentIntentIndex);
	DOREPLIFETIME(ACNF_AIController, LastUsedIntentIndex);
	DOREPLIFETIME(ACNF_AIController, ConsecutiveUseCount);
	DOREPLIFETIME(ACNF_AIController, TurnCount);
}

void ACNF_AIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	CurrentIntentIndex = 0;
	LastUsedIntentIndex = INDEX_NONE;
	ConsecutiveUseCount = 0;
	// 🛡️ 첫 번째 SelectNextIntent() 호출 시 ++TurnCount가 수행되므로 0으로 초기화해야 첫 턴에 정확히 1턴이 됨 (2턴 주기 패턴 첫 턴 오발동 방지)
	TurnCount = 0;
	SelectNextIntent();
}

void ACNF_AIController::OnUnPossess()
{
	// 🛡️ 몬스터가 피격 노티파이 전에 사망/빙의 해제될 때 플레이어의 대기 중인 지연 피격 예약 카운터를 안전하게 해소
	if (ACNF_CharacterBase* SelfChar = Cast<ACNF_CharacterBase>(GetPawn()))
	{
		SelfChar->OnAttackImpact.Remove(AttackImpactDelegateHandle);
	}
	AttackImpactDelegateHandle.Reset();

	if (ACNF_CharacterBase* Target = PendingHitTarget.Get())
	{
		Target->NotifyHitReceived();
	}
	PendingHitTarget.Reset();

	Super::OnUnPossess();
}

void ACNF_AIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 🛡️ 컨트롤러 소멸 시 잔류 델리게이트 및 타겟 포인터 피격 카운터 안전 정리
	if (ACNF_CharacterBase* SelfChar = Cast<ACNF_CharacterBase>(GetPawn()))
	{
		SelfChar->OnAttackImpact.Remove(AttackImpactDelegateHandle);
	}
	AttackImpactDelegateHandle.Reset();

	if (ACNF_CharacterBase* Target = PendingHitTarget.Get())
	{
		Target->NotifyHitReceived();
	}
	PendingHitTarget.Reset();

	Super::EndPlay(EndPlayReason);
}

void ACNF_AIController::SelectNextIntent()
{
	const int32 PatternCount = MonsterData.IntentPattern.Num();
	if (PatternCount == 0)
	{
		return;
	}

	const APawn* ControlledPawn = GetPawn();
	const ACNF_CharacterBase* SelfChar = Cast<ACNF_CharacterBase>(ControlledPawn);
	const UAbilitySystemComponent* SelfASC = SelfChar ? SelfChar->GetAbilitySystemComponent() : nullptr;

	float CurrentHPPercent = 1.0f;
	if (SelfASC)
	{
		const float CurHP = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
		const float MaxHP = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
		if (MaxHP > 0.0f)
		{
			CurrentHPPercent = CurHP / MaxHP;
		}
	}

	int32 SelectedIndex = INDEX_NONE;

	// ⭐️ 3번 조건부 (Conditional / State-Based) 검사: HP 비율 또는 턴 주기 조건 우선 판정
	for (int32 i = 0; i < PatternCount; ++i)
	{
		const FCNF_EnemyIntent& Candidate = MonsterData.IntentPattern[i];

		// 연속 사용 제한 판정 (MaxConsecutiveUses == 0 은 제한 없음 / 무제한 사용 허용)
		if (Candidate.MaxConsecutiveUses > 0 && LastUsedIntentIndex == i && ConsecutiveUseCount >= Candidate.MaxConsecutiveUses)
		{
			continue;
		}

		// 특정 턴 주기 조건 (예: 3 = 3턴마다 회복/버프 발동, 전투 시작 첫 턴 오발동 방지)
		if (Candidate.TriggerTurnInterval > 0 && TurnCount > 1 && (TurnCount % Candidate.TriggerTurnInterval == 0))
		{
			SelectedIndex = i;
			UE_LOG(LogCNF, Log, TEXT("[AIController] %s: 3번 조건부 턴 주기(%d턴) 패턴 발동! (인덱스 %d)"),
				SelfChar ? *SelfChar->GetName() : TEXT("Monster"), Candidate.TriggerTurnInterval, i + 1);
			break;
		}

		// HP 비율 조건 (예: 0.5 = 체력 50% 미만 시 특수/페이즈 행동 발동)
		if (Candidate.TriggerHPPercent > 0.0f && CurrentHPPercent <= Candidate.TriggerHPPercent)
		{
			SelectedIndex = i;
			UE_LOG(LogCNF, Log, TEXT("[AIController] %s: 3번 조건부 HP 비율(%.0f%% 이하) 패턴 발동! (인덱스 %d)"),
				SelfChar ? *SelfChar->GetName() : TEXT("Monster"), Candidate.TriggerHPPercent * 100.f, i + 1);
			break;
		}
	}

	// ⭐️ 특수 조건이 걸리지 않은 경우 몬스터의 AIPatternMode에 따른 결정
	if (SelectedIndex == INDEX_NONE)
	{
		switch (MonsterData.AIPatternMode)
		{
		case ECNF_AIPatternMode::WeightedRandom:
		{
			// 2번 확률형 + 연속 제약 (Weighted Random with Anti-Spam Constraints)
			TArray<int32> ValidIndices;
			TArray<float> ValidWeights;

			for (int32 i = 0; i < PatternCount; ++i)
			{
				const FCNF_EnemyIntent& Candidate = MonsterData.IntentPattern[i];

				// 연속 사용 횟수 제한 초과 시 이번 턴 선택에서 제외
				if (Candidate.MaxConsecutiveUses > 0 && LastUsedIntentIndex == i && ConsecutiveUseCount >= Candidate.MaxConsecutiveUses)
				{
					UE_LOG(LogCNF, Log, TEXT("[AIController] %s: 2번 패턴 연속 제한(%d회) 초과로 인덱스 [%d] 임시 제외"),
						SelfChar ? *SelfChar->GetName() : TEXT("Monster"), Candidate.MaxConsecutiveUses, i + 1);
					continue;
				}

				ValidIndices.Add(i);
				ValidWeights.Add(FMath::Max(0.1f, Candidate.Weight));
			}

			if (!ValidIndices.IsEmpty())
			{
				float TotalWeight = 0.0f;
				for (float W : ValidWeights)
				{
					TotalWeight += W;
				}

				float Roll = FMath::RandRange(0.0f, TotalWeight);
				for (int32 j = 0; j < ValidIndices.Num(); ++j)
				{
					Roll -= ValidWeights[j];
					if (Roll <= 0.0f)
					{
						SelectedIndex = ValidIndices[j];
						break;
					}
				}
				if (SelectedIndex == INDEX_NONE)
				{
					SelectedIndex = ValidIndices.Last();
				}
			}
			else
			{
				SelectedIndex = 0;
			}
			break;
		}
		case ECNF_AIPatternMode::Sequential:
		case ECNF_AIPatternMode::Conditional:
		default:
		{
			// 1번 고정 순차 순회형 (1 -> 2 -> 3 -> 1)
			if (CurrentIntentIndex < 0 || CurrentIntentIndex >= PatternCount)
			{
				CurrentIntentIndex = 0;
			}
			SelectedIndex = CurrentIntentIndex;

			// 다음 턴을 위해 인덱스 1 증가 (마지막 패턴 사용 후엔 0으로 자동 루프)
			CurrentIntentIndex = (CurrentIntentIndex + 1) % PatternCount;
			break;
		}
		}
	}

	// 연속 사용 횟수 업데이트
	if (SelectedIndex == LastUsedIntentIndex)
	{
		++ConsecutiveUseCount;
	}
	else
	{
		LastUsedIntentIndex = SelectedIndex;
		ConsecutiveUseCount = 1;
	}

	CurrentIntent = MonsterData.IntentPattern[SelectedIndex];
	++TurnCount;

	UE_LOG(LogCNF, Log, TEXT("[AIController] %s 의도 선택 완료: [%d / %d] (Mode=%d, IntentType=%d, Value=%.0f)"),
		SelfChar ? *SelfChar->GetName() : TEXT("Monster"),
		SelectedIndex + 1, PatternCount, (int32)MonsterData.AIPatternMode, (int32)CurrentIntent.IntentType, CurrentIntent.Value);

	if (ACNF_CharacterBase* ControlledChar = Cast<ACNF_CharacterBase>(GetPawn()))
	{
		ControlledChar->UpdateIntentWidget(CurrentIntent.IntentType, GetPreviewIntentDamage());
	}
}

void ACNF_AIController::ExecuteCurrentIntent()
{
	APawn* ControlledPawn = GetPawn();
	ACNF_CharacterBase* SelfChar = Cast<ACNF_CharacterBase>(ControlledPawn);
	if (!SelfChar || !SelfChar->IsAlive())
	{
		return;
	}

	// 직전 공격이 OnAttackImpact를 못 받았을 경우(Notify 누락) 지금이라도 강제로 반영해서 밀린 피격 모션/체력바/카운터 누수를 막는다.
	if (AttackImpactDelegateHandle.IsValid())
	{
		UE_LOG(LogCNF, Warning, TEXT("[AIController] %s: 직전 공격의 OnAttackImpact가 제때 발동되지 않아 강제로 반영함. AttackSequence + Notify(CNF_AnimNotify_AttackImpact) 세팅을 확인할 것"),
			*SelfChar->GetName());
		HandleAttackImpact();
	}

	UWorld* World = GetWorld();
	ACNF_BattleManager* BM = ACNF_BattleManager::Get(World);
	ACNF_CharacterBase* PlayerTarget = BM ? BM->PlayerCharacter : nullptr;

	// 🛡️ 다수 몬스터 전투 시 선행 몬스터의 공격으로 플레이어가 이미 사망한 경우 후속 행동 스킵
	if (!PlayerTarget || !PlayerTarget->IsAlive())
	{
		UE_LOG(LogCNF, Log, TEXT("[AIController] %s: 플레이어가 이미 사망 상태이므로 몬스터 행동 스킵"), *SelfChar->GetName());
		return;
	}

	UAbilitySystemComponent* SelfASC = SelfChar->GetAbilitySystemComponent();
	UAbilitySystemComponent* TargetASC = PlayerTarget ? PlayerTarget->GetAbilitySystemComponent() : nullptr;

	if (SelfASC)
	{
		const float StunVal = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetStunnedAttribute());
		const float ShockVal = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetShockAttribute());

		if (ShockVal >= 4.0f || StunVal > 0.0f)
		{
			if (ShockVal >= 4.0f)
			{
				const float NewShock = ShockVal - 1.0f;
				SelfASC->SetNumericAttributeBase(UCNF_AttributeSet::GetShockAttribute(), NewShock);
				UE_LOG(LogCNF, Warning, TEXT("[AIController] %s: 감전 4스택 누적 확정 행동불가 발동! 행동 스킵 및 감전 스택 1 감소 -> %.0f"),
					*SelfChar->GetName(), NewShock);
			}
			if (StunVal > 0.0f)
			{
				SelfASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStunnedAttribute(), FMath::Max(0.0f, StunVal - 1.0f));
			}

			SelfChar->UpdateStatusEffectWidget();
			UE_LOG(LogCNF, Warning, TEXT("[AIController] %s: 감전/스턴 행동불가 상태로 인해 이번 턴 공격/행동 스킵 완료"),
				*SelfChar->GetName());
			return;
		}
	}

	switch (CurrentIntent.IntentType)
	{
	case ECNF_EnemyIntentType::Attack:
	{
		if (TargetASC && SelfASC)
		{
			int32 StageIndex = 1;
			if (ACNF_NodeManager* NM = ACNF_NodeManager::Get(World))
			{
				StageIndex = NM->StageIndex;
			}
			else if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(World ? World->GetFirstPlayerController() : nullptr))
			{
				if (ACNF_NodeManager* PCNM = PC->GetNodeManager())
				{
					StageIndex = PCNM->StageIndex;
				}
			}

			// ⭐️ 스테이지 비례 공격력 보정: BaseAttack + AttackPerStage * (StageIndex - 1)
			const float StageAttackBonus = MonsterData.AttackPerStage * FMath::Max(0, StageIndex - 1);
			const float BaseIntentValue = CurrentIntent.Value + StageAttackBonus;

			// Weak / Vulnerable 스탯 캡처 적용
			const float SelfWeak = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute());
			const float TargetVulnerable = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute());

			const float WeakMult = (SelfWeak > 0.0f) ? 0.75f : 1.0f;
			const float VulnerableMult = (TargetVulnerable > 0.0f) ? 1.5f : 1.0f;

			const float Strength = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
			// 🛡️ 기본 피해량이 0 이하인 의도는 힘(Strength) 버프가 있더라도 피해량이 가산되지 않도록 예고 수식과 완벽 일치 보장
			const float EffectiveStrength = (BaseIntentValue > 0.0f) ? FMath::Max(0.0f, BaseIntentValue + Strength) : 0.0f;
			const float TotalDamage = FMath::FloorToFloat(FMath::Max(0.0f, EffectiveStrength * WeakMult * VulnerableMult));
			const float TargetBlock = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());

			const float FinalDamage = FMath::Max(0.0f, TotalDamage - TargetBlock);
			const float RemainingBlock = FMath::Max(0.0f, TargetBlock - TotalDamage);

			// AttackSequence가 없으면 Notify가 영영 안 와서 피격 모션/체력바가 멈춰버리니, 그때는 지연 없이 즉시 반영한다.
			const bool bCanDeferToNotify = !MonsterData.AttackSequence.IsNull();

			if (TotalDamage > 0.0f && PlayerTarget && bCanDeferToNotify)
			{
				PlayerTarget->ReserveDeferredHitVisual();
			}

			TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), RemainingBlock);

			const float CurrentHealth = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			TargetASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Max(0.0f, CurrentHealth - FinalDamage));

			// (체력 감소 시 CNF_CharacterBase::HandleHealthAttributeChanged에서 피격 횟수가 1회 자동으로 올라갑니다)
			// 방어도로 완전히 막혔으면 1/3 세기로, 체력까지 깎였으면 정상 세기로.
			if (TotalDamage > 0.0f && PlayerTarget)
			{
				const float ShakeIntensity = (FinalDamage > 0.0f) ? 1.0f : (1.0f / 3.0f);
				if (bCanDeferToNotify)
				{
					PendingHitTarget = PlayerTarget;
					PendingShakeIntensity = ShakeIntensity;
					AttackImpactDelegateHandle = SelfChar->OnAttackImpact.AddUObject(this, &ACNF_AIController::HandleAttackImpact);
				}
				else
				{
					PlayerTarget->NotifyHitReceived();
					SpawnAttackImpactEffects(PlayerTarget);
					if (ACNF_GameMode* GM = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(World)))
					{
						GM->PlayBattleCameraShake(ShakeIntensity);
					}
				}
			}

			// 🌟 화염 장막 (FlameBarrier): 이번 턴 피격 시 공격자(몬스터)에게 4(6) 반사 대미지 즉시 적용
			if (PlayerTarget)
			{
				for (const FCNF_TurnTriggerBuff& Buff : PlayerTarget->ActiveTurnBuffs)
				{
					if (Buff.EffectType == ECNF_TurnBuffEffect::FlameBarrier && Buff.Value > 0.0f)
					{
						const float CurEnemyBlock = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
						const float BlockToAbsorb = FMath::Min(CurEnemyBlock, Buff.Value);
						const float RemainingDamage = Buff.Value - BlockToAbsorb;

						if (BlockToAbsorb > 0.0f)
						{
							SelfASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), CurEnemyBlock - BlockToAbsorb);
						}

						if (RemainingDamage > 0.0f)
						{
							const float CurEnemyHP = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
							const float NewEnemyHP = FMath::Max(0.0f, CurEnemyHP - RemainingDamage);
							SelfASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewEnemyHP);
							UE_LOG(LogCNF, Log, TEXT("[FlameBarrier] 화염 장막 반사: 몬스터(%s)에 %.1f 반사 피해 적용! (남은 HP: %.1f)"),
								*SelfChar->GetName(), RemainingDamage, NewEnemyHP);
						}
						else
						{
							UE_LOG(LogCNF, Log, TEXT("[FlameBarrier] 화염 장막 반사: 몬스터(%s)의 방어도로 %.1f 피해 전액 흡수됨"),
								*SelfChar->GetName(), BlockToAbsorb);
						}

						SelfChar->NotifyHitReceived();
						SelfChar->UpdateStatusEffectWidget();
						break;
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
			SelfChar->UpdateStatusEffectWidget();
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
			SelfChar->UpdateStatusEffectWidget();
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
			if (PlayerTarget)
			{
				PlayerTarget->UpdateStatusEffectWidget();
			}
		}
		break;
	}
	default:
		break;
	}
}

void ACNF_AIController::HandleAttackImpact()
{
	if (ACNF_CharacterBase* SelfChar = Cast<ACNF_CharacterBase>(GetPawn()))
	{
		SelfChar->OnAttackImpact.Remove(AttackImpactDelegateHandle);
	}
	AttackImpactDelegateHandle.Reset();

	if (ACNF_CharacterBase* Target = PendingHitTarget.Get())
	{
		Target->NotifyHitReceived();
		SpawnAttackImpactEffects(Target);

		if (ACNF_GameMode* GM = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(GetWorld())))
		{
			GM->PlayBattleCameraShake(PendingShakeIntensity);
		}
	}
	PendingHitTarget.Reset();
}

void ACNF_AIController::SpawnAttackImpactEffects(ACNF_CharacterBase* Target) const
{
	UWorld* World = GetWorld();
	if (!Target || !World)
	{
		return;
	}

	const FVector Location = Target->GetActorLocation();

	if (!MonsterData.AttackImpactVFX.IsNull())
	{
		if (UNiagaraSystem* VFXSystem = MonsterData.AttackImpactVFX.LoadSynchronous())
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, VFXSystem, Location);
		}
	}

	if (!MonsterData.AttackImpactSFX.IsNull())
	{
		if (USoundBase* SFX = MonsterData.AttackImpactSFX.LoadSynchronous())
		{
			float EffectiveSFXVolume = 1.0f;
			if (UGameInstance* GI = World->GetGameInstance())
			{
				if (UCNF_SettingsSubsystem* SettingsSub = GI->GetSubsystem<UCNF_SettingsSubsystem>())
				{
					EffectiveSFXVolume = SettingsSub->GetEffectiveSFXVolume();
				}
			}
			UGameplayStatics::SpawnSoundAtLocation(World, SFX, Location, FRotator::ZeroRotator, EffectiveSFXVolume);
		}
	}
}

float ACNF_AIController::GetPreviewIntentDamage() const
{
	int32 StageIndex = 1;
	if (const UWorld* World = GetWorld())
	{
		if (ACNF_NodeManager* NM = ACNF_NodeManager::Get(World))
		{
			StageIndex = NM->StageIndex;
		}
		else if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(World->GetFirstPlayerController()))
		{
			if (ACNF_NodeManager* PCNM = PC->GetNodeManager())
			{
				StageIndex = PCNM->StageIndex;
			}
		}
	}

	const float StageAttackBonus = MonsterData.AttackPerStage * FMath::Max(0, StageIndex - 1);
	const float BaseIntentValue = CurrentIntent.Value + StageAttackBonus;

	if (CurrentIntent.IntentType != ECNF_EnemyIntentType::Attack)
	{
		return BaseIntentValue;
	}

	const APawn* ControlledPawn = GetPawn();
	const ACNF_CharacterBase* SelfChar = Cast<ACNF_CharacterBase>(ControlledPawn);
	if (!SelfChar)
	{
		return BaseIntentValue;
	}

	const UWorld* World = GetWorld();
	const ACNF_BattleManager* BM = ACNF_BattleManager::Get(World);
	const ACNF_CharacterBase* PlayerTarget = BM ? BM->PlayerCharacter : nullptr;

	const UAbilitySystemComponent* SelfASC = SelfChar->GetAbilitySystemComponent();
	if (SelfASC)
	{
		const float StunVal = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetStunnedAttribute());
		const float ShockVal = SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetShockAttribute());
		if (StunVal > 0.0f || ShockVal >= 4.0f)
		{
			return 0.0f;
		}
	}

	const UAbilitySystemComponent* TargetASC = PlayerTarget ? PlayerTarget->GetAbilitySystemComponent() : nullptr;

	const float SelfWeak = SelfASC ? SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute()) : 0.0f;
	const float TargetVulnerable = TargetASC ? TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute()) : 0.0f;

	const float WeakMult = (SelfWeak > 0.0f) ? 0.75f : 1.0f;
	const float VulnerableMult = (TargetVulnerable > 0.0f) ? 1.5f : 1.0f;

	const float Strength = SelfASC ? SelfASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute()) : 0.0f;
	// 🛡️ 기본 피해량이 0 이하인 의도는 힘(Strength) 버프가 있더라도 피해량이 가산되지 않도록 불변식 보장
	const float EffectiveStrength = (BaseIntentValue > 0.0f) ? FMath::Max(0.0f, BaseIntentValue + Strength) : 0.0f;
	const float TotalDamage = FMath::FloorToFloat(FMath::Max(0.0f, EffectiveStrength * WeakMult * VulnerableMult));

	return TotalDamage;
}
