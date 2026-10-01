// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_AttributeSet.h"
#include "Net/UnrealNetwork.h"
#include "GameplayEffectExtension.h"
#include "CodeNeonForge.h"

UCNF_AttributeSet::UCNF_AttributeSet()
{
	InitHealth(80.0f);
	InitMaxHealth(80.0f);
	InitMana(3.0f);
	InitMaxMana(3.0f);
	InitBlock(0.0f);
	InitStrength(0.0f);
	InitDexterity(0.0f);
	InitVulnerable(0.0f);
	InitWeak(0.0f);
	InitShock(0.0f);
	InitStunned(0.0f);
	InitPoison(0.0f);
}

void UCNF_AttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Health,     COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, MaxHealth,  COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Mana,       COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, MaxMana,    COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Block,      COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Strength,   COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Dexterity,  COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Vulnerable, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Weak,       COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Shock,      COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Stunned,    COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCNF_AttributeSet, Poison,     COND_None, REPNOTIFY_Always);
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
		NewValue = FMath::Max(1.0f, NewValue);
	}
	else if (Attribute == GetManaAttribute())
	{
		// ⚡️ 현재 마나가 MaxMana를 초과(예: 5/3 마나, 기적, 연소 등)할 수 있도록 상한선 클램핑 해제!
		NewValue = FMath::Max(0.0f, NewValue);
	}
	else if (Attribute == GetMaxManaAttribute())
	{
		NewValue = FMath::Max(1.0f, NewValue);
	}
	else if (Attribute == GetBlockAttribute()      ||
	         Attribute == GetVulnerableAttribute() ||
	         Attribute == GetWeakAttribute()       ||
	         Attribute == GetShockAttribute()      ||
	         Attribute == GetStunnedAttribute()    ||
	         Attribute == GetPoisonAttribute())
	{
		NewValue = FMath::Max(0.0f, NewValue);
	}
}

void UCNF_AttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		if (OldValue > 0.0f && NewValue <= 0.0f)
		{
			AActor* TargetActor = GetOwningAbilitySystemComponent() ? GetOwningAbilitySystemComponent()->GetAvatarActor() : nullptr;
			// 🛡️ 멀티플레이어 환경에서 클라이언트 로컬 복제 시 premature 사망 실행 방어: 서버 권능(Authority) 소유자만 브로드캐스트
			if (TargetActor && TargetActor->HasAuthority())
			{
				OnOutOfHealth.Broadcast(TargetActor);
			}
		}
	}
	else if (Attribute == GetShockAttribute())
	{
		AActor* TargetActor = GetOwningAbilitySystemComponent() ? GetOwningAbilitySystemComponent()->GetAvatarActor() : nullptr;
		if (TargetActor && TargetActor->HasAuthority() && NewValue >= 4.0f)
		{
			const int32 StunGain = FMath::FloorToInt(NewValue / 4.0f);
			const float RemainingShock = FMath::Fmod(NewValue, 4.0f);
			SetShock(RemainingShock);
			SetStunned(FMath::Max(0.0f, GetStunned()) + static_cast<float>(StunGain));
			UE_LOG(LogCNF, Warning, TEXT("[AttributeSet] 감전 %d스택 소모! 행동불가(Stun) +%d 부여! (남은 감전 스택: %.0f)"), StunGain * 4, StunGain, RemainingShock);
		}
	}
}

void UCNF_AttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
	}
	else if (Data.EvaluatedData.Attribute == GetBlockAttribute())
	{
		// ⭐️ 방어도 음수 언더플로우 방지 불변식 보장
		SetBlock(FMath::Max(0.0f, GetBlock()));
	}
	else if (Data.EvaluatedData.Attribute == GetManaAttribute())
	{
		// ⚡️ 마나 음수 언더플로우 방지 불변식 보장
		SetMana(FMath::Max(0.0f, GetMana()));
	}
	else if (Data.EvaluatedData.Attribute == GetWeakAttribute())
	{
		SetWeak(FMath::Max(0.0f, GetWeak()));
	}
	else if (Data.EvaluatedData.Attribute == GetVulnerableAttribute())
	{
		SetVulnerable(FMath::Max(0.0f, GetVulnerable()));
	}
	else if (Data.EvaluatedData.Attribute == GetStunnedAttribute())
	{
		SetStunned(FMath::Max(0.0f, GetStunned()));
	}
	else if (Data.EvaluatedData.Attribute == GetPoisonAttribute())
	{
		SetPoison(FMath::Max(0.0f, GetPoison()));
	}
	else if (Data.EvaluatedData.Attribute == GetShockAttribute())
	{
		SetShock(FMath::Max(0.0f, GetShock()));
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

void UCNF_AttributeSet::OnRep_Block(const FGameplayAttributeData& OldBlock)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, Block, OldBlock);
}

void UCNF_AttributeSet::OnRep_Strength(const FGameplayAttributeData& OldStrength)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, Strength, OldStrength);
}

void UCNF_AttributeSet::OnRep_Dexterity(const FGameplayAttributeData& OldDexterity)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, Dexterity, OldDexterity);
}

void UCNF_AttributeSet::OnRep_Vulnerable(const FGameplayAttributeData& OldVulnerable)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, Vulnerable, OldVulnerable);
}

void UCNF_AttributeSet::OnRep_Weak(const FGameplayAttributeData& OldWeak)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, Weak, OldWeak);
}

void UCNF_AttributeSet::OnRep_Shock(const FGameplayAttributeData& OldShock)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, Shock, OldShock);
}

void UCNF_AttributeSet::OnRep_Stunned(const FGameplayAttributeData& OldStunned)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, Stunned, OldStunned);
}

void UCNF_AttributeSet::OnRep_Poison(const FGameplayAttributeData& OldPoison)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UCNF_AttributeSet, Poison, OldPoison);
}

float UCNF_AttributeSet::CalculatePreviewDamage(float BaseDamage, const UAbilitySystemComponent* ASC)
{
	if (BaseDamage <= 0.f || !ASC)
	{
		return FMath::Max(0.f, BaseDamage);
	}
	const float Strength = ASC->GetNumericAttribute(GetStrengthAttribute());
	const float Weak = ASC->GetNumericAttribute(GetWeakAttribute());
	const float WeakMult = (Weak > 0.f) ? 0.75f : 1.0f;
	return FMath::FloorToFloat(FMath::Max(0.f, (BaseDamage + Strength) * WeakMult));
}

float UCNF_AttributeSet::CalculatePreviewBlock(float BaseBlock, const UAbilitySystemComponent* ASC)
{
	if (BaseBlock <= 0.f || !ASC)
	{
		return FMath::Max(0.f, BaseBlock);
	}
	const float Dexterity = ASC->GetNumericAttribute(GetDexterityAttribute());
	return FMath::Max(0.f, BaseBlock + Dexterity);
}
