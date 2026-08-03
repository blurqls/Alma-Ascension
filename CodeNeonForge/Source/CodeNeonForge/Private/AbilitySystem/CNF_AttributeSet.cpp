// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_AttributeSet.h"
#include "Net/UnrealNetwork.h"
#include "GameplayEffectExtension.h"

UCNF_AttributeSet::UCNF_AttributeSet()
{
	InitHealth(100.0f);
	InitMaxHealth(100.0f);
	InitMana(5.0f);
	InitMaxMana(5.0f);
	InitSpeed(300.0f);
	InitCombatReadiness(0.0f);
	InitBurstGauge(0.0f);
}

void UCNF_AttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Mana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, MaxMana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Speed, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, CombatReadiness, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, BurstGauge, COND_None, REPNOTIFY_Always);
}

void UCNF_AttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	else if (Attribute == GetMaxHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 1.0f, 9999.0f);
	}
	else if (Attribute == GetManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxMana());
	}
	else if (Attribute == GetMaxManaAttribute())
	{
		NewValue = 5.0f;
	}
	else if (Attribute == GetSpeedAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 1.0f, 500.0f);
	}
	else if (Attribute == GetCombatReadinessAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, 100.0f);
	}
	else if (Attribute == GetBurstGaugeAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, 100.0f);
	}
}

void UCNF_AttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));

		if (GetHealth() <= 0.0f)
		{
			AActor* TargetActor = nullptr;
			if (Data.Target.AbilityActorInfo.IsValid() && Data.Target.AbilityActorInfo->AvatarActor.IsValid())
			{
				TargetActor = Data.Target.AbilityActorInfo->AvatarActor.Get();
			}
			OnOutOfHealth.Broadcast(TargetActor);
		}
	}
	else if (Data.EvaluatedData.Attribute == GetBurstGaugeAttribute())
	{
		SetBurstGauge(FMath::Clamp(GetBurstGauge(), 0.0f, 100.0f));
	}
}

void UCNF_AttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, Health, OldHealth);
}

void UCNF_AttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, MaxHealth, OldMaxHealth);
}

void UCNF_AttributeSet::OnRep_Mana(const FGameplayAttributeData& OldMana)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, Mana, OldMana);
}

void UCNF_AttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, MaxMana, OldMaxMana);
}

void UCNF_AttributeSet::OnRep_Speed(const FGameplayAttributeData& OldSpeed)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, Speed, OldSpeed);
}

void UCNF_AttributeSet::OnRep_CombatReadiness(const FGameplayAttributeData& OldCombatReadiness)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, CombatReadiness, OldCombatReadiness);
}

void UCNF_AttributeSet::OnRep_BurstGauge(const FGameplayAttributeData& OldBurstGauge)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, BurstGauge, OldBurstGauge);
}

