// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/CNF_RelicPopup.h"
#include "Data/CNF_RelicDataRow.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "CodeNeonForge.h"

void UCNF_RelicPopup::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Confirm)
	{
		Btn_Confirm->OnClicked.RemoveAll(this);
		Btn_Confirm->OnClicked.AddDynamic(this, &UCNF_RelicPopup::OnConfirmButtonClicked);
	}
}

void UCNF_RelicPopup::NativeDestruct()
{
	if (Btn_Confirm)
	{
		Btn_Confirm->OnClicked.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UCNF_RelicPopup::ShowRelic(FName RelicID)
{
	if (!RelicDataTable)
	{
		UE_LOG(LogCNF, Warning, TEXT("[RelicPopup] RelicDataTable이 null입니다."));
		return;
	}

	const FCNF_RelicDataRow* Row = RelicDataTable->FindRow<FCNF_RelicDataRow>(RelicID, TEXT("RelicPopup"));
	if (!Row)
	{
		UE_LOG(LogCNF, Warning, TEXT("[RelicPopup] RelicID '%s'를 DataTable에서 찾을 수 없습니다."), *RelicID.ToString());
		return;
	}

	if (Text_RelicName)
	{
		Text_RelicName->SetText(Row->RelicName);
	}

	if (Text_RelicDescr)
	{
		Text_RelicDescr->SetText(Row->Description);
	}

	if (Img_RelicIcon && !Row->RelicIcon.IsNull())
	{
			if (UTexture2D* Icon = Row->RelicIcon.LoadSynchronous())
			{
					Img_RelicIcon->SetBrushFromTexture(Icon);
			}
	}

	UE_LOG(LogCNF, Log, TEXT("[RelicPopup] 유물 표시: %s"), *RelicID.ToString());
}

void UCNF_RelicPopup::OnConfirmButtonClicked()
{
	OnRelicPopupConfirmed.Broadcast();
	ClosePopup();
}