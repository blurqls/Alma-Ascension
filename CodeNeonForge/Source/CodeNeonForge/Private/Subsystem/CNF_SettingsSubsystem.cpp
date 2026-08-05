// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_SettingsSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"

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
	// Audio Mixer / SoundMix Class Override 연동 로직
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
