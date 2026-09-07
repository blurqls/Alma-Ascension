// Fill out your copyright notice in the Description page of Project Settings.

#include "Component/CNF_PotionComponent.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Character/CNF_CharacterBase.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Math/UnrealMathUtility.h"

UCNF_PotionComponent::UCNF_PotionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	PotionSlots.SetNum(3);
}

void UCNF_PotionComponent::BeginPlay()
{
	Super::BeginPlay();
}


const FCNF_PotionDataRow* UCNF_PotionComponent::FindPotionRow(FName PotionID) const
{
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
		UE_LOG(LogTemp, Warning, TEXT("[PotionComponent] ClearSlot: 유효하지 않은 슬롯 인덱스 %d (총 슬롯: %d)"), SlotIndex, PotionSlots.Num());
		return;
	}
	PotionSlots[SlotIndex].PotionID = NAME_None;
	OnPotionUsed.Broadcast(SlotIndex);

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
				AS->SetHealth(FMath::Clamp(AS->GetHealth() + Row->Value, 0.f, AS->GetMaxHealth()));
				bEffectApplied = true;
			}
			break;
		}

		case ECNF_PotionEffectType::Energy:
		{
			UCNF_AttributeSet* AS = GetOwnerAttributeSet();
			if (AS)
			{
				AS->SetMana(FMath::Clamp(AS->GetMana() + Row->Value, 0.f, AS->GetMaxMana()));
				bEffectApplied = true;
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
			}
			break;
		}

		case ECNF_PotionEffectType::DebuffWeak:
		{
			AActor* ActualTarget = TargetActor;
			if (!ActualTarget && GetWorld())
			{
				if (ACNF_BattleManager* BM = Cast<ACNF_BattleManager>(UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_BattleManager::StaticClass())))
				{
					ActualTarget = BM->GetDefaultEnemyTarget();
				}
			}

			if (ACNF_CharacterBase* TargetChar = Cast<ACNF_CharacterBase>(ActualTarget))
			{
				if (!TargetChar->IsAlive())
				{
					return false;
				}
			}

			UCNF_AttributeSet* AS = GetTargetAttributeSet(ActualTarget);
			if (AS && AS->GetHealth() > 0.0f)
			{
				AS->SetWeak(AS->GetWeak() + Row->Value);
				bEffectApplied = true;
			}
			break;
		}

		case ECNF_PotionEffectType::Poison:
		{
			AActor* ActualTarget = TargetActor;
			if (!ActualTarget && GetWorld())
			{
				if (ACNF_BattleManager* BM = Cast<ACNF_BattleManager>(UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_BattleManager::StaticClass())))
				{
					ActualTarget = BM->GetDefaultEnemyTarget();
				}
			}

			if (ACNF_CharacterBase* TargetChar = Cast<ACNF_CharacterBase>(ActualTarget))
			{
				if (!TargetChar->IsAlive())
				{
					return false;
				}
			}

			UCNF_AttributeSet* AS = GetTargetAttributeSet(ActualTarget);
			if (AS && AS->GetHealth() > 0.0f)
			{
				AS->SetPoison(AS->GetPoison() + Row->Value);
				bEffectApplied = true;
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
				if (ACNF_BattleManager* BM = Cast<ACNF_BattleManager>(UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_BattleManager::StaticClass())))
				{
					ActualTarget = BM->GetDefaultEnemyTarget();
				}
			}

			if (ACNF_CharacterBase* TargetChar = Cast<ACNF_CharacterBase>(ActualTarget))
			{
				if (!TargetChar->IsAlive())
				{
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
				AS->SetHealth(FMath::Max(0.f, AS->GetHealth() - DamageToHealth));
				bEffectApplied = true;
			}
			break;
		}
	}

	if (bEffectApplied)
	{
		// 효과 적용 성공 시에만 슬롯 소모 및 UI 갱신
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


bool UCNF_PotionComponent::IsSlotEmpty(int32 SlotIndex) const
{
	return !PotionSlots.IsValidIndex(SlotIndex) || PotionSlots[SlotIndex].PotionID.IsNone();
}
