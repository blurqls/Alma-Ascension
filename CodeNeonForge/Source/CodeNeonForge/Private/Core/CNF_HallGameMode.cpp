// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_HallGameMode.h"
#include "UI/Hall/CNF_HallHUD.h"
#include "Character/CNF_HallCharacter.h"
#include "Character/CNF_HallPlayerController.h"
#include "Subsystem/CNF_SettingsSubsystem.h"

ACNF_HallGameMode::ACNF_HallGameMode()
{
	// Hall 레벨(스테이징 허브)에서는 CNF_HallHUD(및 그 위젯)를 사용
	HUDClass = ACNF_HallHUD::StaticClass();

	// Hall 레벨 전용 캐릭터/컨트롤러 (WASD 이동, Space 점프)
	DefaultPawnClass = ACNF_HallCharacter::StaticClass();
	PlayerControllerClass = ACNF_HallPlayerController::StaticClass();
}

void ACNF_HallGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UCNF_SettingsSubsystem* SettingsSub = GI->GetSubsystem<UCNF_SettingsSubsystem>())
		{
			SettingsSub->ApplyFastModeSettings();
			SettingsSub->ApplyAudioSettings();
		}
	}
}
