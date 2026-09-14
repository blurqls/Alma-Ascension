// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/Anim/CNF_AnimNotify_AttackImpact.h"
#include "Character/CNF_CharacterBase.h"
#include "PaperZDAnimInstance.h"

UCNF_AnimNotify_AttackImpact::UCNF_AnimNotify_AttackImpact(const FObjectInitializer& ObjectInitializer)
	: Super()
{
}

void UCNF_AnimNotify_AttackImpact::OnReceiveNotify_Implementation(UPaperZDAnimInstance* OwningInstance) const
{
	if (OwningInstance)
	{
		if (ACNF_CharacterBase* Character = Cast<ACNF_CharacterBase>(OwningInstance->GetOwningActor()))
		{
			Character->NotifyAttackImpact();
		}
	}
}
