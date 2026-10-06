#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Core/CNF_GameInstance.h"
#include "Data/CNF_CardDataRow.h"
#include "Engine/DataTable.h"
#include "Kismet/GameplayStatics.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemNames.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "CodeNeonForge.h"

const FString UCNF_SaveGameSubsystem::LegacySaveSlotName = TEXT("CodeNeonForgeSaveSlot");
const int32 UCNF_SaveGameSubsystem::UserIndex = 0;

FString UCNF_SaveGameSubsystem::GetCurrentSteamAccountId() const
{
	// PIE와 전용 서버는 실제 Steam 계정 저장을 사용하지 않는다.
	if (bIgnoreSteamIdentity)
	{
		return FString();
	}
	if (const UWorld* World = GetWorld())
	{
		if (World->WorldType == EWorldType::PIE || World->GetNetMode() == NM_DedicatedServer)
		{
			return FString();
		}
	}

	IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get();
	if (!OnlineSub || OnlineSub->GetSubsystemName() != STEAM_SUBSYSTEM)
	{
		return FString();
	}
	const IOnlineIdentityPtr Identity = OnlineSub->GetIdentityInterface();
	const FUniqueNetIdPtr UserId = Identity.IsValid() ? Identity->GetUniquePlayerId(0) : FUniqueNetIdPtr();
	if (!UserId.IsValid() || !UserId->IsValid())
	{
		return FString();
	}

	// 오프라인 모드도 ID를 제공할 수 있으므로 LoggedIn 여부는 요구하지 않는다.
	const FString Id = UserId->ToString();
	if (Id.IsEmpty() || Id == TEXT("0"))
	{
		return FString();
	}
	for (const TCHAR Character : Id)
	{
		if (Character < TEXT('0') || Character > TEXT('9'))
		{
			return FString(); // 경로에는 숫자로 된 SteamID만 허용한다.
		}
	}
	return Id;
}

FString UCNF_SaveGameSubsystem::GetSaveFilePath() const
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("SaveGames") / (SaveSlotName + TEXT(".sav")));
}

void UCNF_SaveGameSubsystem::ResolveSaveSlot()
{
	if (bSaveSlotResolved)
	{
		return;
	}
	SteamAccountId = GetCurrentSteamAccountId();
	SaveSlotName = SteamAccountId.IsEmpty()
		? LegacySaveSlotName
		: FString::Printf(TEXT("Steam/%s/%s"), *SteamAccountId, *LegacySaveSlotName);
	bSaveSlotResolved = true;
	UE_LOG(LogCNF, Log, TEXT("[SaveGameSubsystem] Local save path: %s (SteamAccount=%s). Auto-Cloud requires Steamworks configuration."),
		*GetSaveFilePath(), SteamAccountId.IsEmpty() ? TEXT("None") : *SteamAccountId);
}

bool UCNF_SaveGameSubsystem::CanAccessSaveSlot()
{
	// 🛡️ 엔진 초기화 시점에 Steam 미연결 상태였다가 뒤늦게 Steam 로그인이 완료된 경우 Steam 전용 슬롯으로 재해석 허용
	if (bSaveSlotResolved && SteamAccountId.IsEmpty())
	{
		const FString CurrentId = GetCurrentSteamAccountId();
		if (!CurrentId.IsEmpty())
		{
			bSaveSlotResolved = false; // Steam 계정 슬롯으로 재바인딩 허용
			ResolveSaveSlot();
			LoadGameFromSlot(); // 🛡️ [BUG-04] 기존 계정 세이브를 먼저 메모리로 로드하여 덮어쓰기 파괴 방지!
		}
	}

	ResolveSaveSlot();
	// 슬롯을 실행 중 변경하면 이전 계정의 메모리 데이터가 새 계정에 저장될 수 있다.
	if (GetCurrentSteamAccountId() != SteamAccountId)
	{
		UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Steam identity changed or became unavailable. Restart the game before accessing saves."));
		return false;
	}
	return true;
}

