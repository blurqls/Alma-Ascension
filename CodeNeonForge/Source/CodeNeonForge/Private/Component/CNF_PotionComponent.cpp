// Fill out your copyright notice in the Description page of Project Settings.

#include "Component/CNF_PotionComponent.h"
#include "CodeNeonForge.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Character/CNF_CharacterBase.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_GameMode.h"
#include "Subsystem/CNF_UISFXSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Math/UnrealMathUtility.h"

UCNF_PotionComponent::UCNF_PotionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	PotionSlots.SetNum(3);
}


const FCNF_PotionDataRow* UCNF_PotionComponent::FindPotionRow(FName PotionID) const
{
	if (!PotionDataTable)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			const_cast<UCNF_PotionComponent*>(this)->PotionDataTable = GI->GetPotionDataTable();
		}
	}

	if (!PotionDataTable || PotionID.IsNone())
	{
		return nullptr;
	}
	return PotionDataTable->FindRow<FCNF_PotionDataRow>(PotionID, TEXT("CNF_PotionComponent"));
}

UCNF_AttributeSet* UCNF_PotionComponent::GetOwnerAttributeSet() const
{
	const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(GetOwner());
	if (!ASI)
	{
		return nullptr;
	}

	UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent();
	if (!ASC)
	{
		return nullptr;
	}

	return const_cast<UCNF_AttributeSet*>(ASC->GetSet<UCNF_AttributeSet>());
}

UCNF_AttributeSet* UCNF_PotionComponent::GetTargetAttributeSet(AActor* TargetActor) const
{
	if (!TargetActor)
	{
		return nullptr;
	}

	const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(TargetActor);
	if (!ASI)
	{
		return nullptr;
	}

	UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent();
	if (!ASC)
	{
		return nullptr;
	}

	return const_cast<UCNF_AttributeSet*>(ASC->GetSet<UCNF_AttributeSet>());
}

void UCNF_PotionComponent::ClearSlot(int32 SlotIndex)
{
	if (!PotionSlots.IsValidIndex(SlotIndex))
	{
		UE_LOG(LogCNF, Warning, TEXT("[PotionComponent] ClearSlot: 유효하지 않은 슬롯 인덱스 %d (총 슬롯: %d)"), SlotIndex, PotionSlots.Num());
		return;
	}
	PotionSlots[SlotIndex].PotionID = NAME_None;

	// 🛡️ 버리기(Discard) 시 OnPotionUsed를 호출하면 물약 사용 트리거 유물이 오발동하므로
	// UI 슬롯 비우기용 OnPotionEquipped만 브로드캐스트
	OnPotionEquipped.Broadcast(SlotIndex, NAME_None);

	if (const AActor* OwnerActor = GetOwner())
	{
		if (UGameInstance* GI = OwnerActor->GetGameInstance())
		{
			if (UCNF_GameInstance* CNFGI = Cast<UCNF_GameInstance>(GI))
			{
				CNFGI->AcquiredPotionIDs.Empty();
				for (const FCNF_PotionSlot& Slot : PotionSlots)
				{
					if (!Slot.PotionID.IsNone())
					{
						CNFGI->AcquiredPotionIDs.Add(Slot.PotionID);
					}
				}
				CNFGI->SaveSession();
			}
		}
	}
}


