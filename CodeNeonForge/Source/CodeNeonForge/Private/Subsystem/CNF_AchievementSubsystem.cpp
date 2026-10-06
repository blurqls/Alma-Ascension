// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_AchievementSubsystem.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Subsystem/CNF_SaveGame.h"
#include "Core/CNF_GameInstance.h"
#include "Engine/DataTable.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlineAchievementsInterface.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"
#include "CodeNeonForge.h"

#if CNF_WITH_STEAM_DIRECT
THIRD_PARTY_INCLUDES_START
#include "steam/steam_api.h"
THIRD_PARTY_INCLUDES_END
#endif

void UCNF_AchievementSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (!GetAchievementTable())
	{
		UE_LOG(LogCNF, Warning, TEXT("[Achievement] AchievementDataTable 이 지정되지 않았습니다. BP_GameInstance 의 AchievementDataTable 을 설정하세요."));
	}
}

UDataTable* UCNF_AchievementSubsystem::GetAchievementTable() const
{
	if (const UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
	{
		return GI->AchievementDataTable;
	}
	return nullptr;
}

UCNF_SaveGameSubsystem* UCNF_AchievementSubsystem::GetSaveSubsystem() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UCNF_SaveGameSubsystem>();
	}
	return nullptr;
}

const FCNF_AchievementDataRow* UCNF_AchievementSubsystem::FindRow(FName RowName) const
{
	if (UDataTable* Table = GetAchievementTable())
	{
		static const FString Ctx = TEXT("CNF_AchievementFindRow");
		return Table->FindRow<FCNF_AchievementDataRow>(RowName, Ctx);
	}
	return nullptr;
}

bool UCNF_AchievementSubsystem::IsUnlocked(FName AchievementRowName) const
{
	if (const UCNF_SaveGameSubsystem* SaveSub = GetSaveSubsystem())
	{
		if (const UCNF_SaveGame* Save = SaveSub->CurrentSaveData)
		{
			return Save->UnlockedAchievements.Contains(AchievementRowName);
		}
	}
	return false;
}

int32 UCNF_AchievementSubsystem::GetStat(FName StatId) const
{
	if (const UCNF_SaveGameSubsystem* SaveSub = GetSaveSubsystem())
	{
		if (const UCNF_SaveGame* Save = SaveSub->CurrentSaveData)
		{
			return Save->AchievementStats.FindRef(StatId);
		}
	}
	return 0;
}

void UCNF_AchievementSubsystem::UnlockAchievement(FName AchievementRowName)
{
	const FCNF_AchievementDataRow* Row = FindRow(AchievementRowName);
	if (!Row)
	{
		UE_LOG(LogCNF, Warning, TEXT("[Achievement] DataTable 에 없는 업적입니다: %s"), *AchievementRowName.ToString());
		return;
	}

	if (IsUnlocked(AchievementRowName))
	{
		return;
	}

	UCNF_SaveGameSubsystem* SaveSub = GetSaveSubsystem();
	if (SaveSub && !SaveSub->CurrentSaveData)
	{
		SaveSub->LoadGameFromSlot();
	}
	if (!SaveSub || !SaveSub->CurrentSaveData)
	{
		return;
	}

	SaveSub->CurrentSaveData->UnlockedAchievements.AddUnique(AchievementRowName);
	SaveSub->SaveGameToSlot();

	const FString ApiName = Row->SteamApiName.ToString();
	UE_LOG(LogCNF, Log, TEXT("[Achievement] 해제: %s (Steam=%s)"), *AchievementRowName.ToString(), *ApiName);
	GrantSteamAchievement(ApiName);
	OnAchievementUnlocked.Broadcast(AchievementRowName, ApiName);
}

void UCNF_AchievementSubsystem::ReportStat(FName StatId, int32 Value)
{
	UCNF_SaveGameSubsystem* SaveSub = GetSaveSubsystem();
	if (SaveSub && !SaveSub->CurrentSaveData)
	{
		SaveSub->LoadGameFromSlot();
	}
	if (!SaveSub || !SaveSub->CurrentSaveData)
	{
		return;
	}

	const int32 Current = SaveSub->CurrentSaveData->AchievementStats.FindRef(StatId);
	const int32 NewValue = FMath::Max(Current, Value);
	if (NewValue == Current && SaveSub->CurrentSaveData->AchievementStats.Contains(StatId))
	{
		return;
	}

	const int32 PrevUnlockedCount = SaveSub->CurrentSaveData->UnlockedAchievements.Num();
	SaveSub->CurrentSaveData->AchievementStats.Add(StatId, NewValue);
	EvaluateStatAchievements(StatId);
	// 🛡️ UnlockAchievement 내부에서 이미 SaveGameToSlot이 실행되지 않은 경우에만 디스크에 저장 (동일 프레임 2중 I/O 방어)
	if (SaveSub->CurrentSaveData->UnlockedAchievements.Num() == PrevUnlockedCount)
	{
		SaveSub->SaveGameToSlot();
	}
}

