// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/CNF_DamageExecution.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Tags/CNFGameplayTags.h"
#include "GameplayTagContainer.h"
#include "CodeNeonForge.h"

// ─── Attribute Capture 구조체 ───────────

struct FCNFDamageStatCapture
{
	DECLARE_ATTRIBUTE_CAPTUREDEF(Health);
	DECLARE_ATTRIBUTE_CAPTUREDEF(Block);
	DECLARE_ATTRIBUTE_CAPTUREDEF(Strength);
	DECLARE_ATTRIBUTE_CAPTUREDEF(Vulnerable);
	DECLARE_ATTRIBUTE_CAPTUREDEF(Weak);

	FCNFDamageStatCapture()
	{
		DEFINE_ATTRIBUTE_CAPTUREDEF(UCNF_AttributeSet, Health,     Target, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UCNF_AttributeSet, Block,      Target, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UCNF_AttributeSet, Strength,   Source, true);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UCNF_AttributeSet, Vulnerable, Target, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UCNF_AttributeSet, Weak,       Source, true);
	}
};

static const FCNFDamageStatCapture& GetCapture()
{
	static FCNFDamageStatCapture Capture;
	return Capture;
}


UCNF_DamageExecution::UCNF_DamageExecution()
{
	const FCNFDamageStatCapture& C = GetCapture();
	RelevantAttributesToCapture.Add(C.HealthDef);
	RelevantAttributesToCapture.Add(C.BlockDef);
	RelevantAttributesToCapture.Add(C.StrengthDef);
	RelevantAttributesToCapture.Add(C.VulnerableDef);
	RelevantAttributesToCapture.Add(C.WeakDef);
}

void UCNF_DamageExecution::Execute_Implementation(
	const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FCNFDamageStatCapture& C = GetCapture();

	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	FAggregatorEvaluateParameters EvalParams;
	EvalParams.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvalParams.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	// BaseDamage (SetByCaller "Data.Damage")
	const float BaseDamage = Spec.GetSetByCallerMagnitude(
		CNFTags::CNFData::Data_Damage, false, 0.f);

	// ── 공격쪽 어트리뷰트 캡쳐 -- 
	float Strength = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(C.StrengthDef, EvalParams, Strength);

	float Weak = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(C.WeakDef, EvalParams, Weak);

	// ── 피격자 어트리뷰트 캡처 ────
	float Vulnerable = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(C.VulnerableDef, EvalParams, Vulnerable);

	float TargetBlock = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(C.BlockDef, EvalParams, TargetBlock);

	// 대미지 연산 수식
	// EffectivePower = max(0, BaseDamage + Strength) (음수 힘으로 인한 방어도 역증가 방어)
	// CalculatedDamage = EffectivePower × (Weak>0 ? 0.75 : 1.0) × (Vulnerable>0 ? 1.5 : 1.0)
	const float EffectivePower   = FMath::Max(0.f, BaseDamage + Strength);
	const float WeakMult         = (Weak       > 0.f) ? 0.75f : 1.0f;
	const float VulnerableMult   = (Vulnerable > 0.f) ? 1.5f  : 1.0f;
	const float CalculatedDamage = FMath::FloorToFloat(FMath::Max(0.f, EffectivePower * WeakMult * VulnerableMult));

	// FinalHealthDamage = max(0, CalculatedDamage - Block)
	const float FinalHealthDamage = FMath::Max(0.f, CalculatedDamage - TargetBlock);
	const float RemainingBlock    = FMath::Max(0.f, TargetBlock - CalculatedDamage);

	UE_LOG(LogCNF, Log, TEXT("[DamageExecution] BaseDamage=%.1f, Strength=%.1f, Weak=%.1f, Vulnerable=%.1f, TargetBlock=%.1f → CalculatedDamage=%.1f, FinalHealthDamage=%.1f, RemainingBlock=%.1f"),
		BaseDamage, Strength, Weak, Vulnerable, TargetBlock, CalculatedDamage, FinalHealthDamage, RemainingBlock);

	//출력
	// Block 을 잔여량으로 Override
	OutExecutionOutput.AddOutputModifier(
		FGameplayModifierEvaluatedData(C.BlockDef.AttributeToCapture,
			EGameplayModOp::Override, RemainingBlock));

	// Health 를 FinalHealthDamage 만큼 차감 (Additive 음수)
	OutExecutionOutput.AddOutputModifier(
		FGameplayModifierEvaluatedData(C.HealthDef.AttributeToCapture,
			EGameplayModOp::Additive, -FinalHealthDamage));
}