bool UCNF_SaveGameSubsystem::TryMigrateLegacySave()
{
	if (SteamAccountId.IsEmpty() || !UGameplayStatics::DoesSaveGameExist(LegacySaveSlotName, UserIndex))
	{
		return true;
	}
	const bool bAccountSaveExists = UGameplayStatics::DoesSaveGameExist(SaveSlotName, UserIndex);
	const FString SaveDirectory = FPaths::ProjectSavedDir() / TEXT("SaveGames");
	// 로컬 전용 기록: 같은 무기명 세이브가 여러 계정에 복사되는 것을 막는다.
	const FString OwnerPath = SaveDirectory / TEXT("LegacySaveOwner.txt");
	const FString CompletedOwner = SteamAccountId + TEXT(":Complete");
	FString OwnerId;
	if (IFileManager::Get().FileExists(*OwnerPath))
	{
		if (!FFileHelper::LoadFileToString(OwnerId, *OwnerPath))
		{
			UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Cannot read legacy save ownership. Migration and writes blocked."));
			return false;
		}
		OwnerId.TrimStartAndEndInline();
		if (OwnerId == CompletedOwner)
		{
			return true; // 완료 후 파일이 사라져도 이전 진행도를 다시 가져오지 않는다.
		}
		if (OwnerId.IsEmpty())
		{
			UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Empty legacy save ownership. Migration and writes blocked."));
			return false;
		}
		if (OwnerId != SteamAccountId)
		{
			return true; // 다른 계정에 귀속된 원본은 현재 계정에 복사하지 않는다.
		}
	}
	else
	{
		if (bAccountSaveExists)
		{
			return true; // 이미 있는 계정/클라우드 세이브를 우선한다.
		}
		// 복사 실패 후에도 원본 소유자가 다른 계정으로 바뀌지 않도록 먼저 기록한다.
		if (!FFileHelper::SaveStringToFile(SteamAccountId, *OwnerPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Cannot claim legacy save ownership. Migration and writes blocked."));
			return false;
		}
	}

	const FString SourcePath = SaveDirectory / (LegacySaveSlotName + TEXT(".sav"));
	const FString DestinationPath = GetSaveFilePath();
	const FString TemporaryPath = DestinationPath + TEXT(".migration.tmp");
	// 완전히 복사된 파일만 최종 이름으로 이동한다. 복사 중단 시 재시도 가능하다.
	if (!bAccountSaveExists && (!IFileManager::Get().MakeDirectory(*FPaths::GetPath(DestinationPath), true)
		|| IFileManager::Get().Copy(*TemporaryPath, *SourcePath, true) != COPY_OK
		|| !IFileManager::Get().Move(*DestinationPath, *TemporaryPath, false)))
	{
		UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Legacy save copy failed. Original retained; writes blocked."));
		return false;
	}
	if (!FFileHelper::SaveStringToFile(CompletedOwner, *OwnerPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Cannot finish legacy migration ownership. Retry loading after fixing file access."));
		return false;
	}
	UE_LOG(LogCNF, Log, TEXT("[SaveGameSubsystem] Legacy save copied to %s. Original retained."), *DestinationPath);
	return true;
}

void UCNF_SaveGameSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const FWorldContext* WorldContext = GetGameInstance() ? GetGameInstance()->GetWorldContext() : nullptr;
	bIgnoreSteamIdentity = IsRunningDedicatedServer() || (WorldContext && WorldContext->WorldType == EWorldType::PIE);
	LoadGameFromSlot();
}

void UCNF_SaveGameSubsystem::SaveGameToSlot()
{
	if (!CanAccessSaveSlot() || bWriteBlocked)
	{
		UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Save blocked to protect existing progress."));
		return;
	}
	if (!IFileManager::Get().MakeDirectory(*FPaths::GetPath(GetSaveFilePath()), true))
	{
		UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Cannot create save directory: %s"), *GetSaveFilePath());
		return;
	}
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
	if (!CanAccessSaveSlot())
	{
		return;
	}
	if (!TryMigrateLegacySave())
	{
		bWriteBlocked = true;
		return;
	}

	CurrentSaveData = nullptr;
	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, UserIndex))
	{
		CurrentSaveData = Cast<UCNF_SaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, UserIndex));
		if (!CurrentSaveData)
		{
			// 다운로드된 파일을 읽지 못했을 때 빈 세이브로 덮어쓰지 않는다.
			bWriteBlocked = true;
			UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Cannot load %s. Original retained; writes blocked until explicit reset or recovery."), *GetSaveFilePath());
			return;
		}
	}
	bWriteBlocked = false;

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
			// 🛡️ [SEC-06] 레거시 구버전 호환은 SaveDataVersion <= 0 인 경우에만 허용하여 공백 체크섬 변조 우회 원천 차단
			if (CurrentSaveData->ChecksumHash.IsEmpty() && CurrentSaveData->SaveDataVersion <= 0)
			{
				UE_LOG(LogCNF, Log, TEXT("[SaveGameSubsystem] ℹ️ 이전 버전(v0 레거시) 세이브 데이터 감지. 안전성 검증 및 신규 체크섬을 발급합니다."));
				CurrentSaveData->SaveDataVersion = 1;
			}
			else
			{
				UE_LOG(LogCNF, Warning, TEXT("[SaveGameSubsystem] ⚠️ 세이브 파일 무결성 검증 실패 (외부 변조 또는 파일 손상 감지)! 데이터 보호 및 안전 복구 모드를 가동합니다. (저장된 해시: %s vs 계산된 해시: %s)"),
					*CurrentSaveData->ChecksumHash, *CurrentSaveData->GenerateChecksum());

				// 손상/비호환 세이브를 초기화해서 클라우드에 다시 업로드하지 않는다.
				CurrentSaveData = nullptr;
				bWriteBlocked = true;
				UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Checksum mismatch. Original retained; writes blocked until explicit reset or recovery."));
				return;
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
							int32 UpgradeLevel = 0;
							ECNF_CardEnchantment Enc = ECNF_CardEnchantment::None;
							FCNF_CardDataRow::ParseCardID(CardID, BaseID, bUpgraded, UpgradeLevel, Enc);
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
		CurrentSaveData->SavedBabelFloor = 1;
		CurrentSaveData->SavedAscensionLevel = 0;
		CurrentSaveData->SavedGold = 0;
		CurrentSaveData->SavedPlayerHealth = 0.0f;
		CurrentSaveData->SavedPlayerMaxHealth = 0.0f;
		CurrentSaveData->SavedSelectedDeckIndex = 0;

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
	if (!CanAccessSaveSlot())
	{
		return;
	}
	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, UserIndex)
		&& !UGameplayStatics::DeleteGameInSlot(SaveSlotName, UserIndex))
	{
		UE_LOG(LogCNF, Error, TEXT("[SaveGameSubsystem] Cannot delete save for reset: %s"), *GetSaveFilePath());
		return;
	}

	bWriteBlocked = false;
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
		if (bWriteBlocked)
		{
			return 0; // 🛡️ 이미 로드 실패/차단된 상태라면 반복 디스크 로드 차단
		}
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
