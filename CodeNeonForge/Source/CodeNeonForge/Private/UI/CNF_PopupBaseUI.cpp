// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/CNF_PopupBaseUI.h"
#include "GameFramework/PlayerController.h"
#include "Input/Reply.h"

void UCNF_PopupBaseUI::NativeConstruct()
{
	Super::NativeConstruct();
	
	SetIsFocusable(true);
	
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		FInputModeUIOnly InputMode;
		if (TSharedPtr<SWidget> CachedWidget = GetCachedWidget())
		{
			InputMode.SetWidgetToFocus(CachedWidget.ToSharedRef());
		}
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}
}

void UCNF_PopupBaseUI::NativeDestruct()
{
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}

	Super::NativeDestruct();
}

FReply UCNF_PopupBaseUI::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		ClosePopup();
		
		return FReply::Handled(); 
	}
	
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCNF_PopupBaseUI::ClosePopup()
{
	if (IsInViewport() || GetParent() != nullptr)
	{
		RemoveFromParent();
	}
	
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		FInputModeGameAndUI InputMode;
		PC->SetInputMode(InputMode);
	}
}
