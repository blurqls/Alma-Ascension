// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/Anim/CNF_AnimNotify_PlaySFX.h"
#include "Subsystem/CNF_SettingsSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

void UCNF_AnimNotify_PlaySFX::OnReceiveNotify_Implementation(UPaperZDAnimInstance* OwningInstance) const
{
	UWorld* World = GetWorld();
	if (!Sound || !World || !SequenceRenderComponent.IsValid())
	{
		return;
	}

	float Volume = VolumeMultiplier;
	if (const UGameInstance* GI = World->GetGameInstance())
	{
		if (const UCNF_SettingsSubsystem* Settings = GI->GetSubsystem<UCNF_SettingsSubsystem>())
		{
			Volume *= Settings->GetEffectiveSFXVolume();
		}
	}

	UGameplayStatics::PlaySoundAtLocation(World, Sound, SequenceRenderComponent->GetComponentLocation(), Volume, PitchMultiplier);
}
