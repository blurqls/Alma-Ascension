// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Hall/CNF_HallHUD.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"

ACNF_HallHUD::ACNF_HallHUD()
{
	static ConstructorHelpers::FClassFinder<UUserWidget> CharSelectFinder(TEXT("/Game/UI/Lobby/WBP_CharacterSelectUI"));
	if (CharSelectFinder.Succeeded())
	{
		CharacterSelectUIClass = CharSelectFinder.Class;
	}
}

void ACNF_HallHUD::BeginPlay()
{
	Super::BeginPlay();

	// Hall 레벨 시작 시 바로 캐릭터 선택 화면을 띄운다.
	ShowCharacterSelectUI();
}

UUserWidget* ACNF_HallHUD::ShowCharacterSelectUI()
{
	if (CharacterSelectUIInstance && CharacterSelectUIInstance->IsInViewport())
	{
		CharacterSelectUIInstance->SetVisibility(ESlateVisibility::Visible);
		return CharacterSelectUIInstance;
	}

	if (!CharacterSelectUIClass)
	{
		return nullptr;
	}

	if (!CharacterSelectUIInstance)
	{
		CharacterSelectUIInstance = CreateWidget<UUserWidget>(GetOwningPlayerController(), CharacterSelectUIClass);
	}

	if (CharacterSelectUIInstance)
	{
		if (!CharacterSelectUIInstance->IsInViewport())
		{
			CharacterSelectUIInstance->AddToViewport(500);
		}
		CharacterSelectUIInstance->SetVisibility(ESlateVisibility::Visible);
	}

	return CharacterSelectUIInstance;
}
