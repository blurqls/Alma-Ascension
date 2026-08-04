// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Dungeon/CNF_DungeonHUD.h"
#include "UI/Dungeon/CNF_DungeonWidget.h"
#include "Blueprint/UserWidget.h"

void ACNF_DungeonHUD::BeginPlay()
{
	Super::BeginPlay();

	if (DungeonWidgetClass && !DungeonWidgetInstance)
	{
		DungeonWidgetInstance = CreateWidget<UCNF_DungeonWidget>(GetOwningPlayerController(), DungeonWidgetClass);
		if (DungeonWidgetInstance)
		{
			DungeonWidgetInstance->AddToViewport();
		}
	}
}

