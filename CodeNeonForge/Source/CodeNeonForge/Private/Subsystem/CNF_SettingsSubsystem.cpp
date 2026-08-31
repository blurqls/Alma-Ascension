// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_SettingsSubsystem.h"
#include "Core/CNF_GameInstance.h"
#include "Component/CNF_DeckComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "UObject/UObjectIterator.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundClass.h"
#include "CodeNeonForge.h"

void UCNF_SettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 초기화 시 기존 GameUserSettings 설정 복원
	if (GEngine && GEngine->GetGameUserSettings())
	{
		UGameUserSettings* UserSettings = GEngine->GetGameUserSettings();
		UserSettings->LoadSettings();
	}

	ApplyAudioSettings();
	ApplyFastModeSettings();
}

void UCNF_SettingsSubsystem::SetMasterVolume(float Volume)
{
	MasterVolume = FMath::Clamp(Volume, 0.0f, 1.0f);
	ApplyAudioSettings();
}

void UCNF_SettingsSubsystem::SetBGMVolume(float Volume)
{
	BGMVolume = FMath::Clamp(Volume, 0.0f, 1.0f);
	ApplyAudioSettings();
}

void UCNF_SettingsSubsystem::SetSFXVolume(float Volume)
{
	SFXVolume = FMath::Clamp(Volume, 0.0f, 1.0f);
	ApplyAudioSettings();
}

void UCNF_SettingsSubsystem::SetFastModeEnabled(bool bEnabled)
{
	bFastModeEnabled = bEnabled;
	ApplyFastModeSettings();
}

void UCNF_SettingsSubsystem::SetAICorrectionModeEnabled(bool bEnabled)
{
	bAICorrectionModeEnabled = bEnabled;

	if (UWorld* World = GetWorld())
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
		{
			GI->bEnableAICorrectionMode = bEnabled;
		}

		// ⭐️ 플레이 도중 옵션을 켰을 때 손패(Hand)에 있는 카드 일러스트가 실시간 즉시 갱신되도록 라이브 UI 트리거!
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
		{
			if (APawn* Pawn = PC->GetPawn())
			{
				if (UCNF_DeckComponent* DeckComp = Pawn->FindComponentByClass<UCNF_DeckComponent>())
				{
					DeckComp->OnCardDrawn.Broadcast(NAME_None);
				}
			}
		}
	}
}

void UCNF_SettingsSubsystem::SetScreenResolution(int32 Width, int32 Height)
{
	if (GEngine && GEngine->GetGameUserSettings())
	{
		UGameUserSettings* UserSettings = GEngine->GetGameUserSettings();
		UserSettings->SetScreenResolution(FIntPoint(Width, Height));
	}
}

void UCNF_SettingsSubsystem::SetWindowMode(EWindowMode::Type Mode)
{
	if (GEngine && GEngine->GetGameUserSettings())
	{
		UGameUserSettings* UserSettings = GEngine->GetGameUserSettings();
		UserSettings->SetFullscreenMode(Mode);
	}
}

void UCNF_SettingsSubsystem::ApplyAndSaveSettings()
{
	if (GEngine && GEngine->GetGameUserSettings())
	{
		UGameUserSettings* UserSettings = GEngine->GetGameUserSettings();
		UserSettings->ApplySettings(false);
		UserSettings->SaveSettings();
	}
}

void UCNF_SettingsSubsystem::ApplyAudioSettings()
{
	// 1. 🔊 GEngine 전역 오디오 디바이스 마스터 음량 (SetTransientMasterVolume) -> 100% 전역 음량 즉시 조절!
	if (GEngine)
	{
		FAudioDeviceHandle AudioDevice = GEngine->GetMainAudioDevice();
		if (AudioDevice.IsValid())
		{
			AudioDevice->SetTransientPrimaryVolume(MasterVolume);
		}
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float EffectiveBGM = GetEffectiveBGMVolume();
	const float EffectiveSFX = GetEffectiveSFXVolume();

	// 2. 🎶 월드에 현재 재생 중인 오디오 컴포넌트 실시간 음량 멀티플라이어 조절 (Master * BGM / Master * SFX)
	for (TObjectIterator<UAudioComponent> It; It; ++It)
	{
		if (UAudioComponent* AudioComp = *It)
		{
			if (AudioComp->GetWorld() == World && AudioComp->IsPlaying())
			{
				const FString SoundName = AudioComp->Sound ? AudioComp->Sound->GetName().ToLower() : TEXT("");
				if (SoundName.Contains(TEXT("bgm")) || SoundName.Contains(TEXT("music")) || SoundName.Contains(TEXT("theme")))
				{
					AudioComp->SetVolumeMultiplier(EffectiveBGM);
				}
				else
				{
					AudioComp->SetVolumeMultiplier(EffectiveSFX);
				}
			}
		}
	}

	// 3. SoundMix / SoundClass 에셋 로드 시 Overrides 적용
	USoundMix* SoundMix = Cast<USoundMix>(StaticLoadObject(USoundMix::StaticClass(), nullptr, TEXT("/Game/Audio/SM_Master.SM_Master")));
	if (!SoundMix)
	{
		SoundMix = Cast<USoundMix>(StaticLoadObject(USoundMix::StaticClass(), nullptr, TEXT("/Game/Sound/SM_Master.SM_Master")));
	}

	USoundClass* SC_Master = Cast<USoundClass>(StaticLoadObject(USoundClass::StaticClass(), nullptr, TEXT("/Game/Audio/SC_Master.SC_Master")));
	USoundClass* SC_BGM    = Cast<USoundClass>(StaticLoadObject(USoundClass::StaticClass(), nullptr, TEXT("/Game/Audio/SC_BGM.SC_BGM")));
	USoundClass* SC_SFX    = Cast<USoundClass>(StaticLoadObject(USoundClass::StaticClass(), nullptr, TEXT("/Game/Audio/SC_SFX.SC_SFX")));

	if (SoundMix)
	{
		if (SC_Master) UGameplayStatics::SetSoundMixClassOverride(World, SoundMix, SC_Master, MasterVolume, 1.0f, 0.05f, true);
		if (SC_BGM)    UGameplayStatics::SetSoundMixClassOverride(World, SoundMix, SC_BGM, EffectiveBGM, 1.0f, 0.05f, true);
		if (SC_SFX)    UGameplayStatics::SetSoundMixClassOverride(World, SoundMix, SC_SFX, EffectiveSFX, 1.0f, 0.05f, true);
		UGameplayStatics::PushSoundMixModifier(World, SoundMix);
	}

	UE_LOG(LogCNF, Log, TEXT("[SettingsSubsystem] 사운드 음량 적용 완료: Master=%.2f, BGM=%.2f, SFX=%.2f"),
		MasterVolume, BGMVolume, SFXVolume);
}

void UCNF_SettingsSubsystem::ApplyFastModeSettings()
{
	UWorld* World = GetWorld();
	if (World)
	{
		const float TimeDilation = bFastModeEnabled ? 2.0f : 1.0f;
		UGameplayStatics::SetGlobalTimeDilation(World, TimeDilation);
	}
}
