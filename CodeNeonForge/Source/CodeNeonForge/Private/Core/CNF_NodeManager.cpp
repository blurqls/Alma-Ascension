// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_NodeManager.h"
#include "CodeNeonForge.h"
#include "Core/CNF_GameMode.h"
#include "Core/CNF_GameInstance.h"
#include "Component/CNF_PotionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

ACNF_NodeManager::ACNF_NodeManager()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
}

void ACNF_NodeManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ACNF_NodeManager, StageIndex);
	DOREPLIFETIME(ACNF_NodeManager, FloorInStage);
	DOREPLIFETIME(ACNF_NodeManager, CurrentNodeOptions);
	DOREPLIFETIME(ACNF_NodeManager, PendingRoomReward);
}

void ACNF_NodeManager::Multicast_OnNodeOptionsReady_Implementation(const TArray<FCNF_NodeOption>& InOptions)
{
	OnNodeOptionsReady.Broadcast(InOptions);
}

void ACNF_NodeManager::Multicast_OnStageCleared_Implementation(int32 InClearedStageIndex, bool bInIsFinalStage)
{
	OnStageCleared.Broadcast(InClearedStageIndex, bInIsFinalStage);
}

void ACNF_NodeManager::Multicast_OnRewardReady_Implementation(const FCNF_BattleReward& InReward)
{
	OnRewardReady.Broadcast(InReward);
}

UCNF_GameInstance* ACNF_NodeManager::GetCNFGameInstance() const
{
	return GetWorld() ? Cast<UCNF_GameInstance>(GetWorld()->GetGameInstance()) : nullptr;
}

ACNF_GameMode* ACNF_NodeManager::GetCNFGameMode() const
{
	return GetWorld() ? GetWorld()->GetAuthGameMode<ACNF_GameMode>() : nullptr;
}

// ─────────────────────────────────────────────────────────────────────────────
// InitializeRun
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::InitializeRun(int32 InAbsoluteFloor)
{
	if (!HasAuthority())
	{
		return;
	}

	const int32 AbsoluteFloor = FMath::Max(1, InAbsoluteFloor);

	StageIndex   = (AbsoluteFloor - 1) / FloorsPerStage + 1;
	FloorInStage = (AbsoluteFloor - 1) % FloorsPerStage + 1;

	UE_LOG(LogCNF, Log, TEXT("[NodeManager] InitializeRun: AbsoluteFloor=%d → Stage=%d, Floor=%d/%d"),
		AbsoluteFloor, StageIndex, FloorInStage, FloorsPerStage);

	AdvanceToFloor(FloorInStage);
}

// ─────────────────────────────────────────────────────────────────────────────
// AdvanceToFloor
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::AdvanceToFloor(int32 InFloorInStage)
{
	FloorInStage = InFloorInStage;
	CurrentNodeOptions.Empty();

	if (FloorInStage <= 1)
	{
		UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d Floor=%d: 고정 Combat 노드"), StageIndex, FloorInStage);
		ResolveNode(ECNF_NodeType::Combat);
	}
	else if (FloorInStage >= FloorsPerStage)
	{
		UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d Floor=%d: 고정 Boss 노드"), StageIndex, FloorInStage);
		ResolveNode(ECNF_NodeType::Boss);
	}
	else
	{
		CurrentNodeOptions = GenerateNodeOptions();
		UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d Floor=%d: 3택 선택지 생성 완료, 플레이어 선택 대기"), StageIndex, FloorInStage);
		Multicast_OnNodeOptionsReady(CurrentNodeOptions);
	}

	SyncToGameInstance();
}

// ─────────────────────────────────────────────────────────────────────────────
// GenerateNodeOptions
// Combat/Reward/Event 가중치(CombatNodeChance/RewardNodeChance/EventNodeChance)로 3개를 독립적으로 뽑는다.
// ─────────────────────────────────────────────────────────────────────────────
TArray<FCNF_NodeOption> ACNF_NodeManager::GenerateNodeOptions() const
{
	const ECNF_NodeType Candidates[3] = { ECNF_NodeType::Combat, ECNF_NodeType::Reward, ECNF_NodeType::Event };
	const float Weights[3] = { FMath::Max(0.f, CombatNodeChance), FMath::Max(0.f, RewardNodeChance), FMath::Max(0.f, EventNodeChance) };
	const float TotalWeight = Weights[0] + Weights[1] + Weights[2];

	auto PickWeighted = [&]() -> ECNF_NodeType
	{
		if (TotalWeight <= 0.f)
		{
			return ECNF_NodeType::Combat;
		}
		float Roll = FMath::FRandRange(0.f, TotalWeight);
		for (int32 i = 0; i < 3; ++i)
		{
			if (Roll < Weights[i])
			{
				return Candidates[i];
			}
			Roll -= Weights[i];
		}
		return Candidates[2];
	};

	TArray<FCNF_NodeOption> Options;
	Options.Reserve(3);
	for (int32 i = 0; i < 3; ++i)
	{
		FCNF_NodeOption Option;
		Option.OptionIndex = i;
		Option.NodeType = PickWeighted();
		Options.Add(Option);
	}

	// 3개가 전부 동일 타입이면 무의미한 선택지이므로 1개를 다른 타입으로 강제 교체해 다양성 보장
	const bool bAllSame = Options[0].NodeType == Options[1].NodeType && Options[1].NodeType == Options[2].NodeType;
	if (bAllSame)
	{
		const int32 FlipIndex = FMath::RandRange(0, 2);
		ECNF_NodeType NewType;
		do
		{
			NewType = Candidates[FMath::RandRange(0, 2)];
		} while (NewType == Options[FlipIndex].NodeType);
		Options[FlipIndex].NodeType = NewType;
	}

	return Options;
}

