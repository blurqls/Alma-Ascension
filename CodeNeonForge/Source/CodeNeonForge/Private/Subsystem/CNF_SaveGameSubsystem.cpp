// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Kismet/GameplayStatics.h"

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
