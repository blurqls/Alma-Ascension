// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_DungeonHUD.h"
#include "UI/Dungeon/CNF_DungeonWidget.h"
#include "UI/Dungeon/CNF_NodeSelectUI.h"
#include "UI/Dungeon/CNF_CombatRewardScreen.h"
#include "UI/Dungeon/CNF_CardRewardDraft.h"
#include "UI/Dungeon/CNF_StageClearUI.h"
#include "UI/Dungeon/CNF_DungeonStatusBar.h"
#include "Core/CNF_NodeManager.h"
#include "Character/CNF_PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "CodeNeonForge.h"

ACNF_DungeonHUD::ACNF_DungeonHUD()
{
	static ConstructorHelpers::FClassFinder<UCNF_DungeonWidget> DungeonWidgetFinder(TEXT("/Game/UI/Dungeon/WBP_DungeonUI"));
	if (DungeonWidgetFinder.Succeeded())
	{
		DungeonWidgetClass = DungeonWidgetFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_NodeSelectUI> NodeSelectFinder(TEXT("/Game/UI/Dungeon/WBP_NodeSelectUI"));
	if (NodeSelectFinder.Succeeded())
	{
		NodeSelectWidgetClass = NodeSelectFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_CombatRewardScreen> CombatRewardFinder(TEXT("/Game/UI/Dungeon/WBP_CombatRewardScreen"));
	if (CombatRewardFinder.Succeeded())
	{
		CombatRewardScreenClass = CombatRewardFinder.Class;
	}
	else
	{
		CombatRewardScreenClass = UCNF_CombatRewardScreen::StaticClass();
	}

	static ConstructorHelpers::FClassFinder<UCNF_CardRewardDraft> CardRewardDraftFinder(TEXT("/Game/UI/Dungeon/WBP_CardRewardDraft"));
	if (CardRewardDraftFinder.Succeeded())
	{
		CardRewardDraftClass = CardRewardDraftFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_StageClearUI> StageClearFinder(TEXT("/Game/UI/Dungeon/WBP_StageClearUI"));
	if (StageClearFinder.Succeeded())
	{
		StageClearWidgetClass = StageClearFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_DungeonStatusBar> StatusBarFinder(TEXT("/Game/UI/Dungeon/WBP_DungeonStatusBar"));
	if (StatusBarFinder.Succeeded())
	{
		StatusBarWidgetClass = StatusBarFinder.Class;
	}
}

void ACNF_DungeonHUD::BeginPlay()
{
	Super::BeginPlay();

	if (!DungeonWidgetClass)
	{
		DungeonWidgetClass = StaticLoadClass(UCNF_DungeonWidget::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_DungeonUI.WBP_DungeonUI_C"));
	}

	if (DungeonWidgetClass && !DungeonWidgetInstance)
	{
		DungeonWidgetInstance = CreateWidget<UCNF_DungeonWidget>(GetOwningPlayerController(), DungeonWidgetClass);
		if (DungeonWidgetInstance)
		{
			DungeonWidgetInstance->AddToViewport();
		}
	}

	if (!NodeSelectWidgetClass)
	{
		NodeSelectWidgetClass = StaticLoadClass(UCNF_NodeSelectUI::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_NodeSelectUI.WBP_NodeSelectUI_C"));
	}

	if (NodeSelectWidgetClass && !NodeSelectWidgetInstance)
	{
		NodeSelectWidgetInstance = CreateWidget<UCNF_NodeSelectUI>(GetOwningPlayerController(), NodeSelectWidgetClass);
		if (NodeSelectWidgetInstance)
		{
			NodeSelectWidgetInstance->AddToViewport(50);
			NodeSelectWidgetInstance->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (!CombatRewardScreenClass)
	{
		CombatRewardScreenClass = StaticLoadClass(UCNF_CombatRewardScreen::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_CombatRewardScreen.WBP_CombatRewardScreen_C"));
		if (!CombatRewardScreenClass)
		{
			CombatRewardScreenClass = UCNF_CombatRewardScreen::StaticClass();
		}
	}

	if (CombatRewardScreenClass && !CombatRewardScreenInstance)
	{
		CombatRewardScreenInstance = CreateWidget<UCNF_CombatRewardScreen>(GetOwningPlayerController(), CombatRewardScreenClass);
		if (CombatRewardScreenInstance)
		{
			CombatRewardScreenInstance->OnCardDraftRequested.AddDynamic(this, &ACNF_DungeonHUD::HandleCardDraftRequested);
			CombatRewardScreenInstance->OnCombatRewardProceeded.AddDynamic(this, &ACNF_DungeonHUD::HandleCombatRewardProceeded);
			UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] CombatRewardScreenInstance 생성 및 바인딩 완료"));
		}
	}

	if (!CardRewardDraftClass)
	{
		CardRewardDraftClass = StaticLoadClass(UCNF_CardRewardDraft::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_CardRewardDraft.WBP_CardRewardDraft_C"));
	}

	if (CardRewardDraftClass && !CardRewardDraftInstance)
	{
		CardRewardDraftInstance = CreateWidget<UCNF_CardRewardDraft>(GetOwningPlayerController(), CardRewardDraftClass);
		if (CardRewardDraftInstance)
		{
			CardRewardDraftInstance->OnCardRewardSelected.AddDynamic(this, &ACNF_DungeonHUD::HandleCardRewardSelected);
			CardRewardDraftInstance->OnCardRewardSkipped.AddDynamic(this, &ACNF_DungeonHUD::HandleCardRewardSkipped);
			UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] CardRewardDraftInstance 생성 및 바인딩 완료"));
		}
		else
		{
			UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] CardRewardDraftInstance 생성 실패"));
		}
	}

	if (!StageClearWidgetClass)
	{
		StageClearWidgetClass = StaticLoadClass(UCNF_StageClearUI::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_StageClearUI.WBP_StageClearUI_C"));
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

	if (!StatusBarWidgetClass)
	{
		StatusBarWidgetClass = StaticLoadClass(UCNF_DungeonStatusBar::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_DungeonStatusBar.WBP_DungeonStatusBar_C"));
	}

	if (StatusBarWidgetClass && !StatusBarWidgetInstance)
	{
		StatusBarWidgetInstance = CreateWidget<UCNF_DungeonStatusBar>(GetOwningPlayerController(), StatusBarWidgetClass);
		if (StatusBarWidgetInstance)
		{
			StatusBarWidgetInstance->AddToViewport();
			StatusBarWidgetInstance->OnMapButtonClicked.AddUniqueDynamic(this, &ACNF_DungeonHUD::HandleMapButtonClicked);
			UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] StatusBarWidgetInstance 생성 및 바인딩 완료"));
		}
		else
		{
			UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] StatusBarWidgetInstance 생성 실패"));
		}
	}

	// GameMode::BeginPlay 에서 NodeManager 를 스폰하므로 지연 후 바인딩
	GetWorldTimerManager().SetTimer(BindNodeManagerTimerHandle, this, &ACNF_DungeonHUD::BindToNodeManager, 0.3f, false);
}

void ACNF_DungeonHUD::HandleMapButtonClicked()
{
	if (NodeSelectWidgetInstance)
	{
		NodeSelectWidgetInstance->ToggleMapView();
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] HandleMapButtonClicked: NodeSelectWidgetInstance가 null이라 지도를 열 수 없음"));
	}
}

void ACNF_DungeonHUD::BindToNodeManager()
{
	ACNF_NodeManager* NodeManager = Cast<ACNF_NodeManager>(
		UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_NodeManager::StaticClass()));

	if (!NodeManager)
	{
		GetWorldTimerManager().SetTimer(BindNodeManagerTimerHandle, this, &ACNF_DungeonHUD::BindToNodeManager, 0.3f, false);
		return;
	}

	if (!NodeSelectWidgetInstance && NodeSelectWidgetClass)
	{
		NodeSelectWidgetInstance = CreateWidget<UCNF_NodeSelectUI>(GetOwningPlayerController(), NodeSelectWidgetClass);
		if (NodeSelectWidgetInstance)
		{
			NodeSelectWidgetInstance->AddToViewport(50);
			NodeSelectWidgetInstance->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (NodeSelectWidgetInstance)
	{
		NodeManager->OnStageMapReady.RemoveDynamic(NodeSelectWidgetInstance, &UCNF_NodeSelectUI::HandleStageMapReady);
		NodeManager->OnStageMapReady.AddUniqueDynamic(NodeSelectWidgetInstance, &UCNF_NodeSelectUI::HandleStageMapReady);

		NodeManager->OnAwaitingMapSelection.RemoveDynamic(NodeSelectWidgetInstance, &UCNF_NodeSelectUI::HandleAwaitingMapSelection);
		NodeManager->OnAwaitingMapSelection.AddUniqueDynamic(NodeSelectWidgetInstance, &UCNF_NodeSelectUI::HandleAwaitingMapSelection);

		UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] NodeSelectWidgetInstance와 NodeManager->OnStageMapReady/OnAwaitingMapSelection 바인딩 완료"));

		// 따라잡기(catch-up): GameMode::BeginPlay 에서 InitializeRun이 이미 동기적으로 실행되어
		// 지도 생성 + Multicast_OnStageMapReady가 이 바인딩보다 먼저(0.3초 지연 전에) 발사되었을 수
		// 있다. 그 one-shot 이벤트를 놓친 경우를 대비해, 이미 만들어진 지도/대기 상태가 있으면
		// 지금 바로 한 번 수동으로 반영한다.
		if (NodeManager->StageMap.Num() > 0)
		{
			NodeSelectWidgetInstance->HandleStageMapReady(NodeManager->StageMap);
			UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] 바인딩 시점에 이미 생성돼 있던 StageMap을 지도 UI에 즉시 반영(따라잡기)"));

			if (NodeManager->IsAwaitingMapSelection())
			{
				NodeSelectWidgetInstance->HandleAwaitingMapSelection();
				UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] 바인딩 시점에 이미 선택 대기 상태였던 지도 UI를 즉시 표시(따라잡기)"));
			}
		}
	}
	else
	{
		UE_LOG(LogCNF, Error, TEXT("[DungeonHUD] NodeSelectWidgetInstance가 null이라 바인딩 실패!"));
	}

	NodeManager->OnRewardReady.RemoveDynamic(this, &ACNF_DungeonHUD::HandleRewardReady);
	NodeManager->OnRewardReady.AddUniqueDynamic(this, &ACNF_DungeonHUD::HandleRewardReady);

	if (StageClearWidgetInstance)
	{
		NodeManager->OnStageCleared.RemoveDynamic(StageClearWidgetInstance, &UCNF_StageClearUI::HandleStageCleared);
		NodeManager->OnStageCleared.AddUniqueDynamic(StageClearWidgetInstance, &UCNF_StageClearUI::HandleStageCleared);
	}

	UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] BindToNodeManager 완료: %s"), *NodeManager->GetName());
}

void ACNF_DungeonHUD::HandleRewardReady(FCNF_BattleReward Reward)
{
	UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] HandleRewardReady 수신: Gold=%d, 카드후보=%d장"),
		Reward.GoldReward, Reward.CardDraftOptions.Num());

	if (Reward.CardDraftOptions.IsEmpty() && Reward.GoldReward == 0 && !Reward.bHasPotionReward && !Reward.bHasRelicReward)
	{
		UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] HandleRewardReady: 빈 보상 - UI 닫기"));
		return;
	}

	if (!CombatRewardScreenInstance && CombatRewardScreenClass)
	{
		CombatRewardScreenInstance = CreateWidget<UCNF_CombatRewardScreen>(GetOwningPlayerController(), CombatRewardScreenClass);
		if (CombatRewardScreenInstance)
		{
			CombatRewardScreenInstance->OnCardDraftRequested.AddDynamic(this, &ACNF_DungeonHUD::HandleCardDraftRequested);
			CombatRewardScreenInstance->OnCombatRewardProceeded.AddDynamic(this, &ACNF_DungeonHUD::HandleCombatRewardProceeded);
		}
	}

	if (CombatRewardScreenInstance)
	{
		CombatRewardScreenInstance->SetupRewards(Reward);
		CombatRewardScreenInstance->AddToViewport(2);
		UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] CombatRewardScreenInstance AddToViewport 완료"));
	}
	else if (CardRewardDraftInstance)
	{
		CardRewardDraftInstance->SetupRewardCards(Reward.CardDraftOptions);
		CardRewardDraftInstance->AddToViewport(2);
	}
}

