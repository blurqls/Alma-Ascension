// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/CNF_HallPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

ACNF_HallPlayerController::ACNF_HallPlayerController()
{
	static ConstructorHelpers::FClassFinder<UUserWidget> DebugMenuFinder(TEXT("/Game/UI/WBP_DebugCheatMenu"));
	if (DebugMenuFinder.Succeeded())
	{
		DebugCheatMenuClass = DebugMenuFinder.Class;
	}
}

void ACNF_HallPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// WASD/Space로 캐릭터를 조작하면서도, 마우스로 HUD(Btn_DungeonStart 등)를 클릭할 수 있어야 하므로
	// 게임+UI 동시 입력 모드로 설정
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
}

void ACNF_HallPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		InputComponent->BindKey(DebugToggleKey, IE_Pressed, this, &ACNF_HallPlayerController::ToggleDebugMenu);
	}
}

void ACNF_HallPlayerController::ToggleDebugMenu()
{
	if (!IsLocalController())
	{
		return;
	}

	if (!DebugCheatMenuInstance)
	{
		if (DebugCheatMenuClass)
		{
			DebugCheatMenuInstance = CreateWidget<UUserWidget>(this, DebugCheatMenuClass);
			if (DebugCheatMenuInstance)
			{
				DebugCheatMenuInstance->AddToViewport(999);
				UE_LOG(LogCNF, Log, TEXT("[HallPlayerController] 디버그 메뉴 위젯 생성 및 표시 (Z-Order: 999)"));
			}
		}
	}
	else
	{
		if (DebugCheatMenuInstance->IsVisible())
		{
			DebugCheatMenuInstance->SetVisibility(ESlateVisibility::Collapsed);
			UE_LOG(LogCNF, Log, TEXT("[HallPlayerController] 디버그 메뉴 숨김"));
		}
		else
		{
			DebugCheatMenuInstance->SetVisibility(ESlateVisibility::Visible);
			UE_LOG(LogCNF, Log, TEXT("[HallPlayerController] 디버그 메뉴 표시"));
		}
	}
}
