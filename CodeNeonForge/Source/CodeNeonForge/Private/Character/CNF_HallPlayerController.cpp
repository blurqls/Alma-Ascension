// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/CNF_HallPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

ACNF_HallPlayerController::ACNF_HallPlayerController()
{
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

#if !UE_BUILD_SHIPPING
	if (InputComponent)
	{
		InputComponent->BindKey(DebugToggleKey, IE_Pressed, this, &ACNF_HallPlayerController::ToggleDebugMenu);
	}
#endif
}

void ACNF_HallPlayerController::ToggleDebugMenu()
{
#if !UE_BUILD_SHIPPING
	if (!IsLocalController())
	{
		return;
	}

	if (!DebugCheatMenuInstance || !DebugCheatMenuInstance->IsInViewport())
	{
		if (!DebugCheatMenuInstance)
		{
			if (!DebugCheatMenuClass)
			{
				DebugCheatMenuClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_DebugCheatMenu.WBP_DebugCheatMenu_C"));
			}

			if (DebugCheatMenuClass)
			{
				DebugCheatMenuInstance = CreateWidget<UUserWidget>(this, DebugCheatMenuClass);
			}
		}

		if (DebugCheatMenuInstance)
		{
			if (!DebugCheatMenuInstance->IsInViewport())
			{
				DebugCheatMenuInstance->AddToViewport(999);
			}
			DebugCheatMenuInstance->SetVisibility(ESlateVisibility::Visible);
			UE_LOG(LogCNF, Log, TEXT("[HallPlayerController] 디버그 메뉴 표시 (Z-Order: 999)"));
		}
	}
	else
	{
		if (DebugCheatMenuInstance->IsVisible())
		{
			DebugCheatMenuInstance->SetVisibility(ESlateVisibility::Collapsed);
			DebugCheatMenuInstance->RemoveFromParent();
			FInputModeGameAndUI InputMode;
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			InputMode.SetHideCursorDuringCapture(false);
			SetInputMode(InputMode);
			bShowMouseCursor = true;
			UE_LOG(LogCNF, Log, TEXT("[HallPlayerController] 디버그 메뉴 숨김 및 제거"));
		}
		else
		{
			DebugCheatMenuInstance->SetVisibility(ESlateVisibility::Visible);
			UE_LOG(LogCNF, Log, TEXT("[HallPlayerController] 디버그 메뉴 표시"));
		}
	}
#endif
}

void ACNF_HallPlayerController::OpenCharacterSelectUI()
{
	if (!CharacterSelectUIClass)
	{
		CharacterSelectUIClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/Lobby/WBP_CharacterSelectUI.WBP_CharacterSelectUI_C"));
		if (!CharacterSelectUIClass)
		{
			CharacterSelectUIClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_CharacterSelectUI.WBP_CharacterSelectUI_C"));
		}
		if (!CharacterSelectUIClass)
		{
			CharacterSelectUIClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/Hall/WBP_CharacterSelectUI.WBP_CharacterSelectUI_C"));
		}
	}

	if (CharacterSelectUIClass)
	{
		UUserWidget* CharSelectWidget = CreateWidget<UUserWidget>(this, CharacterSelectUIClass);
		if (CharSelectWidget)
		{
			CharSelectWidget->AddToViewport(500);
			CharSelectWidget->SetVisibility(ESlateVisibility::Visible);

			FInputModeGameAndUI InputMode;
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			InputMode.SetHideCursorDuringCapture(false);
			SetInputMode(InputMode);
			bShowMouseCursor = true;

			UE_LOG(LogCNF, Log, TEXT("[HallPlayerController] 캐릭터 선택 화면(WBP_CharacterSelectUI) 표시 완료 (Z-Order: 500)"));
		}
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[HallPlayerController] CharacterSelectUIClass 클래스를 로드하지 못했습니다."));
	}
}
