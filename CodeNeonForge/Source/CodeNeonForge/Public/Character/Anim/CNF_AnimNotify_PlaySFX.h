// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Notifies/PaperZDAnimNotify_PlaySound.h"
#include "CNF_AnimNotify_PlaySFX.generated.h"

/* PaperZD Play Sound에 설정 메뉴 SFX 볼륨(Master × SFX)을 곱해서 재생하는 노티파이. */
UCLASS(Blueprintable, meta = (DisplayName = "CNF Play SFX"))
class CODENEONFORGE_API UCNF_AnimNotify_PlaySFX : public UPaperZDAnimNotify_PlaySound
{
	GENERATED_BODY()

public:
	void OnReceiveNotify_Implementation(UPaperZDAnimInstance* OwningInstance = nullptr) const override;
};
