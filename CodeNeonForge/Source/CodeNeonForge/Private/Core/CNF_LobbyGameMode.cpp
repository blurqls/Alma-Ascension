// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_LobbyGameMode.h"
#include "Subsystem/CNF_SteamAuthSubsystem.h"
#include "Engine/GameInstance.h"
#include "CodeNeonForge.h"

ACNF_LobbyGameMode::ACNF_LobbyGameMode()
{
}

void ACNF_LobbyGameMode::BeginPlay()
{
	Super::BeginPlay();

	StartSteamLogin();
}

void ACNF_LobbyGameMode::StartSteamLogin()
{
	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	UCNF_SteamAuthSubsystem* SteamAuth = GI->GetSubsystem<UCNF_SteamAuthSubsystem>();
	if (!SteamAuth)
	{
		UE_LOG(LogCNF, Warning, TEXT("[LobbyGameMode] SteamAuthSubsystem 을 찾지 못해 로그인을 건너뜁니다."));
		return;
	}

	SteamAuth->OnLoginComplete.RemoveDynamic(this, &ACNF_LobbyGameMode::HandleSteamLoginComplete);
	SteamAuth->OnLoginComplete.AddDynamic(this, &ACNF_LobbyGameMode::HandleSteamLoginComplete);

	UE_LOG(LogCNF, Log, TEXT("[LobbyGameMode] Steam 로그인 시작 (Steam 사용 가능=%s)"),
		SteamAuth->IsSteamAvailable() ? TEXT("Yes") : TEXT("No"));

	SteamAuth->Login();
}

void ACNF_LobbyGameMode::HandleSteamLoginComplete(bool bSuccess, const FString& DisplayName, const FString& ErrorMessage)
{
	if (bSuccess)
	{
		UE_LOG(LogCNF, Log, TEXT("[LobbyGameMode] Steam 로그인 성공: %s"), *DisplayName);
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[LobbyGameMode] Steam 로그인 실패: %s"), *ErrorMessage);
	}
}
