// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Lobby/CNF_LobbyHUD.h"
#include "UI/Lobby/CNF_LobbyWidget.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"

ACNF_LobbyHUD::ACNF_LobbyHUD()
{
	static ConstructorHelpers::FClassFinder<UCNF_LobbyWidget> LobbyWidgetFinder(TEXT("/Game/UI/WBP_LobbyWidget"));
	if (LobbyWidgetFinder.Succeeded())
	{
		LobbyWidgetClass = LobbyWidgetFinder.Class;
	}
}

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
