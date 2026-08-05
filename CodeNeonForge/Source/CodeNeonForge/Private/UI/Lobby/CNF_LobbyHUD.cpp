// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Lobby/CNF_LobbyHUD.h"
#include "UI/Lobby/CNF_LobbyWidget.h"
#include "Blueprint/UserWidget.h"

void ACNF_LobbyHUD::BeginPlay()
{
	Super::BeginPlay();

	if (LobbyWidgetClass && !LobbyWidgetInstance)
	{
		LobbyWidgetInstance = CreateWidget<UCNF_LobbyWidget>(GetOwningPlayerController(), LobbyWidgetClass);
		if (LobbyWidgetInstance)
		{
			LobbyWidgetInstance->AddToViewport();
		}
	}
}
