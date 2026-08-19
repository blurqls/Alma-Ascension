// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Hall/CNF_HallWidget.h"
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

void UCNF_HallWidget::OnDungeonStartClicked()
{
	// Dungeon 레벨로 전환
	UGameplayStatics::OpenLevel(this, TEXT("Dungeon"));
}

void UCNF_HallWidget::OnResetSaveClicked()
{
	if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
	{
		GI->ResetAllProgress();
		UE_LOG(LogCNF, Log, TEXT("[HallWidget] 세이브 데이터 초기화 버튼 클릭 - 전체 초기화 완료"));
	}
}
