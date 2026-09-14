// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Lobby/CNF_LobbyHUD.h"
#include "UI/Lobby/CNF_LobbyWidget.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

ACNF_LobbyHUD::ACNF_LobbyHUD()
{
	static ConstructorHelpers::FClassFinder<UCNF_LobbyWidget> LobbyWidgetFinder(TEXT("/Game/UI/Lobby/WBP_LobbyWidget"));
	if (LobbyWidgetFinder.Succeeded())
	{
		LobbyWidgetClass = LobbyWidgetFinder.Class;
	}
}

void ACNF_LobbyHUD::BeginPlay()
{
	Super::BeginPlay();

	if (!LobbyWidgetClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[LobbyHUD] LobbyWidgetClass is null! Check BP_LobbyHUD."));
		return;
	}

	if (!LobbyWidgetInstance)
	{
		LobbyWidgetInstance = CreateWidget<UCNF_LobbyWidget>(GetOwningPlayerController(), LobbyWidgetClass);
		if (LobbyWidgetInstance)
		{
			LobbyWidgetInstance->AddToViewport(ZOrder_LobbyWidget);
		}
	}
}
