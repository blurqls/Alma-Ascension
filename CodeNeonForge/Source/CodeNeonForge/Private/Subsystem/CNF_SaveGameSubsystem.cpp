#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Core/CNF_GameInstance.h"
#include "Data/CNF_CardDataRow.h"
#include "Engine/DataTable.h"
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
		// 🛡️ 디스크 저장 직전 최신 체크섬 해시 계산 및 갱신
		CurrentSaveData->ChecksumHash = CurrentSaveData->GenerateChecksum();
		if (UGameplayStatics::SaveGameToSlot(CurrentSaveData, SaveSlotName, UserIndex))
		{
			UE_LOG(LogCNF, Verbose, TEXT("[SaveGameSubsystem] 세이브 데이터 저장 완료 (체크섬: %s)"), *CurrentSaveData->ChecksumHash);
		}
		else
		{
			UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Failed to save slot '%s' (UserIndex=%d)."), *SaveSlotName, UserIndex);
		}
	}
	else
	{
		UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Failed to create save data."));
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
		// 🛡️ 세이브 파일 무결성 및 변조 검증
		const bool bIsValid = CurrentSaveData->ValidateChecksum();

		if (!bIsValid)
		{
			if (CurrentSaveData->ChecksumHash.IsEmpty())
			{
				UE_LOG(LogCNF, Log, TEXT("[SaveGameSubsystem] ℹ️ 이전 버전(레거시) 세이브 데이터 감지. 안전성 검증 및 신규 체크섬을 발급합니다."));
			}
			else
			{
				UE_LOG(LogCNF, Warning, TEXT("[SaveGameSubsystem] ⚠️ 세이브 파일 무결성 검증 실패 (외부 변조 또는 파일 손상 감지)! 데이터 보호 및 안전 복구 모드를 가동합니다. (저장된 해시: %s vs 계산된 해시: %s)"),
					*CurrentSaveData->ChecksumHash, *CurrentSaveData->GenerateChecksum());

				// 변조 가능성이 높은 진행 중 런 체크포인트 즉각 격리/초기화
				if (CurrentSaveData->bHasSavedRun)
				{
					CurrentSaveData->bHasSavedRun = false;
					CurrentSaveData->SavedMasterDeckCardIDs.Empty();
					CurrentSaveData->SavedAcquiredRelicIDs.Empty();
					CurrentSaveData->SavedAcquiredPotionIDs.Empty();
					CurrentSaveData->SavedActiveTimedRelics.Empty();
				}

				// 🛡️ 외부 변조 감지 시 메타 기록(최고 층/점수/승천)도 기본 안전값으로 초기화 (치트 데이터의 합법적 서명 공인 방어)
				CurrentSaveData->HighestBabelFloor     = 1;
				CurrentSaveData->HighestScore          = 0;
				CurrentSaveData->HighestAscensionLevel = 0;
				CurrentSaveData->HighestAscensionByCharacter.Empty();
			}
		}

		// ⭐️ 세이브 데이터 무결성 & 바운더리 보호 검증 (외부 변조/손상 방지)
		CurrentSaveData->HighestBabelFloor     = FMath::Clamp(CurrentSaveData->HighestBabelFloor, 1, 101);
		CurrentSaveData->HighestScore          = FMath::Clamp(CurrentSaveData->HighestScore, 0, 10000000);
		CurrentSaveData->HighestAscensionLevel = FMath::Clamp(CurrentSaveData->HighestAscensionLevel, 0, 20);

		for (auto& Pair : CurrentSaveData->HighestAscensionByCharacter)
		{
			Pair.Value = FMath::Clamp(Pair.Value, 0, 20);
		}
		for (auto& Pair : CurrentSaveData->NPCAffinityMap)
		{
			Pair.Value = FMath::Clamp(Pair.Value, 0, 10000);
		}

		if (CurrentSaveData->bHasSavedRun)
		{
			if (CurrentSaveData->SavedPlayerHealth <= 0.0f)
			{
				UE_LOG(LogCNF, Warning, TEXT("[SaveGameSubsystem] 🛡️ 저장된 런의 체력이 0 이하(사망 상태)로 감지됨 ➔ 잔여 런 체크포인트 해제"));
				CurrentSaveData->bHasSavedRun = false;
				CurrentSaveData->SavedMasterDeckCardIDs.Empty();
				CurrentSaveData->SavedAcquiredRelicIDs.Empty();
				CurrentSaveData->SavedAcquiredPotionIDs.Empty();
				CurrentSaveData->SavedActiveTimedRelics.Empty();
			}
			else
			{
				CurrentSaveData->SavedBabelFloor       = FMath::Clamp(CurrentSaveData->SavedBabelFloor, 1, 101);
				CurrentSaveData->SavedGold             = FMath::Clamp(CurrentSaveData->SavedGold, 0, 999999);
				CurrentSaveData->SavedAscensionLevel   = FMath::Clamp(CurrentSaveData->SavedAscensionLevel, 0, 20);
				CurrentSaveData->SavedSelectedDeckIndex = FMath::Max(0, CurrentSaveData->SavedSelectedDeckIndex);
				CurrentSaveData->SavedPlayerMaxHealth  = FMath::Clamp(CurrentSaveData->SavedPlayerMaxHealth, 1.0f, 9999.0f);
				CurrentSaveData->SavedPlayerHealth     = FMath::Clamp(CurrentSaveData->SavedPlayerHealth, 1.0f, CurrentSaveData->SavedPlayerMaxHealth);

				if (CurrentSaveData->SavedSelectedCharacterID.IsNone())
				{
					CurrentSaveData->SavedSelectedCharacterID = FName("OA");
				}

				// 빈/유효하지 않은 카드/유물/물약 ID 항목 정돈
				CurrentSaveData->SavedMasterDeckCardIDs.RemoveAll([](const FName& ID) { return ID.IsNone(); });
				CurrentSaveData->SavedAcquiredRelicIDs.RemoveAll([](const FName& ID) { return ID.IsNone(); });
				CurrentSaveData->SavedAcquiredPotionIDs.RemoveAll([](const FName& ID) { return ID.IsNone(); });

				// 🛡️ 위변조되거나 삭제된 유효하지 않은 카드/유물/물약 ID 필터링 (DataTable 역검증)
				if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
				{
					if (const UDataTable* CardDT = GI->GetCardDataTable())
					{
						CurrentSaveData->SavedMasterDeckCardIDs.RemoveAll([CardDT](const FName& CardID)
						{
							FName BaseID;
							bool bUpgraded = false;
							FCNF_CardDataRow::ParseCardID(CardID, BaseID, bUpgraded);
							return CardDT->FindRowUnchecked(BaseID) == nullptr;
						});
					}
					if (const UDataTable* RelicDT = GI->GetRelicDataTable())
					{
						CurrentSaveData->SavedAcquiredRelicIDs.RemoveAll([RelicDT](const FName& RelicID)
						{
							return RelicDT->FindRowUnchecked(RelicID) == nullptr;
						});
					}
					if (const UDataTable* PotionDT = GI->GetPotionDataTable())
					{
						CurrentSaveData->SavedAcquiredPotionIDs.RemoveAll([PotionDT](const FName& PotionID)
						{
							return PotionDT->FindRowUnchecked(PotionID) == nullptr;
						});
					}
				}
			}
		}

		
		if (!bIsValid || !CurrentSaveData->ChecksumHash.Equals(CurrentSaveData->GenerateChecksum(), ESearchCase::IgnoreCase))
		{
			SaveGameToSlot();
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
	if (!FMath::IsFinite(PlayerHealth) || !FMath::IsFinite(PlayerMaxHealth) || PlayerMaxHealth <= 0.0f)
	{
		UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] SaveRunProgress rejected invalid health: HP=%f, MaxHP=%f."), PlayerHealth, PlayerMaxHealth);
		return;
	}

	if (PlayerHealth <= 0.0f)
	{
		UE_LOG(LogCNF, Log, TEXT("[SaveGameSubsystem] PlayerHealth <= 0 감지: 런 종료 상태이므로 진행도를 저장하지 않고 소거합니다."));
		ClearRunProgress();
		return;
	}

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

bool UCNF_SaveGameSubsystem::IsSaveDataValid() const
{
	return CurrentSaveData ? CurrentSaveData->ValidateChecksum() : false;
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
		// 오버플로우 방지
		Points = static_cast<int32>(FMath::Clamp<int64>(static_cast<int64>(Points) + Amount, 0, MAX_int32));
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
