// Fill out your copyright notice in the Description page of Project Settings.

#include "Data/CNF_SFXEditorLibrary.h"
#include "Data/CNF_MonsterDataRow.h"
#include "Character/Anim/CNF_AnimNotify_PlaySFX.h"
#include "AnimSequences/PaperZDAnimSequence.h"
#include "Engine/DataTable.h"
#include "Sound/SoundBase.h"

bool UCNF_SFXEditorLibrary::SetSequenceSFX(UPaperZDAnimSequence* Sequence, USoundBase* Sound, float Time)
{
#if WITH_EDITOR
	if (!Sequence || !Sound)
	{
		return false;
	}

	Sequence->Modify();

	for (UPaperZDAnimNotify_Base* Notify : TArray<UPaperZDAnimNotify_Base*>(Sequence->GetAnimNotifies()))
	{
		if (Notify && Notify->IsA<UCNF_AnimNotify_PlaySFX>())
		{
			Sequence->RemoveNotify(Notify);
		}
	}

	if (Sequence->GetNumTracks() == 0)
	{
		Sequence->CreateTrack();
	}

	Sequence->AddNotifyToTrack(UCNF_AnimNotify_PlaySFX::StaticClass(), 0, NAME_None, Time);

	const TArray<UPaperZDAnimNotify_Base*>& Notifies = Sequence->GetAnimNotifies();
	UCNF_AnimNotify_PlaySFX* Added = Notifies.Num() > 0 ? Cast<UCNF_AnimNotify_PlaySFX>(Notifies.Last()) : nullptr;
	if (!Added)
	{
		return false;
	}

	Added->Sound = Sound;
	Sequence->MarkPackageDirty();
	return true;
#else
	return false;
#endif
}

bool UCNF_SFXEditorLibrary::SetMonsterDeathSFX(UDataTable* MonsterTable, FName RowName, USoundBase* Sound)
{
#if WITH_EDITOR
	if (!MonsterTable)
	{
		return false;
	}

	FCNF_MonsterDataRow* Row = MonsterTable->FindRow<FCNF_MonsterDataRow>(RowName, TEXT("SetMonsterDeathSFX"));
	if (!Row)
	{
		return false;
	}

	MonsterTable->Modify();
	Row->DeathSFX = Sound;
	MonsterTable->MarkPackageDirty();
	return true;
#else
	return false;
#endif
}
