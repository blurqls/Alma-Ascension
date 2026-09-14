// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/Anim/CNF_PaperZDAnimInstance.h"
#include "AnimSequences/PaperZDAnimSequence.h"
#include "CNFLogCategories.h"

namespace
{
	constexpr const TCHAR* HitSlotName = TEXT("HitSlot");
}

bool UCNF_PaperZDAnimInstance::PlayAttack(float& OutDuration)
{
	OutDuration = 0.6f;

	if (!AttackSequence)
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CNF_PaperZDAnimInstance] %s: AttackSequence가 설정되지 않음"),
			GetOwningActor() ? *GetOwningActor()->GetName() : TEXT("Unknown"));
		return false;
	}

	if (!PlayAnimationOverride(AttackSequence))
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CNF_PaperZDAnimInstance] %s: PlayAnimationOverride 실패 (DefaultSlot)"),
			GetOwningActor() ? *GetOwningActor()->GetName() : TEXT("Unknown"));
		return false;
	}

	OutDuration = FMath::Max(0.6f, AttackSequence->GetTotalDuration());
	return true;
}

bool UCNF_PaperZDAnimInstance::PlayHit()
{
	if (!HitSequence)
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CNF_PaperZDAnimInstance] %s: HitSequence가 설정되지 않음"),
			GetOwningActor() ? *GetOwningActor()->GetName() : TEXT("Unknown"));
		return false;
	}

	if (!PlayAnimationOverride(HitSequence, HitSlotName))
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CNF_PaperZDAnimInstance] %s: PlayAnimationOverride 실패 (HitSlot)"),
			GetOwningActor() ? *GetOwningActor()->GetName() : TEXT("Unknown"));
		return false;
	}

	return true;
}
