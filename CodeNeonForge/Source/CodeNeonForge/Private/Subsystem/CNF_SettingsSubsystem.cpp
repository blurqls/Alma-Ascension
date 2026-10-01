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

static const TCHAR* GCNF_AudioSection = TEXT("AudioSettings");
static const TCHAR* GCNF_GameplaySection = TEXT("GameplaySettings");

void UCNF_SettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 초기화 시 기존 GameUserSettings 설정 복원
	if (GEngine && GEngine->GetGameUserSettings())
	{
		UGameUserSettings* UserSettings = GEngine->GetGameUserSettings();
		UserSettings->LoadSettings();
	}

	// 🛡️ GameUserSettings.ini 에서 오디오 및 게임플레이 설정 복원
	if (GConfig)
	{
		GConfig->GetFloat(GCNF_AudioSection, TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
		GConfig->GetFloat(GCNF_AudioSection, TEXT("BGMVolume"), BGMVolume, GGameUserSettingsIni);
		GConfig->GetFloat(GCNF_AudioSection, TEXT("SFXVolume"), SFXVolume, GGameUserSettingsIni);
		GConfig->GetBool(GCNF_GameplaySection, TEXT("FastMode"), bFastModeEnabled, GGameUserSettingsIni);
		GConfig->GetBool(GCNF_GameplaySection, TEXT("AICorrectionMode"), bAICorrectionModeEnabled, GGameUserSettingsIni);
	}

	// 🛡️ [BUG-09] 월드 전이(새 층/새 레벨 로드) 시 FastMode 2배속 및 오디오 세팅 자동 재적용
	FWorldDelegates::OnPostWorldInitialization.AddWeakLambda(this, [this](UWorld* World, const UWorld::InitializationValues)
	{
		if (World && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::PIE))
		{
			ApplyFastModeSettings();
			ApplyAudioSettings();
		}
	});

	// 🛡️ 게임인스턴스 AI 보정 모드 동기화
	if (UWorld* World = GetWorld())
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
		{
			GI->bEnableAICorrectionMode = bAICorrectionModeEnabled;
		}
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
	const int32 ClampedWidth = FMath::Max(Width, 800);
	const int32 ClampedHeight = FMath::Max(Height, 600);
	if (GEngine && GEngine->GetGameUserSettings())
	{
		UGameUserSettings* UserSettings = GEngine->GetGameUserSettings();
		UserSettings->SetScreenResolution(FIntPoint(ClampedWidth, ClampedHeight));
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

	// 🛡️ GameUserSettings.ini 파일에 영구 기록 및 플러시
	if (GConfig)
	{
		GConfig->SetFloat(GCNF_AudioSection, TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
		GConfig->SetFloat(GCNF_AudioSection, TEXT("BGMVolume"), BGMVolume, GGameUserSettingsIni);
		GConfig->SetFloat(GCNF_AudioSection, TEXT("SFXVolume"), SFXVolume, GGameUserSettingsIni);
		GConfig->SetBool(GCNF_GameplaySection, TEXT("FastMode"), bFastModeEnabled, GGameUserSettingsIni);
		GConfig->SetBool(GCNF_GameplaySection, TEXT("AICorrectionMode"), bAICorrectionModeEnabled, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	UE_LOG(LogCNF, Log, TEXT("[SettingsSubsystem] 모든 환경설정(오디오, 그래픽, 게임플레이) ini 파일 저장 완료"));
}

void UCNF_SettingsSubsystem::ApplyAudioSettings()
{
	// 1. 🔊 GEngine 전역 오디오 디바이스 마스터 음량 (SetTransientPrimaryVolume) -> 100% 전역 음량 즉시 조절!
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

	const float NormalizedBGM = BGMVolume;
	const float NormalizedSFX = SFXVolume;

	// 3. SoundMix / SoundClass 에셋 로드 (멤버 캐싱하여 슬라이더 드래그 시 히치 방지)
	if (!CachedSoundMix)
	{
		CachedSoundMix = Cast<USoundMix>(StaticLoadObject(USoundMix::StaticClass(), nullptr, TEXT("/Game/Audio/SM_Master.SM_Master")));
		if (!CachedSoundMix)
		{
			CachedSoundMix = Cast<USoundMix>(StaticLoadObject(USoundMix::StaticClass(), nullptr, TEXT("/Game/Sound/SM_Master.SM_Master")));
		}
	}

	if (!CachedSC_Master)
	{
		CachedSC_Master = Cast<USoundClass>(StaticLoadObject(USoundClass::StaticClass(), nullptr, TEXT("/Game/Audio/SC_Master.SC_Master")));
	}
	if (!CachedSC_BGM)
	{
		CachedSC_BGM = Cast<USoundClass>(StaticLoadObject(USoundClass::StaticClass(), nullptr, TEXT("/Game/Audio/SC_BGM.SC_BGM")));
	}
	if (!CachedSC_SFX)
	{
		CachedSC_SFX = Cast<USoundClass>(StaticLoadObject(USoundClass::StaticClass(), nullptr, TEXT("/Game/Audio/SC_SFX.SC_SFX")));
	}

	if (CachedSoundMix)
	{
		if (CachedSC_Master) UGameplayStatics::SetSoundMixClassOverride(World, CachedSoundMix, CachedSC_Master, MasterVolume, 1.0f, 0.05f, true);
		if (CachedSC_BGM)    UGameplayStatics::SetSoundMixClassOverride(World, CachedSoundMix, CachedSC_BGM, NormalizedBGM, 1.0f, 0.05f, true);
		if (CachedSC_SFX)    UGameplayStatics::SetSoundMixClassOverride(World, CachedSoundMix, CachedSC_SFX, NormalizedSFX, 1.0f, 0.05f, true);
		UGameplayStatics::PushSoundMixModifier(World, CachedSoundMix);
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
