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

	// 1. 던전 메인 전투/손패 UI (WBP_DungeonUI)
	if (DungeonWidgetClass)
	{
		if (!DungeonWidgetInstance)
		{
			DungeonWidgetInstance = CreateWidget<UCNF_DungeonWidget>(GetOwningPlayerController(), DungeonWidgetClass);
			if (DungeonWidgetInstance)
			{
				DungeonWidgetInstance->AddToViewport(ZOrder_MainDungeon);
				UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] DungeonWidgetInstance 생성 및 뷰포트 추가 완료"));
			}
		}
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] DungeonWidgetClass가 null입니다. BP_DungeonHUD에서 지정해주세요."));
	}

	// 2. 2~9층 노드 3택 지도 UI (WBP_NodeSelectUI)
	if (NodeSelectWidgetClass)
	{
		GetOrCreateNodeSelectWidget();
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] NodeSelectWidgetClass가 null입니다. BP_DungeonHUD에서 지정해주세요."));
	}

	// 3. 전투 승리 전리품 보상 화면 (WBP_CombatRewardScreen)
	if (!CombatRewardScreenClass)
	{
		CombatRewardScreenClass = UCNF_CombatRewardScreen::StaticClass();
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

	// 4. 카드 보상 3장 드래프트 UI (WBP_CardRewardDraft)
	if (CardRewardDraftClass)
	{
		if (!CardRewardDraftInstance)
		{
			CardRewardDraftInstance = CreateWidget<UCNF_CardRewardDraft>(GetOwningPlayerController(), CardRewardDraftClass);
			if (CardRewardDraftInstance)
			{
				CardRewardDraftInstance->OnCardRewardSelected.AddDynamic(this, &ACNF_DungeonHUD::HandleCardRewardSelected);
				CardRewardDraftInstance->OnCardRewardSkipped.AddDynamic(this, &ACNF_DungeonHUD::HandleCardRewardSkipped);
				UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] CardRewardDraftInstance 생성 및 바인딩 완료"));
			}
		}
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] CardRewardDraftClass가 null입니다. BP_DungeonHUD에서 지정해주세요."));
	}

	// 5. 스테이지(10층) 보스 클리어 후 2택 UI (WBP_StageClearUI)
	if (StageClearWidgetClass)
	{
		if (!StageClearWidgetInstance)
		{
			StageClearWidgetInstance = CreateWidget<UCNF_StageClearUI>(GetOwningPlayerController(), StageClearWidgetClass);
			if (StageClearWidgetInstance)
			{
				StageClearWidgetInstance->AddToViewport(ZOrder_StageClear);
				StageClearWidgetInstance->SetVisibility(ESlateVisibility::Collapsed);
				UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] StageClearWidgetInstance 생성 완료 (ZOrder=%d)"), ZOrder_StageClear);
			}
		}
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] StageClearWidgetClass가 null입니다. BP_DungeonHUD에서 지정해주세요."));
	}

	// 6. 던전 상시 상단 상태바 (WBP_DungeonStatusBar)
	if (StatusBarWidgetClass)
	{
		if (!StatusBarWidgetInstance)
		{
			StatusBarWidgetInstance = CreateWidget<UCNF_DungeonStatusBar>(GetOwningPlayerController(), StatusBarWidgetClass);
			if (StatusBarWidgetInstance)
			{
				StatusBarWidgetInstance->AddToViewport(ZOrder_StatusBar);
				StatusBarWidgetInstance->OnMapButtonClicked.AddUniqueDynamic(this, &ACNF_DungeonHUD::HandleMapButtonClicked);
				UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] StatusBarWidgetInstance 생성 및 바인딩 완료"));
			}
		}
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[DungeonHUD] StatusBarWidgetClass가 null입니다. BP_DungeonHUD에서 지정해주세요."));
	}

	// GameMode::BeginPlay 에서 NodeManager 를 스폰하므로 지연 후 바인딩
	GetWorldTimerManager().SetTimer(BindNodeManagerTimerHandle, this, &ACNF_DungeonHUD::BindToNodeManager, NodeManagerBindRetryInterval, false);
}

