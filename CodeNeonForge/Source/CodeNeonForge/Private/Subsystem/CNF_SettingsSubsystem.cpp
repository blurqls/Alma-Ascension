// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_SettingsSubsystem.h"
#include "Core/CNF_GameInstance.h"
#include "Component/CNF_DeckComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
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
