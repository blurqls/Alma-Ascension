// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_GameInstance.h"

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

	// 기본 0번 스타팅 덱 선택 주입
	if (!DeckList.IsEmpty())
	{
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
	return true;
}

void UCNF_GameInstance::SaveCurrentDeckAsNewPreset(FName NewDeckName)
{
	if (MasterDeckCardIDs.IsEmpty())
	{
		return;
	}

	FCNF_DeckSaveData NewPreset;
	NewPreset.DeckName = NewDeckName;

	for (const FName& CardID : MasterDeckCardIDs)
	{
		FDataTableRowHandle Handle;
		Handle.RowName = CardID;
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
	// 플레이어 사망 시 회차 초기화. AscensionLevel 은 해금 상태이므로 유지.
	CurrentBabelFloor = 1;
	PlayerGold        = 100;
	MasterDeckCardIDs.Empty();
	AcquiredRelicIDs.Empty();

	SaveSession();
}

// ─────────────────────────────────────────────────────────────────────────────
// SaveSession
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::SaveSession()
{
	// TODO: UCNF_SaveGameSubsystem 연동 후 세션 데이터 주입 및 CNF_LocalPlayerData.sav 기록
}

// ─────────────────────────────────────────────────────────────────────────────
// LoadSession
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::LoadSession()
{
	// TODO: UCNF_SaveGameSubsystem 연동 후 CNF_LocalPlayerData.sav 에서 세션 데이터 복원
}