// ─────────────────────────────────────────────────────────────────────────────
// SelectNodeByOption
// ─────────────────────────────────────────────────────────────────────────────
bool ACNF_NodeManager::IsValidNodeOption(int32 OptionIndex) const
{
	return CurrentNodeOptions.ContainsByPredicate(
		[OptionIndex](const FCNF_NodeOption& Option) { return Option.OptionIndex == OptionIndex; });
}

void ACNF_NodeManager::SelectNodeByOption(int32 OptionIndex)
{
	if (!HasAuthority())
	{
		return;
	}

	const FCNF_NodeOption* Found = CurrentNodeOptions.FindByPredicate(
		[OptionIndex](const FCNF_NodeOption& Option) { return Option.OptionIndex == OptionIndex; });

	if (!Found)
	{
		UE_LOG(LogCNF, Warning, TEXT("[NodeManager] SelectNodeByOption(%d) 실패: 현재 선택지에 없는 인덱스"), OptionIndex);
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[NodeManager] 선택지 확정: Index=%d, NodeType=%d"), OptionIndex, (int32)Found->NodeType);
	ResolveNode(Found->NodeType);
}

// ─────────────────────────────────────────────────────────────────────────────
// ResolveNode
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::ResolveNode(ECNF_NodeType NodeType)
{
	CurrentNodeOptions.Empty();
	Multicast_OnNodeOptionsReady(CurrentNodeOptions); // 선택 UI 닫기

	switch (NodeType)
	{
	case ECNF_NodeType::Combat:
	case ECNF_NodeType::Boss:
		if (ACNF_GameMode* GM = GetCNFGameMode())
		{
			GM->StartCombatEncounter(NodeType, StageIndex);
		}
		break;

	case ECNF_NodeType::Reward:
		if (ACNF_GameMode* GM = GetCNFGameMode())
		{
			PendingRoomReward = GM->GenerateRoomReward();
			bAwaitingRewardChoice = true;
			UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d Floor=%d: 보상방 노드, Gold=%d, 카드후보=%d장"),
				StageIndex, FloorInStage, PendingRoomReward.GoldReward, PendingRoomReward.CardDraftOptions.Num());
			Multicast_OnRewardReady(PendingRoomReward);
		}
		break;

	case ECNF_NodeType::Event:
		if (ACNF_GameMode* GM = GetCNFGameMode())
		{
			UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d Floor=%d: 이벤트방 노드 시작"), StageIndex, FloorInStage);
			GM->StartEventNode();
		}
		break;

	default:
		UE_LOG(LogCNF, Warning, TEXT("[NodeManager] ResolveNode: 알 수 없는 NodeType"));
		break;
	}
}

void ACNF_NodeManager::PresentRoomReward(const FCNF_BattleReward& InReward)
{
	PendingRoomReward = InReward;
	bAwaitingRewardChoice = true;
	Multicast_OnRewardReady(InReward);
}

// ─────────────────────────────────────────────────────────────────────────────
// ConfirmRoomReward
// 카드를 덱에 추가하는 것은 UI(UCNF_CardRewardDraft::SelectCard)가 자체적으로 처리하므로
// 여기서는 중복 지급하지 않는다. 골드 지급과 층 진행 확정만 담당.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::ConfirmRoomReward(FName ChosenCardID)
{
	if (!HasAuthority() || !bAwaitingRewardChoice)
	{
		return;
	}
	bAwaitingRewardChoice = false;

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->PlayerGold += PendingRoomReward.GoldReward;

		if (!ChosenCardID.IsNone())
		{
			UE_LOG(LogCNF, Log, TEXT("[NodeManager] 보상 카드 선택: %s"), *ChosenCardID.ToString());
		}

		// 포션 보상 자동 지급 연동
		if (PendingRoomReward.bHasPotionReward && !PendingRoomReward.PotionIDReward.IsNone())
		{
			if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
			{
				if (APawn* Pawn = PC->GetPawn())
				{
					if (UCNF_PotionComponent* PotionComp = Pawn->FindComponentByClass<UCNF_PotionComponent>())
					{
						const bool bEquipped = PotionComp->EquipPotion(PendingRoomReward.PotionIDReward);
						UE_LOG(LogCNF, Log, TEXT("[NodeManager] 보상 포션 장착 완료: %s (성공=%s)"),
							*PendingRoomReward.PotionIDReward.ToString(), bEquipped ? TEXT("True") : TEXT("False - 슬롯 꽉 참"));
					}
				}
			}
		}
	}

	PendingRoomReward = FCNF_BattleReward();
	Multicast_OnRewardReady(PendingRoomReward); // 빈 보상으로 브로드캐스트 = 보상 UI 닫기 신호

	NotifyNodeResolved();
}

