// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/CNF_HallPlayerController.h"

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
