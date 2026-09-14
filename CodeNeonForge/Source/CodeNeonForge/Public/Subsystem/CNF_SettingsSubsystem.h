// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFramework/GameUserSettings.h"
#include "CNF_SettingsSubsystem.generated.h"

class USoundMix;
class USoundClass;

/**
 * CodeNeonForge 통합 환경설정 서브시스템.
 * 사운드 볼륨(Master/BGM/SFX), FastMode 2배속, 해상도 및 화면 모드 설정을 단일 서브시스템으로 관리하며
 * GameUserSettings.ini 파일에 영구 기록합니다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_SettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// ─── 사운드 설정 ─────────────────────────────────────────────────────────────

	UPROPERTY(BlueprintReadOnly, Category = "Settings|Audio")
	float MasterVolume = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Settings|Audio")
	float BGMVolume = 0.8f;

	UPROPERTY(BlueprintReadOnly, Category = "Settings|Audio")
	float SFXVolume = 1.0f;

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetMasterVolume(float Volume);

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetBGMVolume(float Volume);

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetSFXVolume(float Volume);

	/* 🎵 마스터 볼륨과 합성된 최종 실효 BGM 볼륨 (MasterVolume * BGMVolume) */
	UFUNCTION(BlueprintPure, Category = "Settings|Audio")
	float GetEffectiveBGMVolume() const { return FMath::Clamp(MasterVolume * BGMVolume, 0.0f, 1.0f); }

	/* 🔊 마스터 볼륨과 합성된 최종 실효 SFX 볼륨 (MasterVolume * SFXVolume) */
	UFUNCTION(BlueprintPure, Category = "Settings|Audio")
	float GetEffectiveSFXVolume() const { return FMath::Clamp(MasterVolume * SFXVolume, 0.0f, 1.0f); }

	// ─── 연출 & 게임플레이 설정 ───────────────────────────────────────────────────

	/* FastMode 2배속 전투 연출 활성화 여부. true 시 SetGlobalTimeDilation(2.0f) 적용. */
	UPROPERTY(BlueprintReadOnly, Category = "Settings|Gameplay")
	bool bFastModeEnabled = false;

	UFUNCTION(BlueprintCallable, Category = "Settings|Gameplay")
	void SetFastModeEnabled(bool bEnabled);

	/* 🤖 AI 보정모드 옵션 활성화 여부 토글 (true 시 카드 데이터의 AI 보정 일러스트 교체 표시) */
	UPROPERTY(BlueprintReadOnly, Category = "Settings|Gameplay")
	bool bAICorrectionModeEnabled = false;

	UFUNCTION(BlueprintCallable, Category = "Settings|Gameplay")
	void SetAICorrectionModeEnabled(bool bEnabled);

	// ─── 디스플레이 & 해상도 설정 ─────────────────────────────────────────────────

	UFUNCTION(BlueprintCallable, Category = "Settings|Display")
	void SetScreenResolution(int32 Width, int32 Height);

	UFUNCTION(BlueprintCallable, Category = "Settings|Display")
	void SetWindowMode(EWindowMode::Type Mode);

	// ─── 설정 영구 저장 ─────────────────────────────────────────────────────────

	/* 변경된 모든 옵션 세팅을 GameUserSettings.ini 에 영구 파일 저장. */
	UFUNCTION(BlueprintCallable, Category = "Settings")
	void ApplyAndSaveSettings();

public:
	void ApplyAudioSettings();
	void ApplyFastModeSettings();

private:
	UPROPERTY()
	TObjectPtr<USoundMix> CachedSoundMix = nullptr;

	UPROPERTY()
	TObjectPtr<USoundClass> CachedSC_Master = nullptr;

	UPROPERTY()
	TObjectPtr<USoundClass> CachedSC_BGM = nullptr;

	UPROPERTY()
	TObjectPtr<USoundClass> CachedSC_SFX = nullptr;
};

