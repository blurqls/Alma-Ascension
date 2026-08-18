// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_GameInstance.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "CodeNeonForge.h"

// ─────────────────────────────────────────────────────────────────────────────
// Init
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::Init()
{
	Super::Init();

	const UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>();
	const UCNF_SaveGame* SaveData = SaveSub ? SaveSub->CurrentSaveData : nullptr;
	const bool bResumeSavedRun = SaveData && SaveData->bHasSavedRun;

	if (bResumeSavedRun)
	{
		// 이전에 "저장 후 Hall 복귀"로 남겨둔 진행 중인 런을 그대로 이어서 시작
		CurrentBabelFloor  = SaveData->SavedBabelFloor;
		AscensionLevel     = SaveData->SavedAscensionLevel;
		PlayerGold         = SaveData->SavedGold;
		MasterDeckCardIDs  = SaveData->SavedMasterDeckCardIDs;
		AcquiredRelicIDs   = SaveData->SavedAcquiredRelicIDs;
		AcquiredPotionIDs  = SaveData->SavedAcquiredPotionIDs;
		SelectedDeckIndex  = SaveData->SavedSelectedDeckIndex;

		UE_LOG(LogCNF, Log, TEXT("[GameInstance] Init: 저장된 런 이어서 시작 (BabelFloor=%d, Gold=%d, Potions=%d)"),
			CurrentBabelFloor, PlayerGold, AcquiredPotionIDs.Num());
	}
	else
	{
		// 게임 론칭 시 기본 회차 세션 초기화
		CurrentBabelFloor = 1;
		AscensionLevel    = 0;
		PlayerGold        = 100;
		MasterDeckCardIDs.Empty();
		AcquiredRelicIDs.Empty();
		AcquiredPotionIDs.Empty();
	}

	UE_LOG(LogCNF, Log, TEXT("[GameInstance] Init: DeckList=%d개"), DeckList.Num());

	if (DeckList.IsEmpty())
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameInstance] Init: DeckList가 비어있음 - BP_GameInstance에서 덱을 설정했는지 확인"));
	}
	else if (!bResumeSavedRun)
	{
		// 새 회차인 경우에만 기본 0번 스타팅 덱 선택 주입 (저장된 런은 MasterDeckCardIDs 를 그대로 유지)
		SelectDeck(0);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// ResetSession
// ─────────────────────────────────────────────────────────────────────────────
bool UCNF_GameInstance::SelectDeck(int32 DeckIndex)
{
	if (!DeckList.IsValidIndex(DeckIndex))
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameInstance] SelectDeck(%d) 실패: 유효하지 않은 인덱스 (DeckList=%d개)"), DeckIndex, DeckList.Num());
		return false;
	}

	SelectedDeckIndex = DeckIndex;

	MasterDeckCardIDs.Empty();
	for (const FDataTableRowHandle& Handle : DeckList[DeckIndex].CardHandles)
	{
		if (!Handle.RowName.IsNone())
		{
			MasterDeckCardIDs.Add(Handle.RowName);
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[GameInstance] SelectDeck(%d) 성공: 덱명=%s, 카드=%d장"),
		DeckIndex, *DeckList[DeckIndex].DeckName.ToString(), MasterDeckCardIDs.Num());
	return true;
}

void UCNF_GameInstance::SaveCurrentDeckAsNewPreset(FName NewDeckName)
{
	if (MasterDeckCardIDs.IsEmpty())
	{
		return;
	}

	// 원본 덱의 첫 핸들에서 DataTable 참조 복사 (TObjectPtr 간 직접 대입으로 const 변환 없음)
	const FDataTableRowHandle* SourceHandle = nullptr;
	if (DeckList.IsValidIndex(SelectedDeckIndex) && !DeckList[SelectedDeckIndex].CardHandles.IsEmpty())
	{
		SourceHandle = &DeckList[SelectedDeckIndex].CardHandles[0];
	}

	FCNF_DeckSaveData NewPreset;
	NewPreset.DeckName = NewDeckName;

	for (const FName& CardID : MasterDeckCardIDs)
	{
		FDataTableRowHandle Handle;
		Handle.RowName = CardID;
		if (SourceHandle)
		{
			Handle.DataTable = SourceHandle->DataTable;
		}
		NewPreset.CardHandles.Add(Handle);
	}

	DeckList.Add(NewPreset);
}

void UCNF_GameInstance::AddCardToDeck(FName CardID)
{
	if (!CardID.IsNone())
	{
		MasterDeckCardIDs.Add(CardID);

		// 아카식 도감(Codex) 자동 해금 연동
		if (UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>())
		{
			SaveSub->UnlockCodexItem(CardID, FName(TEXT("Card")));
		}
	}
}

void UCNF_GameInstance::ResetSession()
{
	UE_LOG(LogCNF, Log, TEXT("[GameInstance] ResetSession: 세션 초기화 (BabelFloor=%d, Gold=%d)"), CurrentBabelFloor, PlayerGold);

	// 플레이어 사망 시 회차 초기화. AscensionLevel 은 해금 상태이므로 유지.
	CurrentBabelFloor = 1;
	PlayerGold        = 100;
	MasterDeckCardIDs.Empty();
	AcquiredRelicIDs.Empty();
	AcquiredPotionIDs.Empty();

	// 사망 후 스타팅 덱(0번) 재선택 주입
	if (!DeckList.IsEmpty())
	{
		SelectDeck(0);
	}

	// 사망은 진행 중이던 런 체크포인트를 무효화한다
	if (UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>())
	{
		SaveSub->ClearRunProgress();
	}

	SaveSession();
}

// ─────────────────────────────────────────────────────────────────────────────
// SaveSession
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::SaveSession()
{
	if (UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>())
	{
		SaveSub->UpdateHighestRecord(CurrentBabelFloor, 0, AscensionLevel);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// SaveRunProgress
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::SaveRunProgress()
{
	if (UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>())
	{
		SaveSub->UpdateHighestRecord(CurrentBabelFloor, 0, AscensionLevel);
		SaveSub->SaveRunProgress(CurrentBabelFloor, AscensionLevel, PlayerGold, MasterDeckCardIDs, AcquiredRelicIDs, AcquiredPotionIDs, SelectedDeckIndex);

		UE_LOG(LogCNF, Log, TEXT("[GameInstance] SaveRunProgress: BabelFloor=%d 저장 완료 (Potions=%d)"), CurrentBabelFloor, AcquiredPotionIDs.Num());
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// LoadSession
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::LoadSession()
{
	// SaveGameSubsystem::Initialize() 에서 LoadGameFromSlot() 자동 호출됨
	ensureMsgf(GetSubsystem<UCNF_SaveGameSubsystem>() != nullptr,
		TEXT("CNF_GameInstance::LoadSession: SaveGameSubsystem을 찾을 수 없습니다."));
}

// ─────────────────────────────────────────────────────────────────────────────
// ResetAllProgress
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::ResetAllProgress()
{
	UE_LOG(LogCNF, Log, TEXT("[GameInstance] ResetAllProgress: 세이브 파일 및 현재 세션 전체 초기화"));

	if (UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>())
	{
		SaveSub->ResetSaveData();
	}

	CurrentBabelFloor = 1;
	AscensionLevel    = 0;
	PlayerGold        = 100;
	MasterDeckCardIDs.Empty();
	AcquiredRelicIDs.Empty();
	AcquiredPotionIDs.Empty();

	if (!DeckList.IsEmpty())
	{
		SelectDeck(0);
	}
}