bool UCNF_PotionComponent::UsePotion(int32 SlotIndex, AActor* TargetActor)
{
	//  슬롯 유효성 검사
	if (!PotionSlots.IsValidIndex(SlotIndex) || PotionSlots[SlotIndex].PotionID.IsNone())
	{
		return false;
	}

	const FCNF_PotionDataRow* Row = FindPotionRow(PotionSlots[SlotIndex].PotionID);
	if (!Row)
	{
		return false;
	}

	bool bEffectApplied = false;

	//  효과 타입 분기
	switch (Row->EffectType)
	{
		case ECNF_PotionEffectType::Heal:
		{
			UCNF_AttributeSet* AS = GetOwnerAttributeSet();
			if (AS)
			{
				const float NewHealth = FMath::Clamp(AS->GetHealth() + Row->Value, 0.f, AS->GetMaxHealth());
				AS->SetHealth(NewHealth);
				bEffectApplied = true;
				UCNF_UISFXSubsystem::Play(GetOwner(), ECNF_UISFXType::PotionUse);

				if (const AActor* OwnerActor = GetOwner())
				{
					if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(OwnerActor->GetGameInstance()))
					{
						GI->PlayerCurrentHP = NewHealth;
						GI->PlayerMaxHP = AS->GetMaxHealth();
					}
				}

				if (ACNF_CharacterBase* OwnerChar = Cast<ACNF_CharacterBase>(GetOwner()))
				{
					OwnerChar->UpdateStatusEffectWidget();
				}
			}
			break;
		}

		case ECNF_PotionEffectType::Energy:
		{
			UCNF_AttributeSet* AS = GetOwnerAttributeSet();
			if (AS)
			{
				AS->SetMana(FMath::Max(0.f, AS->GetMana() + Row->Value));
				bEffectApplied = true;
				UCNF_UISFXSubsystem::Play(GetOwner(), ECNF_UISFXType::PotionUse);
			}
			break;
		}

		case ECNF_PotionEffectType::Block:
		{
			UCNF_AttributeSet* AS = GetOwnerAttributeSet();
			if (AS)
			{
				AS->SetBlock(AS->GetBlock() + Row->Value);
				bEffectApplied = true;
				UCNF_UISFXSubsystem::Play(GetOwner(), ECNF_UISFXType::PotionUse);

				if (ACNF_CharacterBase* OwnerChar = Cast<ACNF_CharacterBase>(GetOwner()))
				{
					OwnerChar->UpdateStatusEffectWidget();
				}
			}
			break;
		}

		case ECNF_PotionEffectType::DebuffWeak:
		{
			AActor* ActualTarget = TargetActor;
			if (!ActualTarget && GetWorld())
			{
				if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
				{
					ActualTarget = BM->GetDefaultEnemyTarget();
				}
			}

			if (ACNF_CharacterBase* TargetChar = Cast<ACNF_CharacterBase>(ActualTarget))
			{
				ACNF_CharacterBase* OwnerChar = Cast<ACNF_CharacterBase>(GetOwner());
				if (!TargetChar->IsAlive() || (OwnerChar && TargetChar->GetTeamID() == OwnerChar->GetTeamID()))
				{
					UE_LOG(LogCNF, Warning, TEXT("[PotionComponent] DebuffWeak 물약: 대상이 사망했거나 아군이므로 사용 거부"));
					return false;
				}
			}

			UCNF_AttributeSet* AS = GetTargetAttributeSet(ActualTarget);
			if (AS && AS->GetHealth() > 0.0f)
			{
				AS->SetWeak(AS->GetWeak() + Row->Value);
				bEffectApplied = true;
				UCNF_UISFXSubsystem::Play(GetOwner(), ECNF_UISFXType::PotionUse);
			}

			if (ACNF_CharacterBase* TargetChar = Cast<ACNF_CharacterBase>(ActualTarget))
			{
				TargetChar->UpdateStatusEffectWidget();
			}
			break;
		}

		case ECNF_PotionEffectType::Poison:
		{
			AActor* ActualTarget = TargetActor;
			if (!ActualTarget && GetWorld())
			{
				if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
				{
					ActualTarget = BM->GetDefaultEnemyTarget();
				}
			}

			if (ACNF_CharacterBase* TargetChar = Cast<ACNF_CharacterBase>(ActualTarget))
			{
				ACNF_CharacterBase* OwnerChar = Cast<ACNF_CharacterBase>(GetOwner());
				if (!TargetChar->IsAlive() || (OwnerChar && TargetChar->GetTeamID() == OwnerChar->GetTeamID()))
				{
					UE_LOG(LogCNF, Warning, TEXT("[PotionComponent] Poison 물약: 대상이 사망했거나 아군이므로 사용 거부"));
					return false;
				}
			}

			UCNF_AttributeSet* AS = GetTargetAttributeSet(ActualTarget);
			if (AS && AS->GetHealth() > 0.0f)
			{
				AS->SetPoison(AS->GetPoison() + Row->Value);
				bEffectApplied = true;
				UCNF_UISFXSubsystem::Play(GetOwner(), ECNF_UISFXType::PotionUse);
			}

			if (ACNF_CharacterBase* TargetChar = Cast<ACNF_CharacterBase>(ActualTarget))
			{
				TargetChar->UpdateStatusEffectWidget();
			}
			break;
		}

		case ECNF_PotionEffectType::BombDamage:
		{
			AActor* ActualTarget = TargetActor;
			if (!ActualTarget && GetWorld())
			{
				if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
				{
					ActualTarget = BM->GetDefaultEnemyTarget();
				}
			}

			if (ACNF_CharacterBase* TargetChar = Cast<ACNF_CharacterBase>(ActualTarget))
			{
				ACNF_CharacterBase* OwnerChar = Cast<ACNF_CharacterBase>(GetOwner());
				if (!TargetChar->IsAlive() || (OwnerChar && TargetChar->GetTeamID() == OwnerChar->GetTeamID()))
				{
					UE_LOG(LogCNF, Warning, TEXT("[PotionComponent] BombDamage 물약: 대상이 사망했거나 아군이므로 사용 거부"));
					return false;
				}
			}

			UCNF_AttributeSet* AS = GetTargetAttributeSet(ActualTarget);
			if (AS && AS->GetHealth() > 0.0f)
			{
				// Block 우선 흡수 후 초과분만 Health 감소
				const float RemainingBlock = FMath::Max(0.f, AS->GetBlock() - Row->Value);
				const float DamageToHealth = FMath::Max(0.f, Row->Value - AS->GetBlock());
				AS->SetBlock(RemainingBlock);
				const float NewHealth = FMath::Max(0.f, AS->GetHealth() - DamageToHealth);
				AS->SetHealth(NewHealth);
				bEffectApplied = true;
				UCNF_UISFXSubsystem::Play(GetOwner(), ECNF_UISFXType::PotionUse);

				if (ACNF_CharacterBase* TargetChar = Cast<ACNF_CharacterBase>(ActualTarget))
				{
					if (TargetChar->IsAlive())
					{
						TargetChar->NotifyHitReceived();
					}
					else
					{
						TargetChar->HandleDeath(TargetChar);
					}
				}

				if (UWorld* World = GetWorld())
				{
					if (ACNF_GameMode* GM = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(World)))
					{
						const float ShakeIntensity = (DamageToHealth > 0.0f) ? 1.0f : 0.33f;
						GM->PlayBattleCameraShake(ShakeIntensity);
					}
				}
			}
			break;
		}

		case ECNF_PotionEffectType::Resurrect:
		{
			// 부활 물약은 수동 사용 불가 — 플레이어가 치명상을 입었을 때 자동 발동
			UE_LOG(LogCNF, Warning, TEXT("[PotionComponent] 부활 물약은 직접 마실 수 없습니다. 치명상을 입었을 때 자동으로 발동됩니다."));
			return false;
		}
	}

	if (bEffectApplied)
	{
		// 🛡️ 효과 적용 성공 시에만 물약 사용 델리게이트 통보 및 슬롯 소모
		OnPotionUsed.Broadcast(SlotIndex);
		ClearSlot(SlotIndex);
		return true;
	}

	return false;
}



