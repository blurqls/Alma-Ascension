// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "CNF_DamageExecution.generated.h"

/**
 * GE_GenericDamage 전용 실행 계산체.
 * (BaseDamage + Strength) × Weak 보정 × Vulnerable 보정 후 Block 선흡수, 잔여분만 Health 감소.
 * BaseDamage 는 SetByCaller 태그 "Data.Damage" 로 전달.
 */
UCLASS()
class CODENEONFORGE_API UCNF_DamageExecution : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	UCNF_DamageExecution();

	virtual void Execute_Implementation(
		const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
