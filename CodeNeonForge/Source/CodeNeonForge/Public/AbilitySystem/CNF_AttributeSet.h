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
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	// ─── 생명력 어트리뷰트 ──────────────────────────────────────────────────────

	/* 현재 체력. 0 도달 시 OnOutOfHealth 발송. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Attributes")
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Health)

	/* 최대 체력. 유물/이벤트로 확장 가능. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "Attributes")
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, MaxHealth)

	// ─── 에너지 어트리뷰트 ──────────────────────────────────────────────────────

	/* 현재 에너지(마나). 카드 시전 시 소모. 매 플레이어 턴 시작 시 MaxMana 로 완충. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Mana, Category = "Attributes")
	FGameplayAttributeData Mana;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Mana)

	/* 최대 에너지. 기본 3, 유물로 최대 5까지 확장 가능. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMana, Category = "Attributes")
	FGameplayAttributeData MaxMana;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, MaxMana)

	// ─── 전투 상태 어트리뷰트 ───────────────────────────────────────────────────

	/* 방어도. 수신 대미지를 우선 흡수; 초과분만 체력 감소. 플레이어 턴 시작 시 0 리셋. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Block, Category = "Attributes")
	FGameplayAttributeData Block;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Block)

	/* 힘. 공격 카드 피해량에 +Strength 가산. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Strength, Category = "Attributes")
	FGameplayAttributeData Strength;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Strength)

	/* 민첩. 방어 카드 방어도 획득 시 +Dexterity 가산. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Dexterity, Category = "Attributes")
	FGameplayAttributeData Dexterity;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Dexterity)

	/* 취약 턴 수. 0 초과 시 수신 대미지 +50%(×1.5). 턴 종료 시 1 차감. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Vulnerable, Category = "Attributes")
	FGameplayAttributeData Vulnerable;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Vulnerable)

	/* 약화 턴 수. 0 초과 시 공격 대미지 -25%(×0.75). 턴 종료 시 1 차감. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Weak, Category = "Attributes")
	FGameplayAttributeData Weak;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Weak)

	/* 감전 스택. 4스택 도달 시 다음 턴 확정 행동불가(Stun) 부여 및 스택 1 차감. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Shock, Category = "Attributes")
	FGameplayAttributeData Shock;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Shock)

	/* 행동불가(스턴) 턴 수. 0 초과 시 해당 턴 행동 불가. 턴 종료 시 1 차감. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Stunned, Category = "Attributes")
	FGameplayAttributeData Stunned;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Stunned)

	/* 중독/독소 스택. 매 턴 틱 대미지를 입히고 1스택 감소. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Poison, Category = "Attributes")
	FGameplayAttributeData Poison;
	ATTRIBUTE_ACCESSORS(UCNF_AttributeSet, Poison)

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnOutOfHealth OnOutOfHealth;

	// ─── UI 미리보기용 계산 ─────────────────────────────────────────────────────
	// 카드 텍스트({argv}) 등에서 "지금 시전하면 실제로 얼마나 들어가는지" 보여주기 위한 용도.

	/* BaseDamage + 현재 Strength. ASC가 없으면 BaseDamage 그대로 반환. */
	UFUNCTION(BlueprintCallable, Category = "Attributes|Preview")
	static float CalculatePreviewDamage(float BaseDamage, const UAbilitySystemComponent* ASC);

	/* BaseBlock + 현재 Dexterity. ASC가 없으면 BaseBlock 그대로 반환. */
	UFUNCTION(BlueprintCallable, Category = "Attributes|Preview")
	static float CalculatePreviewBlock(float BaseBlock, const UAbilitySystemComponent* ASC);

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
	void OnRep_Block(const FGameplayAttributeData& OldBlock);
	UFUNCTION()
	void OnRep_Strength(const FGameplayAttributeData& OldStrength);
	UFUNCTION()
	void OnRep_Dexterity(const FGameplayAttributeData& OldDexterity);
	UFUNCTION()
	void OnRep_Vulnerable(const FGameplayAttributeData& OldVulnerable);
	UFUNCTION()
	void OnRep_Weak(const FGameplayAttributeData& OldWeak);
	UFUNCTION()
	void OnRep_Shock(const FGameplayAttributeData& OldShock);
	UFUNCTION()
	void OnRep_Stunned(const FGameplayAttributeData& OldStunned);
	UFUNCTION()
	void OnRep_Poison(const FGameplayAttributeData& OldPoison);
};
