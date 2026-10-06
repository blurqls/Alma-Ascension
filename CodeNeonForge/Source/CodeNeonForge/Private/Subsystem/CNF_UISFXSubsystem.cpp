// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_UISFXSubsystem.h"
#include "Subsystem/CNF_SettingsSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "CNFLogCategories.h"

void UCNF_UISFXSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	CachedUISFXData = Cast<UCNF_UISFXDataAsset>(StaticLoadObject(UCNF_UISFXDataAsset::StaticClass(), nullptr, TEXT("/Game/Data/SFX/DA_UISFX.DA_UISFX")));
	if (!CachedUISFXData)
	{
		UE_LOG(LogCNFAudio, Error, TEXT("[UISFXSubsystem] Initialize: DA_UISFX 애셋을 찾을 수 없음"));
		return;
	}

	// 재생 시점에 동기 로드 히치가 생기지 않도록 시작 시점에 전부 미리 로드해둔다.
	for (const TPair<ECNF_UISFXType, TSoftObjectPtr<USoundBase>>& Pair : CachedUISFXData->Sounds)
	{
		Pair.Value.LoadSynchronous();
	}
}

void UCNF_UISFXSubsystem::PlayUISFX(ECNF_UISFXType Type)
{
	UWorld* World = GetWorld();
	if (!World || !CachedUISFXData)
	{
		return;
	}

	const TSoftObjectPtr<USoundBase>* SoundPtr = CachedUISFXData ? CachedUISFXData->Sounds.Find(Type) : nullptr;
	USoundBase* SFX = SoundPtr ? SoundPtr->LoadSynchronous() : nullptr;
	if (!SFX)
	{
		if (Type == ECNF_UISFXType::ModalClose)
		{
			static USoundBase* FallbackCloseSFX = Cast<USoundBase>(
				StaticLoadObject(USoundBase::StaticClass(), nullptr, TEXT("/Game/Data/SFX/System/SFX_popclose_modal_bad.SFX_popclose_modal_bad")));
			SFX = FallbackCloseSFX;
		}
	}
	if (!SFX)
	{
		return;
	}

	float Volume = 1.0f;
	if (UCNF_SettingsSubsystem* Settings = GetGameInstance()->GetSubsystem<UCNF_SettingsSubsystem>())
	{
		Volume = Settings->GetEffectiveSFXVolume();
	}

	UGameplayStatics::PlaySound2D(World, SFX, Volume);
}

void UCNF_UISFXSubsystem::Play(const UObject* WorldContextObject, ECNF_UISFXType Type)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	if (UCNF_UISFXSubsystem* SFXSub = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UCNF_UISFXSubsystem>() : nullptr)
	{
		SFXSub->PlayUISFX(Type);
	}
}