void ACNF_DungeonHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(BindNodeManagerTimerHandle);

	if (ACNF_NodeManager* NodeManager = ACNF_NodeManager::Get(this))
	{
		NodeManager->OnRewardReady.RemoveDynamic(this, &ACNF_DungeonHUD::HandleRewardReady);
		if (NodeSelectWidgetInstance)
		{
			NodeManager->OnStageMapReady.RemoveDynamic(NodeSelectWidgetInstance, &UCNF_NodeSelectUI::HandleStageMapReady);
			NodeManager->OnAwaitingMapSelection.RemoveDynamic(NodeSelectWidgetInstance, &UCNF_NodeSelectUI::HandleAwaitingMapSelection);
		}
		if (StageClearWidgetInstance)
		{
			NodeManager->OnStageCleared.RemoveDynamic(StageClearWidgetInstance, &UCNF_StageClearUI::HandleStageCleared);
		}
	}

	if (StatusBarWidgetInstance)
	{
		StatusBarWidgetInstance->OnMapButtonClicked.RemoveDynamic(this, &ACNF_DungeonHUD::HandleMapButtonClicked);
	}

	if (CombatRewardScreenInstance)
	{
		CombatRewardScreenInstance->OnCardDraftRequested.RemoveDynamic(this, &ACNF_DungeonHUD::HandleCardDraftRequested);
		CombatRewardScreenInstance->OnCombatRewardProceeded.RemoveDynamic(this, &ACNF_DungeonHUD::HandleCombatRewardProceeded);
	}

	if (CardRewardDraftInstance)
	{
		CardRewardDraftInstance->OnCardRewardSelected.RemoveDynamic(this, &ACNF_DungeonHUD::HandleCardRewardSelected);
		CardRewardDraftInstance->OnCardRewardSkipped.RemoveDynamic(this, &ACNF_DungeonHUD::HandleCardRewardSkipped);
	}

	Super::EndPlay(EndPlayReason);
}

UCNF_NodeSelectUI* ACNF_DungeonHUD::GetOrCreateNodeSelectWidget()
{
	if (!NodeSelectWidgetInstance && NodeSelectWidgetClass)
	{
		NodeSelectWidgetInstance = CreateWidget<UCNF_NodeSelectUI>(GetOwningPlayerController(), NodeSelectWidgetClass);
		if (NodeSelectWidgetInstance)
		{
			NodeSelectWidgetInstance->AddToViewport(ZOrder_NodeSelect);
			NodeSelectWidgetInstance->SetVisibility(ESlateVisibility::Collapsed);
			UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] NodeSelectWidgetInstance 생성 완료 (ZOrder=%d)"), ZOrder_NodeSelect);
		}
	}
	return NodeSelectWidgetInstance;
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
	ACNF_NodeManager* NodeManager = ACNF_NodeManager::Get(this);

	if (!NodeManager)
	{
		GetWorldTimerManager().SetTimer(BindNodeManagerTimerHandle, this, &ACNF_DungeonHUD::BindToNodeManager, NodeManagerBindRetryInterval, false);
		return;
	}

	GetOrCreateNodeSelectWidget();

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
		if (!CombatRewardScreenInstance->IsInViewport())
		{
			CombatRewardScreenInstance->AddToViewport(ZOrder_CombatReward);
		}
		UE_LOG(LogCNF, Log, TEXT("[DungeonHUD] CombatRewardScreenInstance AddToViewport 완료"));
	}
	else if (CardRewardDraftInstance)
	{
		CardRewardDraftInstance->SetupRewardCards(Reward.CardDraftOptions);
		if (!CardRewardDraftInstance->IsInViewport())
		{
			CardRewardDraftInstance->AddToViewport(ZOrder_CombatReward);
		}
	}
}

void ACNF_DungeonHUD::HandleCardDraftRequested(const TArray<FName>& CardOptions)
{
	if (CardRewardDraftInstance)
	{
		CardRewardDraftInstance->SetupRewardCards(CardOptions);
		if (!CardRewardDraftInstance->IsInViewport())
		{
			CardRewardDraftInstance->AddToViewport(ZOrder_CardDraft);
		}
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
