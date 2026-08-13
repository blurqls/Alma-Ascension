// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_DungeonHUD.h"
#include "UI/Dungeon/CNF_DungeonWidget.h"
#include "UI/Dungeon/CNF_NodeSelectUI.h"
#include "UI/Dungeon/CNF_CardRewardDraft.h"
#include "UI/Dungeon/CNF_StageClearUI.h"
#include "Core/CNF_NodeManager.h"
#include "Character/CNF_PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "CodeNeonForge.h"

ACNF_DungeonHUD::ACNF_DungeonHUD()
{
	static ConstructorHelpers::FClassFinder<UCNF_DungeonWidget> DungeonWidgetFinder(TEXT("/Game/UI/WBP_DungeonWidget"));
	if (DungeonWidgetFinder.Succeeded())
	{
		DungeonWidgetClass = DungeonWidgetFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_NodeSelectUI> NodeSelectFinder(TEXT("/Game/UI/WBP_NodeSelectUI"));
	if (NodeSelectFinder.Succeeded())
	{
		NodeSelectWidgetClass = NodeSelectFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_CardRewardDraft> CardRewardDraftFinder(TEXT("/Game/UI/WBP_CardRewardDraft"));
	if (CardRewardDraftFinder.Succeeded())
	{
		CardRewardDraftClass = CardRewardDraftFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_StageClearUI> StageClearFinder(TEXT("/Game/UI/WBP_StageClearUI"));
	if (StageClearFinder.Succeeded())
	{
		StageClearWidgetClass = StageClearFinder.Class;
	}
}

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

	if (NodeSelectWidgetClass && !NodeSelectWidgetInstance)
	{
		NodeSelectWidgetInstance = CreateWidget<UCNF_NodeSelectUI>(GetOwningPlayerController(), NodeSelectWidgetClass);
		if (NodeSelectWidgetInstance)
		{
			NodeSelectWidgetInstance->AddToViewport(1);
			NodeSelectWidgetInstance->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (CardRewardDraftClass && !CardRewardDraftInstance)
	{
		// 팝업(UCNF_PopupBaseUI) 성격이라 미리 생성만 해두고, 보상이 실제로 준비될 때(HandleRewardReady)
		// AddToViewport 한다. 선택/스킵 시 위젯 스스로 ClosePopup(RemoveFromParent)하므로 인스턴스는 재사용.
		CardRewardDraftInstance = CreateWidget<UCNF_CardRewardDraft>(GetOwningPlayerController(), CardRewardDraftClass);
		if (CardRewardDraftInstance)
		{
			CardRewardDraftInstance->OnCardRewardSelected.AddDynamic(this, &ACNF_DungeonHUD::HandleCardRewardSelected);
			CardRewardDraftInstance->OnCardRewardSkipped.AddDynamic(this, &ACNF_DungeonHUD::HandleCardRewardSkipped);
			UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] CardRewardDraftInstance 생성 및 바인딩 완료"));
		}
		else
		{
			UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] CardRewardDraftInstance 생성 실패 (CreateWidget 실패)"));
		}
	}
	else if (!CardRewardDraftClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] CardRewardDraftClass 미설정 - BP_DungeonHUD에서 WBP_CardRewardDraft 지정 필요"));
	}

	if (StageClearWidgetClass && !StageClearWidgetInstance)
	{
		StageClearWidgetInstance = CreateWidget<UCNF_StageClearUI>(GetOwningPlayerController(), StageClearWidgetClass);
		if (StageClearWidgetInstance)
		{
			StageClearWidgetInstance->AddToViewport(1);
			StageClearWidgetInstance->SetVisibility(ESlateVisibility::Collapsed);
			UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] StageClearWidgetInstance 생성 완료"));
		}
	}
	else if (!StageClearWidgetClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] StageClearWidgetClass 미설정 - BP_DungeonHUD에서 WBP_StageClearUI 지정 필요"));
	}

	// GameMode::BeginPlay 에서 NodeManager 를 스폰하는데, HUD::BeginPlay 와의 실행 순서가
	// 보장되지 않고(특히 클라이언트의 경우 리플리케이트되기까지 시간이 걸림) 약간 지연 후 바인딩한다.
	GetWorldTimerManager().SetTimer(BindNodeManagerTimerHandle, this, &ACNF_DungeonHUD::BindToNodeManager, 0.3f, false);
}

void ACNF_DungeonHUD::BindToNodeManager()
{
	ACNF_NodeManager* NodeManager = Cast<ACNF_NodeManager>(
		UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_NodeManager::StaticClass()));

	if (!NodeManager)
	{
		// 아직 스폰/리플리케이트 전이면 조금 더 기다렸다가 재시도
		GetWorldTimerManager().SetTimer(BindNodeManagerTimerHandle, this, &ACNF_DungeonHUD::BindToNodeManager, 0.3f, false);
		return;
	}

	if (NodeSelectWidgetInstance)
	{
		NodeManager->OnNodeOptionsReady.AddDynamic(NodeSelectWidgetInstance, &UCNF_NodeSelectUI::HandleNodeOptionsReady);
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] BindToNodeManager: NodeSelectWidgetInstance가 null - NodeSelectWidgetClass 미설정 가능성"));
	}

	NodeManager->OnRewardReady.AddDynamic(this, &ACNF_DungeonHUD::HandleRewardReady);

	if (StageClearWidgetInstance)
	{
		NodeManager->OnStageCleared.AddDynamic(StageClearWidgetInstance, &UCNF_StageClearUI::HandleStageCleared);
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] BindToNodeManager: StageClearWidgetInstance가 null - StageClearWidgetClass 미설정 가능성"));
	}

	UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] BindToNodeManager 완료: %s"), *NodeManager->GetName());
}

void ACNF_DungeonHUD::HandleRewardReady(FCNF_BattleReward Reward)
{
	UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] HandleRewardReady 수신: Gold=%d, 카드후보=%d장, CardRewardDraftInstance=%s"),
		Reward.GoldReward, Reward.CardDraftOptions.Num(), CardRewardDraftInstance ? TEXT("OK") : TEXT("null"));

	// 빈 보상(GoldReward=0, CardDraftOptions 비어있음)은 "확정 완료 - UI 닫기" 신호.
	// CardRewardDraft 는 SelectCard/Skip 시 스스로 ClosePopup 하므로 여기서는 새로 열 때만 처리하면 된다.
	if (!CardRewardDraftInstance)
	{
		UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] HandleRewardReady: CardRewardDraftInstance가 null - BP_DungeonHUD에서 CardRewardDraftClass 지정 필요"));
		return;
	}

	if (Reward.CardDraftOptions.IsEmpty())
	{
		UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] HandleRewardReady: 빈 보상 - UI 닫기 신호로 처리(또는 카드 후보 0장)"));
		return;
	}

	CardRewardDraftInstance->SetupRewardCards(Reward.CardDraftOptions);
	CardRewardDraftInstance->AddToViewport(2);
	UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] CardRewardDraftInstance AddToViewport 완료"));
}

void ACNF_DungeonHUD::HandleCardRewardSelected(FName ChosenCardID)
{
	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayerController()))
	{
		PC->Server_ConfirmRoomReward(ChosenCardID);
	}
}

void ACNF_DungeonHUD::HandleCardRewardSkipped()
{
	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayerController()))
	{
		PC->Server_ConfirmRoomReward(NAME_None);
	}
}