// ─────────────────────────────────────────────────────────────────────────────
// NotifyNodeResolved
// Combat/Boss 승리, Event 종료 등 "현재 노드가 끝났다"는 신호를 GameMode 로부터 받는다.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::NotifyNodeResolved()
{
	if (!HasAuthority())
	{
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[NodeManager] 노드 완료 통보: Stage=%d Floor=%d"), StageIndex, FloorInStage);
	OnNodeCompleted();
}

// ─────────────────────────────────────────────────────────────────────────────
// OnNodeCompleted
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::OnNodeCompleted()
{
	const bool bWasLastFloorOfStage = (FloorInStage >= FloorsPerStage);

	if (bWasLastFloorOfStage)
	{
		HandleStageCleared();
	}
	else
	{
		AdvanceToFloor(FloorInStage + 1);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// HandleStageCleared
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::HandleStageCleared()
{
	SyncToGameInstance();

	if (StageIndex >= StageCount)
	{
		UE_LOG(LogCNF, Log, TEXT("[NodeManager] 전체 %d개 스테이지 클리어! 최종 클리어 처리"), StageCount);
		HandleFullRunCleared();
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d 클리어. 다음 스테이지 진행 or 저장 후 Hall 복귀 선택 대기"), StageIndex);
	bAwaitingStageClearChoice = true;
	Multicast_OnStageCleared(StageIndex, false);
}

// ─────────────────────────────────────────────────────────────────────────────
// ChooseContinueNextStage
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::ChooseContinueNextStage()
{
	if (!HasAuthority() || !bAwaitingStageClearChoice)
	{
		return;
	}
	bAwaitingStageClearChoice = false;

	StageIndex++;
	UE_LOG(LogCNF, Log, TEXT("[NodeManager] 다음 스테이지 진행 선택: Stage=%d 로 이동 (레벨 유지)"), StageIndex);
	AdvanceToFloor(1);
}

// ─────────────────────────────────────────────────────────────────────────────
// ChooseSaveAndReturnToHall
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::ChooseSaveAndReturnToHall()
{
	if (!HasAuthority() || !bAwaitingStageClearChoice)
	{
		return;
	}
	bAwaitingStageClearChoice = false;

	// 스테이지 클리어 시점엔 StageIndex/FloorInStage 가 여전히 "방금 깬 스테이지의 마지막(보스) 층"을
	// 가리키고 있다. 그 상태 그대로 저장하면 나중에 이어할 때 방금 깬 보스를 다시 만나게 되므로,
	// 저장 전에 "다음 스테이지 1층"을 가리키도록 먼저 갱신한다. ChooseContinueNextStage와 달리
	// AdvanceToFloor/ResolveNode 는 호출하지 않는다 - 지금은 Hall로 나가는 것이지 노드를 시작하는 게 아니다.
	StageIndex++;
	FloorInStage = 1;

	SyncToGameInstance();

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		UE_LOG(LogCNF, Log, TEXT("[NodeManager] 진행상황 저장 후 Hall 복귀 선택: AbsoluteFloor=%d"), GetAbsoluteFloor());
		GI->SaveRunProgress();
	}

	if (ACNF_GameMode* GM = GetCNFGameMode())
	{
		GM->TransitionToLevel(GM->HallLevelName);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// HandleFullRunCleared
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::HandleFullRunCleared()
{
	Multicast_OnStageCleared(StageIndex, true);

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		FString DeckNameStr = TEXT("Deck");
		if (GI->DeckList.IsValidIndex(GI->SelectedDeckIndex))
		{
			DeckNameStr = GI->DeckList[GI->SelectedDeckIndex].DeckName.ToString();
		}
		const FName PresetName = FName(*FString::Printf(TEXT("%s_Clear"), *DeckNameStr));
		UE_LOG(LogCNF, Log, TEXT("[NodeManager] 던전 전체 클리어! 덱 저장: %s"), *PresetName.ToString());

		GI->SaveCurrentDeckAsNewPreset(PresetName);
		GI->ResetSession();
	}

	if (ACNF_GameMode* GM = GetCNFGameMode())
	{
		GM->TransitionToLevel(GM->HallLevelName);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// SyncToGameInstance
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::SyncToGameInstance() const
{
	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->CurrentBabelFloor = GetAbsoluteFloor();
	}
}
