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

	// 게임 론칭 시 기본 회차 세션 초기화
	CurrentBabelFloor = 1;
	AscensionLevel    = 0;
	PlayerGold        = 100;
	MasterDeckCardIDs.Empty();
	AcquiredRelicIDs.Empty();

	UE_LOG(LogCNF, Log, TEXT("[GameInstance] Init: DeckList=%d개"), DeckList.Num());

	// 기본 0번 스타팅 덱 선택 주입
	if (!DeckList.IsEmpty())
	{
		SelectDeck(0);
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameInstance] Init: DeckList가 비어있음 - BP_GameInstance에서 덱을 설정했는지 확인"));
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

	// 사망 후 스타팅 덱(0번) 재선택 주입
	if (!DeckList.IsEmpty())
	{
		SelectDeck(0);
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
// LoadSession
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::LoadSession()
{
	// SaveGameSubsystem::Initialize() 에서 LoadGameFromSlot() 자동 호출됨
	ensureMsgf(GetSubsystem<UCNF_SaveGameSubsystem>() != nullptr,
		TEXT("CNF_GameInstance::LoadSession: SaveGameSubsystem을 찾을 수 없습니다."));
}
