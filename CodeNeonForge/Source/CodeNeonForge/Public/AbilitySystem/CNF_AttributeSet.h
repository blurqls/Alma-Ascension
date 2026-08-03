// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "CNF_AttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOutOfHealth, AActor*, DeadActor);

UCLASS()
class CODENEONFORGE_API UCNF_AttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UCNF_AttributeSet();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Attributes")
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Health)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "Attributes")
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, MaxHealth)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Mana, Category = "Attributes")
	FGameplayAttributeData Mana;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Mana)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMana, Category = "Attributes")
	FGameplayAttributeData MaxMana;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, MaxMana)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Speed, Category = "Attributes")
	FGameplayAttributeData Speed;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Speed)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_CombatReadiness, Category = "Attributes")
	FGameplayAttributeData CombatReadiness;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, CombatReadiness)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_BurstGauge, Category = "Attributes")
	FGameplayAttributeData BurstGauge;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, BurstGauge)

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnOutOfHealth OnOutOfHealth;

protected:
	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldHealth);
	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth);
	UFUNCTION()
	void OnRep_Mana(const FGameplayAttributeData& OldMana);
	UFUNCTION()
	void OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana);
	UFUNCTION()
	void OnRep_Speed(const FGameplayAttributeData& OldSpeed);
	UFUNCTION()
	void OnRep_CombatReadiness(const FGameplayAttributeData& OldCombatReadiness);
	UFUNCTION()
	void OnRep_BurstGauge(const FGameplayAttributeData& OldBurstGauge);
};