void UCNF_AchievementSubsystem::AddStat(FName StatId, int32 Delta)
{
	if (Delta == 0)
	{
		return;
	}

	UCNF_SaveGameSubsystem* SaveSub = GetSaveSubsystem();
	if (SaveSub && !SaveSub->CurrentSaveData)
	{
		SaveSub->LoadGameFromSlot();
	}
	if (!SaveSub || !SaveSub->CurrentSaveData)
	{
		return;
	}

	const int64 UpdatedValue = static_cast<int64>(SaveSub->CurrentSaveData->AchievementStats.FindRef(StatId)) + Delta;
	const int32 NewValue = static_cast<int32>(FMath::Clamp<int64>(UpdatedValue, MIN_int32, MAX_int32));
	const int32 PrevUnlockedCount = SaveSub->CurrentSaveData->UnlockedAchievements.Num();
	SaveSub->CurrentSaveData->AchievementStats.Add(StatId, NewValue);
	EvaluateStatAchievements(StatId);
	// 🛡️ UnlockAchievement 내부에서 이미 SaveGameToSlot이 실행되지 않은 경우에만 디스크에 저장 (동일 프레임 2중 I/O 방어)
	if (SaveSub->CurrentSaveData->UnlockedAchievements.Num() == PrevUnlockedCount)
	{
		SaveSub->SaveGameToSlot();
	}
}

void UCNF_AchievementSubsystem::EvaluateStatAchievements(FName StatId)
{
	UDataTable* Table = GetAchievementTable();
	if (!Table)
	{
		return;
	}

	const int32 StatValue = GetStat(StatId);

	static const FString Ctx = TEXT("CNF_AchievementEvaluate");
	for (const FName& RowName : Table->GetRowNames())
	{
		const FCNF_AchievementDataRow* Row = Table->FindRow<FCNF_AchievementDataRow>(RowName, Ctx);
		if (Row
			&& Row->ConditionType == ECNF_AchievementCondition::StatThreshold
			&& Row->StatId == StatId
			&& StatValue >= Row->Threshold
			&& !IsUnlocked(RowName))
		{
			UnlockAchievement(RowName);
		}
	}
}

void UCNF_AchievementSubsystem::GrantSteamAchievement(const FString& SteamApiName)
{
	if (SteamApiName.IsEmpty())
	{
		return;
	}

#if CNF_WITH_STEAM_DIRECT
	// Steamworks SDK 직접 호출 (UE 온라인서브시스템의 Query/Write 경로를 우회 - 에디터 Standalone 에서 더 안정적).
	if (ISteamUserStats* Stats = SteamUserStats())
	{
		Stats->SetAchievement(TCHAR_TO_UTF8(*SteamApiName));
		Stats->StoreStats();
		return;
	}
#endif

	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	if (!OnlineSub)
	{
		return;
	}

	QueryThenWrite(SteamApiName, 1);
}

void UCNF_AchievementSubsystem::QueryThenWrite(const FString& SteamApiName, int32 Attempt)
{
	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	if (!OnlineSub)
	{
		return;
	}

	IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface();
	IOnlineAchievementsPtr Achievements = OnlineSub->GetAchievementsInterface();
	if (!Identity.IsValid() || !Achievements.IsValid())
	{
		return;
	}

	FUniqueNetIdPtr UserId = Identity->GetUniquePlayerId(0);
	if (!UserId.IsValid())
	{
		return;
	}

	Achievements->QueryAchievements(*UserId, FOnQueryAchievementsCompleteDelegate::CreateUObject(
		this, &UCNF_AchievementSubsystem::HandleQueryAchievementsForGrant, SteamApiName, Attempt));
}

void UCNF_AchievementSubsystem::HandleQueryAchievementsForGrant(const FUniqueNetId& PlayerId, const bool bWasSuccessful, FString SteamApiName, int32 Attempt)
{
	if (!bWasSuccessful)
	{
		static constexpr int32 MaxAttempts = 4;
		if (Attempt < MaxAttempts)
		{
			if (UGameInstance* GI = GetGameInstance())
			{
				const FString ApiCopy = SteamApiName;
				const int32 NextAttempt = Attempt + 1;
				TWeakObjectPtr<UCNF_AchievementSubsystem> WeakThis(this);
				FTimerHandle RetryHandle;
				GI->GetTimerManager().SetTimer(RetryHandle, [WeakThis, ApiCopy, NextAttempt]()
				{
					if (WeakThis.IsValid())
					{
						WeakThis->QueryThenWrite(ApiCopy, NextAttempt);
					}
				}, 0.8f, false);
			}
		}
		else
		{
			UE_LOG(LogCNF, Warning, TEXT("[Achievement] Steam 업적 조회 최종 실패: %s"), *SteamApiName);
		}
		return;
	}

	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	if (!OnlineSub)
	{
		return;
	}

	IOnlineAchievementsPtr Achievements = OnlineSub->GetAchievementsInterface();
	if (!Achievements.IsValid())
	{
		return;
	}

	FOnlineAchievementsWritePtr WriteObject = MakeShareable(new FOnlineAchievementsWrite());
	WriteObject->SetFloatStat(SteamApiName, 100.0f);

	FOnlineAchievementsWriteRef WriteRef = WriteObject.ToSharedRef();
	Achievements->WriteAchievements(PlayerId, WriteRef, FOnAchievementsWrittenDelegate::CreateUObject(
		this, &UCNF_AchievementSubsystem::HandleAchievementWritten));
}

void UCNF_AchievementSubsystem::HandleAchievementWritten(const FUniqueNetId& PlayerId, const bool bWasSuccessful)
{
	UE_LOG(LogCNF, Log, TEXT("[Achievement] Steam 업적 기록 %s"), bWasSuccessful ? TEXT("성공") : TEXT("실패"));
}
