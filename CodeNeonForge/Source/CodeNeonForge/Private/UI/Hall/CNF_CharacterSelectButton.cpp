#include "UI/Hall/CNF_CharacterSelectButton.h"
#include "Data/CNF_CharacterDataRow.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"

void UCNF_CharacterSelectButton::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Select)
	{
		Btn_Select->OnClicked.RemoveDynamic(this, &UCNF_CharacterSelectButton::HandleClicked);
		Btn_Select->OnClicked.AddUniqueDynamic(this, &UCNF_CharacterSelectButton::HandleClicked);
	}

	SetSelected(bIsSelected);
}

void UCNF_CharacterSelectButton::InitializeButton(FName InCharacterID, const FCNF_CharacterDataRow& InRow)
{
	CharacterID = InCharacterID;

	if (Image_Portrait)
	{
		if (!InRow.PortraitTexture.IsNull())
		{
			if (UTexture2D* Tex = InRow.PortraitTexture.LoadSynchronous())
			{
				Image_Portrait->SetBrushFromTexture(Tex, false);
				Image_Portrait->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
		}
		else
		{
			Image_Portrait->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UCNF_CharacterSelectButton::SetSelected(bool bInSelected)
{
	bIsSelected = bInSelected;

	if (!Image_SelectionBorder)
	{
		return;
	}

	UTexture2D* BorderTex = bIsSelected ? SelectedBorderTexture : NormalBorderTexture;
	if (BorderTex)
	{
		Image_SelectionBorder->SetBrushFromTexture(BorderTex, false);
		Image_SelectionBorder->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		Image_SelectionBorder->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UCNF_CharacterSelectButton::HandleClicked()
{
	OnCharacterSelectButtonClicked.Broadcast(CharacterID);
}
