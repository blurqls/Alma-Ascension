// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Lobby/CNF_LobbyWidget.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

UCNF_LobbyWidget::UCNF_LobbyWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FClassFinder<UUserWidget> CodexFinder(TEXT("/Game/UI/WBP_Codex"));
	if (CodexFinder.Succeeded())
	{
		CodexUIClass = CodexFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> SettingFinder(TEXT("/Game/UI/WBP_OptionsMenu"));
	if (SettingFinder.Succeeded())
	{
		SettingUIClass = SettingFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> CharacterFinder(TEXT("/Game/UI/WBP_CharacterSelect"));
	if (CharacterFinder.Succeeded())
	{
		CharacterUIClass = CharacterFinder.Class;
	}
}

void UCNF_LobbyWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 각 버튼이 유효한지 확인 후 클릭 이벤트 델리게이트 바인딩
	if (Btn_GameStart)
	{
		Btn_GameStart->OnClicked.RemoveDynamic(this, &UCNF_LobbyWidget::OnGameStartClicked);
		Btn_GameStart->OnClicked.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnGameStartClicked);
	}
    
	if (Btn_Codex)
	{
		Btn_Codex->OnClicked.RemoveDynamic(this, &UCNF_LobbyWidget::OnCodexClicked);
		Btn_Codex->OnClicked.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnCodexClicked);
	}
    
	if (Btn_Character)
	{
		Btn_Character->OnClicked.RemoveDynamic(this, &UCNF_LobbyWidget::OnCharacterClicked);
		Btn_Character->OnClicked.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnCharacterClicked);
	}
    
	if (Btn_Setting)
	{
		Btn_Setting->OnClicked.RemoveDynamic(this, &UCNF_LobbyWidget::OnSettingClicked);
		Btn_Setting->OnClicked.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnSettingClicked);
	}
    
	if (Btn_Exit)
	{
		Btn_Exit->OnClicked.RemoveDynamic(this, &UCNF_LobbyWidget::OnExitClicked);
		Btn_Exit->OnClicked.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnExitClicked);
	}
}

void UCNF_LobbyWidget::OnGameStartClicked()
{
	// Hall 레벨(마을/스테이징 허브)로 전환
	UGameplayStatics::OpenLevel(this, TEXT("Hall"));
}

void UCNF_LobbyWidget::OnCodexClicked()
{
	ShowUI(CodexUIClass, CodexUIInstance);
}

void UCNF_LobbyWidget::OnCharacterClicked()
{
	ShowUI(CharacterUIClass, CharacterUIInstance);
}

void UCNF_LobbyWidget::OnSettingClicked()
{
	ShowUI(SettingUIClass, SettingUIInstance);
}

void UCNF_LobbyWidget::OnExitClicked()
{
	if (APlayerController* PlayerController = GetWorld()->GetFirstPlayerController())
	{
		PlayerController->ConsoleCommand(TEXT("quit"));
	}
}

void UCNF_LobbyWidget::ShowUI(TSubclassOf<UUserWidget> UIClass, UUserWidget*& UIInstance)
{
	if (!UIClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("UI 클래스가 등록되지 않았습니다! 블루프린트를 확인하세요."));
		return;
	}
	
	if (!UIInstance)
	{
		UIInstance = CreateWidget<UUserWidget>(GetWorld(), UIClass);
	}
	
	if (UIInstance && !UIInstance->IsInViewport())
	{
		UIInstance->AddToViewport(10); 
	}
}
