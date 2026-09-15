// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_SaveGame.h"
#include "Misc/SecureHash.h"

FString UCNF_SaveGame::BuildSavePayload() const
{
	FString Payload;
	Payload.Reserve(2048);

	// 1. 버전 및 기본 메타 프로그레션
	Payload += FString::Printf(TEXT("Ver:%d|Floor:%d|Asc:%d|Score:%d|"),
		SaveDataVersion,
		HighestBabelFloor,
		HighestAscensionLevel,
		HighestScore);

	// 2. 도감 해금 목록 (정렬하여 결정론적 순서 보장)
	{
		TArray<FName> SortedCards = UnlockedCardIDs;
		SortedCards.Sort([](const FName& A, const FName& B) { return A.ToString() < B.ToString(); });
		for (const FName& ID : SortedCards)
		{
			Payload += ID.ToString();
			Payload += TEXT(",");
		}
		Payload += TEXT("|");

		TArray<FName> SortedRelics = UnlockedRelicIDs;
		SortedRelics.Sort([](const FName& A, const FName& B) { return A.ToString() < B.ToString(); });
		for (const FName& ID : SortedRelics)
		{
			Payload += ID.ToString();
			Payload += TEXT(",");
		}
		Payload += TEXT("|");

		TArray<FName> SortedMonsters = UnlockedMonsterIDs;
		SortedMonsters.Sort([](const FName& A, const FName& B) { return A.ToString() < B.ToString(); });
		for (const FName& ID : SortedMonsters)
		{
			Payload += ID.ToString();
			Payload += TEXT(",");
		}
		Payload += TEXT("|");
	}

	// 3. NPC 호감도 (키 정렬)
	{
		TArray<FName> AffinityKeys;
		NPCAffinityMap.GetKeys(AffinityKeys);
		AffinityKeys.Sort([](const FName& A, const FName& B) { return A.ToString() < B.ToString(); });
		for (const FName& Key : AffinityKeys)
		{
			Payload += FString::Printf(TEXT("%s=%d;"), *Key.ToString(), NPCAffinityMap[Key]);
		}
		Payload += TEXT("|");
	}

	// 4. 캐릭터별 승천 (키 정렬)
	{
		TArray<FName> AscKeys;
		HighestAscensionByCharacter.GetKeys(AscKeys);
		AscKeys.Sort([](const FName& A, const FName& B) { return A.ToString() < B.ToString(); });
		for (const FName& Key : AscKeys)
		{
			Payload += FString::Printf(TEXT("%s=%d;"), *Key.ToString(), HighestAscensionByCharacter[Key]);
		}
		Payload += TEXT("|");
	}

	// 5. 업적 스탯 및 해금 업적 (키 정렬)
	{
		TArray<FName> StatKeys;
		AchievementStats.GetKeys(StatKeys);
		StatKeys.Sort([](const FName& A, const FName& B) { return A.ToString() < B.ToString(); });
		for (const FName& Key : StatKeys)
		{
			Payload += FString::Printf(TEXT("%s=%d;"), *Key.ToString(), AchievementStats[Key]);
		}
		Payload += TEXT("|");

		TArray<FName> SortedAchievements = UnlockedAchievements;
		SortedAchievements.Sort([](const FName& A, const FName& B) { return A.ToString() < B.ToString(); });
		for (const FName& ID : SortedAchievements)
		{
			Payload += ID.ToString();
			Payload += TEXT(",");
		}
		Payload += TEXT("|");
	}

	// 6. 진행 중인 런 체크포인트
	if (bHasSavedRun)
	{
		Payload += FString::Printf(TEXT("Run:1_%d_%d_%d_%d_%d_%s_%d|"),
			SavedBabelFloor,
			SavedAscensionLevel,
			SavedGold,
			FMath::RoundToInt(SavedPlayerHealth * 10.0f),
			FMath::RoundToInt(SavedPlayerMaxHealth * 10.0f),
			*SavedSelectedCharacterID.ToString(),
			SavedSelectedDeckIndex);

		for (const FName& ID : SavedMasterDeckCardIDs)
		{
			Payload += ID.ToString();
			Payload += TEXT(",");
		}
		Payload += TEXT("|");

		for (const FName& ID : SavedAcquiredRelicIDs)
		{
			Payload += ID.ToString();
			Payload += TEXT(",");
		}
		Payload += TEXT("|");

		for (const FName& ID : SavedAcquiredPotionIDs)
		{
			Payload += ID.ToString();
			Payload += TEXT(",");
		}
		Payload += TEXT("|");

		for (const FCNF_TimedRelicState& RelicState : SavedActiveTimedRelics)
		{
			Payload += FString::Printf(TEXT("%s:%d:%d;"),
				*RelicState.RelicID.ToString(),
				RelicState.RemainingTriggers,
				RelicState.GrantedAtFloor);
		}
	}
	else
	{
		Payload += TEXT("Run:0");
	}

	return Payload;
}

FString UCNF_SaveGame::GenerateChecksum() const
{
	const FString Payload = BuildSavePayload();

	// ⭐️ v3: 크로스 플랫폼 & Steam Cloud 세이브 동기화 지원 (OS ID에 의존하지 않는 안전한 솔트)
	const FString SecretSalt = TEXT("CNF_SecretSalt_v3_CrossPlatform_NeonForgeSecurity#!");
	const FString FinalPayload = SecretSalt + Payload + SecretSalt;

	return FMD5::HashAnsiString(*FinalPayload);
}

FString UCNF_SaveGame::GenerateChecksumV2MachineId() const
{
	const FString Payload = BuildSavePayload();

	// 구버전(v2) 기기 고유 식별자 결합 체크섬 (동일 기기 로컬 세이브 하위 호환)
	const FString MachineId = FPlatformMisc::GetOperatingSystemId();
	const FString SecretSalt = TEXT("CNF_SecretSalt_v2_") + MachineId + TEXT("_NeonForgeSecurity#!");
	const FString FinalPayload = SecretSalt + Payload + SecretSalt;

	return FMD5::HashAnsiString(*FinalPayload);
}

FString UCNF_SaveGame::GenerateChecksumLegacy() const
{
	const FString Payload = BuildSavePayload();

	// 구버전(v1) 정적 솔트
	const FString SecretSalt = TEXT("CNF_SecretSalt_v1_NeonForgeSecurity#!");
	const FString FinalPayload = SecretSalt + Payload + SecretSalt;

	return FMD5::HashAnsiString(*FinalPayload);
}

bool UCNF_SaveGame::ValidateChecksum() const
{
	if (ChecksumHash.IsEmpty())
	{
		return false;
	}

	// 1. 최신 v3 (크로스 플랫폼) 체크섬 검증
	const FString CalculatedHash = GenerateChecksum();
	if (ChecksumHash.Equals(CalculatedHash, ESearchCase::IgnoreCase))
	{
		return true;
	}

	// 2. v2 (기기 고유 식별자) 세이브 하위 호환 검증
	const FString V2Hash = GenerateChecksumV2MachineId();
	if (ChecksumHash.Equals(V2Hash, ESearchCase::IgnoreCase))
	{
		return true;
	}

	// 3. 기존 v1 정적 솔트 세이브와의 하위 호환성 허용 (로드 성공 후 재저장 시 v3로 자동 마이그레이션)
	const FString LegacyHash = GenerateChecksumLegacy();
	return ChecksumHash.Equals(LegacyHash, ESearchCase::IgnoreCase);
}
