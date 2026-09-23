// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/CNF_HallPlayerController.h"
#include "UI/Hall/CNF_HallHUD.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

ACNF_HallPlayerController::ACNF_HallPlayerController()
{
#if !UE_BUILD_SHIPPING
	static ConstructorHelpers::FClassFinder<UUserWidget> CheatMenuFinder(TEXT("/Game/UI/WBP_DebugCheatMenu"));
	if (CheatMenuFinder.Succeeded())
	{
		DebugCheatMenuClass = CheatMenuFinder.Class;
	}
#endif
}

void ACNF_HallPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// WASD/Space로 캐릭터를 조작하면서도, 마우스로 HUD를 클릭할 수 있어야 하므로
	// 게임+UI 동시 입력 모드로 설정
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	bShowMouseCursor = true;

	// Hall 레벨 시작 시 캐릭터 선택 화면을 띄우는 것은 ACNF_HallHUD::BeginPlay가 담당한다.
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
	ACNF_HallHUD* HallHUD = GetHUD<ACNF_HallHUD>();
	if (!HallHUD)
	{
		UE_LOG(LogCNF, Warning, TEXT("[HallPlayerController] ACNF_HallHUD를 찾지 못해 캐릭터 선택 화면을 표시하지 못했습니다."));
		return;
	}

	if (HallHUD->ShowCharacterSelectUI())
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
		bShowMouseCursor = true;

		UE_LOG(LogCNF, Log, TEXT("[HallPlayerController] 캐릭터 선택 화면(WBP_CharacterSelectUI) 표시 완료 (HallHUD에 등록된 인스턴스 재사용)"));
	}
}
