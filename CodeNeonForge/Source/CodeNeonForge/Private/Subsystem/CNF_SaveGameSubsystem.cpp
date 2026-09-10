// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "CodeNeonForge.h"

const FString UCNF_SaveGameSubsystem::SaveSlotName = TEXT("CodeNeonForgeSaveSlot");
const int32 UCNF_SaveGameSubsystem::UserIndex = 0;

void UCNF_SaveGameSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadGameFromSlot();
}

void UCNF_SaveGameSubsystem::SaveGameToSlot()
{
	if (!CurrentSaveData)
	{
		CurrentSaveData = Cast<UCNF_SaveGame>(UGameplayStatics::CreateSaveGameObject(UCNF_SaveGame::StaticClass()));
	}

	if (CurrentSaveData)
	{
		UGameplayStatics::SaveGameToSlot(CurrentSaveData, SaveSlotName, UserIndex);
	}
}

void UCNF_SaveGameSubsystem::LoadGameFromSlot()
{
	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, UserIndex))
	{
		CurrentSaveData = Cast<UCNF_SaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, UserIndex));
	}

	if (!CurrentSaveData)
	{
		CurrentSaveData = Cast<UCNF_SaveGame>(UGameplayStatics::CreateSaveGameObject(UCNF_SaveGame::StaticClass()));
		SaveGameToSlot();
	}
	else
	{
		// ⭐️ 세이브 데이터 무결성 & 바운더리 보호 검증 (외부 변조/손상 방지)
		CurrentSaveData->HighestBabelFloor     = FMath::Clamp(CurrentSaveData->HighestBabelFloor, 0, 101);
		CurrentSaveData->HighestScore          = FMath::Max(0, CurrentSaveData->HighestScore);
		CurrentSaveData->HighestAscensionLevel = FMath::Clamp(CurrentSaveData->HighestAscensionLevel, 0, 20);

		if (CurrentSaveData->bHasSavedRun)
		{
			CurrentSaveData->SavedBabelFloor       = FMath::Clamp(CurrentSaveData->SavedBabelFloor, 1, 101);
			CurrentSaveData->SavedGold             = FMath::Clamp(CurrentSaveData->SavedGold, 0, 999999);
			CurrentSaveData->SavedAscensionLevel   = FMath::Clamp(CurrentSaveData->SavedAscensionLevel, 0, 20);
			CurrentSaveData->SavedSelectedDeckIndex = FMath::Max(0, CurrentSaveData->SavedSelectedDeckIndex);
			CurrentSaveData->SavedPlayerMaxHealth  = FMath::Max(1.0f, CurrentSaveData->SavedPlayerMaxHealth);
			CurrentSaveData->SavedPlayerHealth     = FMath::Clamp(CurrentSaveData->SavedPlayerHealth, 1.0f, CurrentSaveData->SavedPlayerMaxHealth);

			if (CurrentSaveData->SavedSelectedCharacterID.IsNone())
			{
				CurrentSaveData->SavedSelectedCharacterID = FName("OA");
			}

			// 빈/유효하지 않은 카드/유물/물약 ID 항목 정돈
			CurrentSaveData->SavedMasterDeckCardIDs.RemoveAll([](const FName& ID) { return ID.IsNone(); });
			CurrentSaveData->SavedAcquiredRelicIDs.RemoveAll([](const FName& ID) { return ID.IsNone(); });
			CurrentSaveData->SavedAcquiredPotionIDs.RemoveAll([](const FName& ID) { return ID.IsNone(); });
		}
	}
}

void UCNF_SaveGameSubsystem::UpdateHighestRecord(int32 ReachedFloor, int32 Score, int32 Ascension)
{
	if (!CurrentSaveData)
	{
		LoadGameFromSlot();
	}

	if (CurrentSaveData)
	{
		CurrentSaveData->HighestBabelFloor = FMath::Max(CurrentSaveData->HighestBabelFloor, ReachedFloor);
		CurrentSaveData->HighestScore = FMath::Max(CurrentSaveData->HighestScore, Score);
		CurrentSaveData->HighestAscensionLevel = FMath::Max(CurrentSaveData->HighestAscensionLevel, Ascension);

		SaveGameToSlot();
	}
}

int32 UCNF_SaveGameSubsystem::GetHighestUnlockedAscensionForCharacter(FName CharacterID) const
{
	const FName CleanID = CharacterID.IsNone() ? FName("OA") : CharacterID;
	if (CurrentSaveData && CurrentSaveData->HighestAscensionByCharacter.Contains(CleanID))
	{
		return FMath::Clamp(CurrentSaveData->HighestAscensionByCharacter[CleanID], 0, 20);
	}
	return 0; // 기본 0단계만 해금!
}

void UCNF_SaveGameSubsystem::UnlockNextAscensionForCharacter(FName CharacterID, int32 ClearedAscension)
{
	if (!CurrentSaveData)
	{
		LoadGameFromSlot();
	}

	if (CurrentSaveData)
	{
		const FName CleanID = CharacterID.IsNone() ? FName("OA") : CharacterID;
		const int32 CurUnlocked = GetHighestUnlockedAscensionForCharacter(CleanID);

		// 클리어한 승천 레벨이 현재 해금 레벨 이상이면 순차적으로 다음 레벨 해금! (최대 20, 단계 건너뛰기 방지)
		if (ClearedAscension >= CurUnlocked && CurUnlocked < 20)
		{
			const int32 NewUnlocked = FMath::Clamp(CurUnlocked + 1, 0, 20);
			CurrentSaveData->HighestAscensionByCharacter.Add(CleanID, NewUnlocked);
			SaveGameToSlot();
			UE_LOG(LogCNF, Log, TEXT("[SaveGameSubsystem] 🏆 캐릭터(%s) 승천 %d단계 클리어! ➔ 다음 승천 %d단계 해금 완료!"),
				*CleanID.ToString(), ClearedAscension, NewUnlocked);
		}
	}
}

