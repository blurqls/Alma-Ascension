// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_SteamAuthSubsystem.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemNames.h"
#include "CodeNeonForge.h"

void UCNF_SteamAuthSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (IOnlineIdentityPtr Identity = GetIdentityInterface())
	{
		LoginCompleteHandle = Identity->AddOnLoginCompleteDelegate_Handle(
			LocalUserNum,
			FOnLoginCompleteDelegate::CreateUObject(this, &UCNF_SteamAuthSubsystem::HandleLoginComplete));

		LogoutCompleteHandle = Identity->AddOnLogoutCompleteDelegate_Handle(
			LocalUserNum,
			FOnLogoutCompleteDelegate::CreateUObject(this, &UCNF_SteamAuthSubsystem::HandleLogoutComplete));

		UE_LOG(LogCNF, Log, TEXT("[SteamAuth] 초기화 완료. 온라인 서브시스템=%s"),
			IsSteamAvailable() ? TEXT("Steam") : TEXT("None/Null"));
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[SteamAuth] 온라인 서브시스템 Identity 인터페이스를 찾지 못했습니다. 로그인 비활성 상태로 동작합니다."));
	}
}

void UCNF_SteamAuthSubsystem::Deinitialize()
{
	if (IOnlineIdentityPtr Identity = GetIdentityInterface())
	{
		if (LoginCompleteHandle.IsValid())
		{
			Identity->ClearOnLoginCompleteDelegate_Handle(LocalUserNum, LoginCompleteHandle);
		}
		if (LogoutCompleteHandle.IsValid())
		{
			Identity->ClearOnLogoutCompleteDelegate_Handle(LocalUserNum, LogoutCompleteHandle);
		}
	}

	Super::Deinitialize();
}

IOnlineIdentityPtr UCNF_SteamAuthSubsystem::GetIdentityInterface() const
{
	if (IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get())
	{
		return OnlineSub->GetIdentityInterface();
	}
	return nullptr;
}

bool UCNF_SteamAuthSubsystem::IsSteamAvailable() const
{
	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	return OnlineSub != nullptr && OnlineSub->GetSubsystemName() == STEAM_SUBSYSTEM;
}

bool UCNF_SteamAuthSubsystem::IsLoggedIn() const
{
	if (IOnlineIdentityPtr Identity = GetIdentityInterface())
	{
		return Identity->GetLoginStatus(LocalUserNum) == ELoginStatus::LoggedIn;
	}
	return false;
}

void UCNF_SteamAuthSubsystem::Login()
{
	IOnlineIdentityPtr Identity = GetIdentityInterface();
	if (!Identity.IsValid())
	{
		UE_LOG(LogCNF, Warning, TEXT("[SteamAuth] Login 실패: Identity 인터페이스 없음."));
		OnLoginComplete.Broadcast(false, FString(), TEXT("온라인 서브시스템을 사용할 수 없습니다."));
		return;
	}

	if (Identity->GetLoginStatus(LocalUserNum) == ELoginStatus::LoggedIn)
	{
		CacheLoginInfo();
		UE_LOG(LogCNF, Log, TEXT("[SteamAuth] 이미 로그인됨: %s (%s)"), *CachedDisplayName, *CachedSteamId);
		OnLoginComplete.Broadcast(true, CachedDisplayName, FString());
		return;
	}

	if (!Identity->AutoLogin(LocalUserNum))
	{
		UE_LOG(LogCNF, Warning, TEXT("[SteamAuth] AutoLogin 호출 실패. Steam 클라이언트 실행 여부를 확인하세요."));
		OnLoginComplete.Broadcast(false, FString(), TEXT("Steam 로그인을 시작할 수 없습니다. Steam 실행 상태를 확인하세요."));
	}
}

void UCNF_SteamAuthSubsystem::Logout()
{
	IOnlineIdentityPtr Identity = GetIdentityInterface();
	if (!Identity.IsValid())
	{
		OnLogoutComplete.Broadcast(false);
		return;
	}

	if (!Identity->Logout(LocalUserNum))
	{
		UE_LOG(LogCNF, Warning, TEXT("[SteamAuth] Logout 호출 실패."));
		OnLogoutComplete.Broadcast(false);
	}
}

void UCNF_SteamAuthSubsystem::HandleLoginComplete(int32 InLocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error)
{
	if (InLocalUserNum != LocalUserNum)
	{
		return;
	}

	if (bWasSuccessful)
	{
		CacheLoginInfo();
		UE_LOG(LogCNF, Log, TEXT("[SteamAuth] 로그인 성공: %s (%s)"), *CachedDisplayName, *CachedSteamId);
		OnLoginComplete.Broadcast(true, CachedDisplayName, FString());
	}
	else
	{
		CachedDisplayName.Empty();
		CachedSteamId.Empty();
		UE_LOG(LogCNF, Warning, TEXT("[SteamAuth] 로그인 실패: %s"), *Error);
		OnLoginComplete.Broadcast(false, FString(), Error);
	}
}

void UCNF_SteamAuthSubsystem::HandleLogoutComplete(int32 InLocalUserNum, bool bWasSuccessful)
{
	if (InLocalUserNum != LocalUserNum)
	{
		return;
	}

	if (bWasSuccessful)
	{
		CachedDisplayName.Empty();
		CachedSteamId.Empty();
	}

	UE_LOG(LogCNF, Log, TEXT("[SteamAuth] 로그아웃 %s"), bWasSuccessful ? TEXT("성공") : TEXT("실패"));
	OnLogoutComplete.Broadcast(bWasSuccessful);
}

void UCNF_SteamAuthSubsystem::CacheLoginInfo()
{
	IOnlineIdentityPtr Identity = GetIdentityInterface();
	if (!Identity.IsValid())
	{
		return;
	}

	CachedDisplayName = Identity->GetPlayerNickname(LocalUserNum);

	if (FUniqueNetIdPtr UserId = Identity->GetUniquePlayerId(LocalUserNum))
	{
		CachedSteamId = UserId->ToString();
	}
}
