// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Notifies/PaperZDAnimNotify.h"
#include "CNF_AnimNotify_AttackImpact.generated.h"

/* PaperZDAnimSequence 타임라인의 타격 프레임에 심는 노티파이.
   재생되면 캐릭터의 NotifyAttackImpact()를 호출해, 큐잉해둔 카드 이펙트/피격 애니메이션을 반영한다. */

UCLASS(Blueprintable, meta = (DisplayName = "CNF Attack Impact"))
class CODENEONFORGE_API UCNF_AnimNotify_AttackImpact : public UPaperZDAnimNotify
{
	GENERATED_UCLASS_BODY()

public:
	void OnReceiveNotify_Implementation(UPaperZDAnimInstance* OwningInstance = nullptr) const override;
};
