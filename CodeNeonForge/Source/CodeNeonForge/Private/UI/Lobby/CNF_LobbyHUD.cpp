// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Lobby/CNF_LobbyHUD.h"
#include "UI/Lobby/CNF_LobbyWidget.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"

ACNF_LobbyHUD::ACNF_LobbyHUD()
{
}

void ACNF_LobbyHUD::BeginPlay()
{
	Super::BeginPlay();

	if (!LobbyWidgetClass)
	{
		LobbyWidgetClass = StaticLoadClass(UCNF_LobbyWidget::StaticClass(), nullptr, TEXT("/Game/UI/Lobby/WBP_LobbyWidget.WBP_LobbyWidget_C"));
		if (!LobbyWidgetClass)
		{
			LobbyWidgetClass = StaticLoadClass(UCNF_LobbyWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_LobbyWidget.WBP_LobbyWidget_C"));
		}
	}

	if (LobbyWidgetClass && !LobbyWidgetInstance)
	{
		LobbyWidgetInstance = CreateWidget<UCNF_LobbyWidget>(GetOwningPlayerController(), LobbyWidgetClass);
		if (LobbyWidgetInstance)
		{
			LobbyWidgetInstance->AddToViewport();
		}
	}
}
