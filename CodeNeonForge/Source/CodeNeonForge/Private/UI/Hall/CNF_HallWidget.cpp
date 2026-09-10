#include "UI/Hall/CNF_HallWidget.h"
#include "Character/CNF_HallPlayerController.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "Core/CNF_GameInstance.h"
#include "CodeNeonForge.h"

void UCNF_HallWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_DungeonStart)
	{
		Btn_DungeonStart->OnClicked.RemoveDynamic(this, &UCNF_HallWidget::OnDungeonStartClicked);
		Btn_DungeonStart->OnClicked.AddUniqueDynamic(this, &UCNF_HallWidget::OnDungeonStartClicked);
	}

	if (Btn_ResetSave)
	{
		Btn_ResetSave->OnClicked.RemoveDynamic(this, &UCNF_HallWidget::OnResetSaveClicked);
		Btn_ResetSave->OnClicked.AddUniqueDynamic(this, &UCNF_HallWidget::OnResetSaveClicked);
	}
}

void UCNF_HallWidget::NativeDestruct()
{
	if (Btn_DungeonStart)
	{
		Btn_DungeonStart->OnClicked.RemoveAll(this);
	}
	if (Btn_ResetSave)
	{
		Btn_ResetSave->OnClicked.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UCNF_HallWidget::OnDungeonStartClicked()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (ACNF_HallPlayerController* HallPC = Cast<ACNF_HallPlayerController>(PC))
		{
			HallPC->OpenCharacterSelectUI();
			UE_LOG(LogCNF, Log, TEXT("[HallWidget] 던전 입장 버튼 클릭: 캐릭터 선택 UI(WBP_CharacterSelectUI) 팝업"));
			return;
		}
	}

	// 폴백: HallPlayerController를 찾지 못했으면 위젯 직접 로드 팝업
	TSubclassOf<UUserWidget> CharSelectUIClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/Lobby/WBP_CharacterSelectUI.WBP_CharacterSelectUI_C"));
	if (CharSelectUIClass)
	{
		if (UUserWidget* CharSelectWidget = CreateWidget<UUserWidget>(GetOwningPlayer(), CharSelectUIClass))
		{
			CharSelectWidget->AddToViewport(100);
			CharSelectWidget->SetVisibility(ESlateVisibility::Visible);
			UE_LOG(LogCNF, Log, TEXT("[HallWidget] 던전 입장 버튼 클릭: 캐릭터 선택 UI(WBP_CharacterSelectUI) 폴백 팝업 완료"));
		}
	}
}

void UCNF_HallWidget::OnResetSaveClicked()
{
	if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
	{
		GI->ResetAllProgress();
		UE_LOG(LogCNF, Log, TEXT("[HallWidget] 세이브 데이터 초기화 버튼 클릭 - 전체 초기화 완료"));
	}
}
