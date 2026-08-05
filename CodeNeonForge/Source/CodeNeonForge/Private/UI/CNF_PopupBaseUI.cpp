// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/CNF_PopupBaseUI.h"
#include "GameFramework/PlayerController.h"
#include "Input/Reply.h"

void UCNF_PopupBaseUI::NativeConstruct()
{
	Super::NativeConstruct();
	
	SetIsFocusable(true);
	
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(this->TakeWidget()); // 포커스를 이 위젯으로 고정
		PC->SetInputMode(InputMode);
	}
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
	RemoveFromParent();
	
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		FInputModeGameAndUI InputMode;
		PC->SetInputMode(InputMode);
	}
}