void ACNF_DungeonHUD::HandleCardDraftRequested(const TArray<FName>& CardOptions)
{
	if (CardRewardDraftInstance)
	{
		CardRewardDraftInstance->SetupRewardCards(CardOptions);
		CardRewardDraftInstance->AddToViewport(3);
		UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] CardRewardDraftInstance 팝업 완료"));
	}
}

void ACNF_DungeonHUD::HandleCardRewardSelected(FName ChosenCardID)
{
	if (CombatRewardScreenInstance)
	{
		CombatRewardScreenInstance->MarkCardRewardClaimed();
	}
	else
	{
		if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayerController()))
		{
			PC->Server_ConfirmRoomReward(ChosenCardID);
		}
	}
}

void ACNF_DungeonHUD::HandleCardRewardSkipped()
{
	// 스킵 시 보상창의 카드 버튼을 잠그지 않고 유지하여, [PROCEED]를 누르기 전까지 언제든 다시 눌러 카드를 확인할 수 있도록 함
	UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] 카드 보상 선택 스킵됨 ➔ 보상창에서 다시 선택 가능하도록 활성 유지"));
}

void ACNF_DungeonHUD::HandleCombatRewardProceeded()
{
	UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] HandleCombatRewardProceeded: 보상 정리 후 다음 노드로 진행 완료"));
}