bool UCNF_PotionComponent::EquipPotion(FName PotionID)
{
	if (PotionID.IsNone())
	{
		return false;
	}

	for (int32 i = 0; i < PotionSlots.Num(); ++i)
	{
		if (PotionSlots[i].PotionID.IsNone())
		{
			PotionSlots[i].PotionID = PotionID;
			OnPotionEquipped.Broadcast(i, PotionID);

			if (const AActor* OwnerActor = GetOwner())
			{
				if (UGameInstance* GI = OwnerActor->GetGameInstance())
				{
					if (UCNF_GameInstance* CNFGI = Cast<UCNF_GameInstance>(GI))
					{
						CNFGI->AcquiredPotionIDs.Empty();
						for (const FCNF_PotionSlot& Slot : PotionSlots)
						{
							if (!Slot.PotionID.IsNone())
							{
								CNFGI->AcquiredPotionIDs.Add(Slot.PotionID);
							}
						}
						CNFGI->SaveSession();
					}
				}
			}

			return true;
		}
	}

	// 슬롯이 모두 꽉 참
	return false;
}


void UCNF_PotionComponent::DiscardPotion(int32 SlotIndex)
{
	if (!PotionSlots.IsValidIndex(SlotIndex) || PotionSlots[SlotIndex].PotionID.IsNone())
	{
		return;
	}

	ClearSlot(SlotIndex);
}

bool UCNF_PotionComponent::TryConsumeResurrectPotion(float MaxHealth, float& OutHealAmount, FName& OutPotionID)
{
	if (!PotionDataTable)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			PotionDataTable = GI->GetPotionDataTable();
		}
	}

	for (int32 i = 0; i < PotionSlots.Num(); ++i)
	{
		const FName SlotPotionID = PotionSlots[i].PotionID;
		if (SlotPotionID.IsNone())
		{
			continue;
		}

		const FCNF_PotionDataRow* Row = PotionDataTable ? PotionDataTable->FindRow<FCNF_PotionDataRow>(SlotPotionID, TEXT("TryConsumeResurrectPotion")) : nullptr;
		const bool bIsResurrect = (Row && Row->EffectType == ECNF_PotionEffectType::Resurrect) || SlotPotionID.ToString().Contains(TEXT("Fairy"));

		if (bIsResurrect)
		{
			OutPotionID = SlotPotionID;
			const float Ratio = (Row && Row->Value > 0.0f) ? Row->Value : 0.3f;
			OutHealAmount = FMath::Max(1.0f, MaxHealth * Ratio);

			UE_LOG(LogCNF, Warning, TEXT("[PotionComponent] 부활 물약(%s) 자동 발동! 슬롯=%d, 회복량=%.0f (최대 체력의 %.0f%%)"),
				*SlotPotionID.ToString(), i, OutHealAmount, Ratio * 100.0f);

			// 🛡️ 부활 물약 자동 소모 시 물약 사용 델리게이트 통보
			OnPotionUsed.Broadcast(i);
			ClearSlot(i);
			return true;
		}
	}

	return false;
}

bool UCNF_PotionComponent::IsSlotEmpty(int32 SlotIndex) const
{
	return !PotionSlots.IsValidIndex(SlotIndex) || PotionSlots[SlotIndex].PotionID.IsNone();
}
