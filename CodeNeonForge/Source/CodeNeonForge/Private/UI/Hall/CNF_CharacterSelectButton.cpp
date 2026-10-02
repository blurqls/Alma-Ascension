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

	if (BorderTexture)
	{
		Image_SelectionBorder->SetBrushFromTexture(BorderTexture, false);
		Image_SelectionBorder->SetVisibility(ESlateVisibility::HitTestInvisible);

		// 텍스처는 하나만 쓰고, 선택/호버 여부는 명도로 표현한다(목표만 설정 - 실제 밝기 변화는
		// NativeTick의 보간이 부드럽게 처리한다).
		UpdateBorderBrightnessTarget();
	}
	else
	{
		Image_SelectionBorder->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UCNF_CharacterSelectButton::SetAnySiblingHovered(bool bInAnySiblingHovered)
{
	if (bAnySiblingHovered == bInAnySiblingHovered)
	{
		return;
	}

	bAnySiblingHovered = bInAnySiblingHovered;
	UpdateBorderBrightnessTarget();
}

void UCNF_CharacterSelectButton::UpdateBorderBrightnessTarget()
{
	if (bIsHovered)
	{
		// 지금 내가 호버되는 중이면 선택 여부와 상관없이 항상 원본 밝기로 도드라져 보인다.
		TargetBorderBrightness = 1.0f;
	}
	else if (bIsSelected && !bAnySiblingHovered)
	{
		// 선택된 버튼은 평소엔 원본 밝기 그대로, 다른 형제가 호버 중일 때만 일시적으로 어두워진다.
		TargetBorderBrightness = 1.0f;
	}
	else
	{
		TargetBorderBrightness = UnselectedBorderBrightness;
	}
}

void UCNF_CharacterSelectButton::HandleClicked()
{
	OnCharacterSelectButtonClicked.Broadcast(CharacterID);
}

void UCNF_CharacterSelectButton::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	// 목표만 설정 - 실제 확대/들어올림/명도 변화는 NativeTick의 보간이 부드럽게 처리한다.
	TargetHoverScale = HoverScale;
	TargetHoverTranslation = HoverLiftOffset;

	bIsHovered = true;
	UpdateBorderBrightnessTarget();

	// UCNF_CharacterSelectUI가 구독해, 선택된 다른 형제 버튼의 테두리를 일시적으로 어둡게 한다.
	OnCharacterSelectButtonHoverStarted.Broadcast(this);
}

void UCNF_CharacterSelectButton::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	// 목표만 원래대로 되돌림 - 실제 축소/복귀/명도 변화는 NativeTick의 보간이 부드럽게 처리한다.
	TargetHoverScale = FVector2D(1.f, 1.f);
	TargetHoverTranslation = FVector2D::ZeroVector;

	bIsHovered = false;
	UpdateBorderBrightnessTarget();

	OnCharacterSelectButtonHoverEnded.Broadcast(this);
}

void UCNF_CharacterSelectButton::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const bool bScaleDone = CurrentHoverScale.Equals(TargetHoverScale, 0.001f);
	const bool bTranslationDone = CurrentHoverTranslation.Equals(TargetHoverTranslation, 0.1f);
	if (!bScaleDone || !bTranslationDone)
	{
		CurrentHoverScale = FMath::Vector2DInterpTo(CurrentHoverScale, TargetHoverScale, InDeltaTime, HoverInterpSpeed);
		CurrentHoverTranslation = FMath::Vector2DInterpTo(CurrentHoverTranslation, TargetHoverTranslation, InDeltaTime, HoverInterpSpeed);

		SetRenderScale(CurrentHoverScale);
		SetRenderTranslation(CurrentHoverTranslation);
	}

	if (!FMath::IsNearlyEqual(CurrentBorderBrightness, TargetBorderBrightness, 0.01f))
	{
		CurrentBorderBrightness = FMath::FInterpTo(CurrentBorderBrightness, TargetBorderBrightness, InDeltaTime, HoverInterpSpeed);

		if (Image_SelectionBorder)
		{
			Image_SelectionBorder->SetColorAndOpacity(FLinearColor(CurrentBorderBrightness, CurrentBorderBrightness, CurrentBorderBrightness, 1.f));
		}
	}
}