void UCNF_SaveGameSubsystem::SaveRunProgress(int32 BabelFloor, int32 Ascension, int32 Gold,
	const TArray<FName>& MasterDeckCardIDs, const TArray<FName>& AcquiredRelicIDs,
	const TArray<FName>& AcquiredPotionIDs, int32 SelectedDeckIndex,
	float PlayerHealth, float PlayerMaxHealth,
	FName SelectedCharacterID,
	const TArray<FCNF_TimedRelicState>& ActiveTimedRelics)
{
	if (!CurrentSaveData)
	{
		LoadGameFromSlot();
	}

	if (CurrentSaveData)
	{
		CurrentSaveData->bHasSavedRun          = true;
		CurrentSaveData->SavedBabelFloor       = BabelFloor;
		CurrentSaveData->SavedAscensionLevel   = Ascension;
		CurrentSaveData->SavedGold             = Gold;
		CurrentSaveData->SavedMasterDeckCardIDs = MasterDeckCardIDs;
		CurrentSaveData->SavedAcquiredRelicIDs  = AcquiredRelicIDs;
		CurrentSaveData->SavedAcquiredPotionIDs = AcquiredPotionIDs;
		CurrentSaveData->SavedSelectedDeckIndex = SelectedDeckIndex;
		CurrentSaveData->SavedPlayerHealth     = PlayerHealth;
		CurrentSaveData->SavedPlayerMaxHealth  = PlayerMaxHealth;
		CurrentSaveData->SavedSelectedCharacterID = SelectedCharacterID.IsNone() ? FName("OA") : SelectedCharacterID;
		CurrentSaveData->SavedActiveTimedRelics  = ActiveTimedRelics;

		SaveGameToSlot();
	}
}

void UCNF_SaveGameSubsystem::ClearRunProgress()
{
	if (!CurrentSaveData)
	{
		LoadGameFromSlot();
	}

	if (CurrentSaveData && CurrentSaveData->bHasSavedRun)
	{
		CurrentSaveData->bHasSavedRun = false;
		CurrentSaveData->SavedMasterDeckCardIDs.Empty();
		CurrentSaveData->SavedAcquiredRelicIDs.Empty();
		CurrentSaveData->SavedAcquiredPotionIDs.Empty();
		CurrentSaveData->SavedActiveTimedRelics.Empty();
		CurrentSaveData->SavedSelectedCharacterID = FName("OA");

		SaveGameToSlot();
	}
}

bool UCNF_SaveGameSubsystem::HasSavedRun() const
{
	return CurrentSaveData && CurrentSaveData->bHasSavedRun;
}

void UCNF_SaveGameSubsystem::ResetSaveData()
{
	UGameplayStatics::DeleteGameInSlot(SaveSlotName, UserIndex);

	CurrentSaveData = Cast<UCNF_SaveGame>(UGameplayStatics::CreateSaveGameObject(UCNF_SaveGame::StaticClass()));
	SaveGameToSlot();
}

void UCNF_SaveGameSubsystem::UnlockCodexItem(FName ItemID, FName ItemCategory)
{
	if (!CurrentSaveData)
	{
		LoadGameFromSlot();
	}

	if (CurrentSaveData && !ItemID.IsNone())
	{
		if (ItemCategory == FName("Card"))
		{
			CurrentSaveData->UnlockedCardIDs.AddUnique(ItemID);
		}
		else if (ItemCategory == FName("Relic"))
		{
			CurrentSaveData->UnlockedRelicIDs.AddUnique(ItemID);
		}
		else if (ItemCategory == FName("Monster"))
		{
			CurrentSaveData->UnlockedMonsterIDs.AddUnique(ItemID);
		}

		SaveGameToSlot();
	}
}

int32 UCNF_SaveGameSubsystem::GetNPCAffinity(FName NPCID) const
{
	if (NPCID.IsNone())
	{
		return 0;
	}

	if (!CurrentSaveData)
	{
		const_cast<UCNF_SaveGameSubsystem*>(this)->LoadGameFromSlot();
	}

	if (CurrentSaveData)
	{
		if (const int32* Found = CurrentSaveData->NPCAffinityMap.Find(NPCID))
		{
			return *Found;
		}
	}

	return 0;
}

void UCNF_SaveGameSubsystem::AddNPCAffinity(FName NPCID, int32 Amount)
{
	if (NPCID.IsNone() || Amount <= 0)
	{
		return;
	}

	if (!CurrentSaveData)
	{
		LoadGameFromSlot();
	}

	if (CurrentSaveData)
	{
		int32& Points = CurrentSaveData->NPCAffinityMap.FindOrAdd(NPCID);
		Points += Amount;
		SaveGameToSlot();
		UE_LOG(LogCNF, Log, TEXT("[SaveGameSubsystem] NPC '%s' 호감도 +%d (총 %d pt, Lv.%d)"),
			*NPCID.ToString(), Amount, Points, GetNPCAffinityLevel(NPCID));
	}
}

int32 UCNF_SaveGameSubsystem::GetNPCAffinityLevel(FName NPCID) const
{
	const int32 Points = GetNPCAffinity(NPCID);
	// 100포인트마다 1레벨 상승 (1~5레벨 클램프)
	return FMath::Clamp(1 + (Points / 100), 1, 5);
}
