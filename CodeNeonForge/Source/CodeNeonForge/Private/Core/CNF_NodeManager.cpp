#include "Core/CNF_NodeManager.h"
#include "CodeNeonForge.h"
#include "Core/CNF_GameMode.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Component/CNF_PotionComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Engine/Engine.h"

static TWeakObjectPtr<ACNF_NodeManager> ActiveNodeManagerInstance = nullptr;

ACNF_NodeManager* ACNF_NodeManager::Get(const UObject* WorldContextObject)
{
	if (ActiveNodeManagerInstance.IsValid())
	{
		return ActiveNodeManagerInstance.Get();
	}

	if (WorldContextObject)
	{
		if (const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr)
		{
			if (ACNF_GameMode* GM = World->GetAuthGameMode<ACNF_GameMode>())
			{
				if (GM->NodeManagerInstance)
				{
					ActiveNodeManagerInstance = GM->NodeManagerInstance;
					return GM->NodeManagerInstance;
				}
			}
		}
	}
	return nullptr;
}

void ACNF_NodeManager::BeginPlay()
{
	Super::BeginPlay();
	ActiveNodeManagerInstance = this;
}

void ACNF_NodeManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ActiveNodeManagerInstance.Get() == this)
	{
		ActiveNodeManagerInstance.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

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
	DOREPLIFETIME(ACNF_NodeManager, bShopAppearedInStage);
	DOREPLIFETIME(ACNF_NodeManager, StageMap);
	DOREPLIFETIME(ACNF_NodeManager, CurrentMapColumn);
	DOREPLIFETIME(ACNF_NodeManager, PendingRoomReward);
}

void ACNF_NodeManager::Multicast_OnStageMapReady_Implementation(const TArray<FCNF_MapRow>& InMap)
{
	OnStageMapReady.Broadcast(InMap);
}

void ACNF_NodeManager::Multicast_OnAwaitingMapSelection_Implementation()
{
	OnAwaitingMapSelection.Broadcast();
}

void ACNF_NodeManager::Multicast_OnStageCleared_Implementation(int32 InClearedStageIndex, bool bInIsFinalStage)
{
	OnStageCleared.Broadcast(InClearedStageIndex, bInIsFinalStage);

	// 🏆 최종 막/런 클리어 시 현재 선택된 캐릭터의 다음 승천 난이도 해금!
	if (bInIsFinalStage)
	{
		if (UCNF_GameInstance* GI = GetCNFGameInstance())
		{
			if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
			{
				SaveSub->UnlockNextAscensionForCharacter(GI->SelectedCharacterID, GI->AscensionLevel);
			}
		}
	}
}

void ACNF_NodeManager::Multicast_OnRewardReady_Implementation(const FCNF_BattleReward& InReward)
{
	PendingRoomReward = InReward;
	bAwaitingRewardChoice = !InReward.CardDraftOptions.IsEmpty() || InReward.GoldReward > 0 || InReward.bHasPotionReward || InReward.bHasRelicReward;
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
	const int32 SafeFloorsPerStage = FMath::Max(1, FloorsPerStage);

	StageIndex   = (AbsoluteFloor - 1) / SafeFloorsPerStage + 1;
	FloorInStage = (AbsoluteFloor - 1) % SafeFloorsPerStage + 1;
	bShopAppearedInStage = false;

	UE_LOG(LogCNF, Log, TEXT("[NodeManager] InitializeRun: AbsoluteFloor=%d → Stage=%d, Floor=%d/%d"),
		AbsoluteFloor, StageIndex, FloorInStage, SafeFloorsPerStage);

	EnterFloor(FloorInStage);
}

// ─────────────────────────────────────────────────────────────────────────────
// EnterFloor
// 1층이면 이번 스테이지의 전체 지도를 새로 생성하고, 그 외 층이면 이미 생성된 StageMap에서
// CurrentMapColumn 위치의 노드를 확정한다(생성 없음). 마지막엔 항상 ResolveNode로 콘텐츠 시작.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::EnterFloor(int32 InFloorInStage)
{
	FloorInStage = InFloorInStage;

	if (FloorInStage <= 1)
	{
		CurrentMapColumn = 0;
		StageMap = GenerateStageMap();
		Multicast_OnStageMapReady(StageMap);
		UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d: 새 지도 생성 완료 (행 %d개)"), StageIndex, StageMap.Num());

		UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d Floor=%d: 고정 Combat 노드(지도 시작 지점)"), StageIndex, FloorInStage);
		ResolveNode(ECNF_NodeType::Combat);
	}
	else
	{
		FCNF_MapNode TargetNode;
		if (!FindMapNode(FloorInStage - 1, CurrentMapColumn, TargetNode))
		{
			UE_LOG(LogCNF, Error, TEXT("[NodeManager] EnterFloor(%d) 실패: StageMap Row=%d에 열=%d 위치가 없음"),
				FloorInStage, FloorInStage - 1, CurrentMapColumn);
			return;
		}

		const ECNF_NodeType NodeType = TargetNode.NodeType;
		UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d Floor=%d: 지도 노드 확정 (열=%d, Type=%d)"),
			StageIndex, FloorInStage, CurrentMapColumn, (int32)NodeType);
		ResolveNode(NodeType);
	}

	SyncToGameInstance();
}

// ─────────────────────────────────────────────────────────────────────────────
// GenerateStageMap
// 스테이지 전체(FloorsPerStage개 행) 노드맵을 한 번에 생성한다.
// 행 0(1층)=Combat 1개, 행 FloorsPerStage-2(9층)=모닥불/상점/전투 3개 고정,
// 마지막 행(보스 층)=Boss 1개, 그 사이는 행마다 Min~MaxNodesPerMiddleRow개(랜덤)의 가중치 랜덤 분기.
// ─────────────────────────────────────────────────────────────────────────────
TArray<FCNF_MapRow> ACNF_NodeManager::GenerateStageMap()
{
	const int32 SafeFloors = FMath::Max(3, FloorsPerStage);
	TArray<FCNF_MapRow> Map;
	Map.SetNum(SafeFloors);
	bShopAppearedInStage = false;

	// 행 0 (1층): Combat 고정 1개
	{
		FCNF_MapNode Node;
		Node.RowIndex = 0;
		Node.ColumnIndex = 0;
		Node.NodeType = ECNF_NodeType::Combat;
		Map[0].Nodes.Add(Node);
	}

	const int32 PrepRowIndex = SafeFloors - 2; // 9층 (보스 직전 정비 갈림길)
	const int32 BossRowIndex = SafeFloors - 1; // 마지막 층 (보스)

	// 상점/모닥불이 바로 이전 행에도 있었는지 추적 - 연속 등장을 막는 데 쓰인다. 1층(Combat 고정)
	// 직후부터 시작하므로 둘 다 false로 시작.
	bool bPrevRowHadShop = false;
	bool bPrevRowHadCampfire = false;

	// 행 1 ~ PrepRowIndex-1 (2~8층): 분기 노드
	for (int32 Row = 1; Row < PrepRowIndex; ++Row)
	{
		const int32 FloorNumber = Row + 1;

		// 행마다 선택지 개수를 Min~MaxNodesPerMiddleRow 사이에서 정하되, 균등 랜덤이 아니라
		// 시작 지점(2층)에 가까우면 Min에, 보스 직전(8층)에 가까우면 Max에 가까워지도록
		// 진행도(Progress)에 따라 보간한 값 주변(±NodeCountRandomJitter)에서 뽑는다.
		const int32 LastMiddleRow = PrepRowIndex - 1;
		const float Progress = (LastMiddleRow > 1) ? FMath::Clamp((float)(Row - 1) / (float)(LastMiddleRow - 1), 0.f, 1.f) : 0.5f;
		const int32 SafeMin = FMath::Min(MinNodesPerMiddleRow, MaxNodesPerMiddleRow);
		const int32 SafeMax = FMath::Max(MinNodesPerMiddleRow, MaxNodesPerMiddleRow);
		const int32 ExpectedCount = FMath::RoundToInt(FMath::Lerp((float)SafeMin, (float)SafeMax, Progress));
		const int32 Jitter = (NodeCountRandomJitter > 0) ? FMath::RandRange(-NodeCountRandomJitter, NodeCountRandomJitter) : 0;
		const int32 NodeCountThisRow = FMath::Clamp(ExpectedCount + Jitter, SafeMin, SafeMax);

		TArray<ECNF_NodeType> RowTypes;
		RowTypes.Reserve(NodeCountThisRow);
		for (int32 Col = 0; Col < NodeCountThisRow; ++Col)
		{
			RowTypes.Add(PickWeightedMiddleNodeType());
		}

		// 5층 이상인데 아직 상점이 한 번도 배치되지 않았다면 피티로 1칸 강제 주입
		if (FloorNumber >= 5 && !bShopAppearedInStage)
		{
			const bool bHasShop = RowTypes.ContainsByPredicate([](ECNF_NodeType T) { return T == ECNF_NodeType::Shop; });
			if (!bHasShop)
			{
				const int32 PityIdx = FMath::RandRange(0, RowTypes.Num() - 1);
				RowTypes[PityIdx] = ECNF_NodeType::Shop;
				UE_LOG(LogCNF, Log, TEXT("[NodeManager] 지도 생성: %d층 상점 피티 발동! 열[%d]에 상점 강제 배치"), FloorNumber, PityIdx);
			}
		}

		// 이 행이 전부 동일 타입이면 무의미한 선택지이므로 1개를 다른 타입으로 강제 교체
		bool bAllSame = true;
		for (int32 i = 1; i < RowTypes.Num(); ++i)
		{
			if (RowTypes[i] != RowTypes[0]) { bAllSame = false; break; }
		}
		if (bAllSame && RowTypes.Num() > 1)
		{
			const int32 FlipIdx = FMath::RandRange(0, RowTypes.Num() - 1);
			ECNF_NodeType NewType;
			do { NewType = PickWeightedMiddleNodeType(); } while (NewType == RowTypes[FlipIdx]);
			RowTypes[FlipIdx] = NewType;
		}

		// 상점/모닥불은 바로 이전 행에 이미 나왔다면 이번 행에서는 제외한다(연속 등장 방지).
		// 피티/allSame 보정까지 끝난 뒤 마지막에 한 번 더 걸러낸다.
		if (bPrevRowHadShop || bPrevRowHadCampfire)
		{
			for (ECNF_NodeType& Type : RowTypes)
			{
				const bool bBlockedShop = (Type == ECNF_NodeType::Shop && bPrevRowHadShop);
				const bool bBlockedCampfire = (Type == ECNF_NodeType::Campfire && bPrevRowHadCampfire);
				if (!bBlockedShop && !bBlockedCampfire)
				{
					continue;
				}

				ECNF_NodeType NewType;
				do
				{
					NewType = PickWeightedMiddleNodeType();
				} while ((NewType == ECNF_NodeType::Shop && bPrevRowHadShop) || (NewType == ECNF_NodeType::Campfire && bPrevRowHadCampfire));
				Type = NewType;
			}
		}

		for (int32 Col = 0; Col < RowTypes.Num(); ++Col)
		{
			if (RowTypes[Col] == ECNF_NodeType::Shop)
			{
				bShopAppearedInStage = true;
			}

			FCNF_MapNode Node;
			Node.RowIndex = Row;
			Node.ColumnIndex = Col;
			Node.NodeType = RowTypes[Col];
			Map[Row].Nodes.Add(Node);
		}

		// 다음 행의 연속 등장 판정을 위해 이번 행의 최종 구성을 기억해둔다.
		bPrevRowHadShop = RowTypes.ContainsByPredicate([](ECNF_NodeType T) { return T == ECNF_NodeType::Shop; });
		bPrevRowHadCampfire = RowTypes.ContainsByPredicate([](ECNF_NodeType T) { return T == ECNF_NodeType::Campfire; });
	}

	// 9층: 모닥불 / 상점 / 전투 3개 고정 (보스 직전 정비 갈림길)
	{
		const ECNF_NodeType PrepTypes[3] = { ECNF_NodeType::Campfire, ECNF_NodeType::Shop, ECNF_NodeType::Combat };
		for (int32 Col = 0; Col < 3; ++Col)
		{
			FCNF_MapNode Node;
			Node.RowIndex = PrepRowIndex;
			Node.ColumnIndex = Col;
			Node.NodeType = PrepTypes[Col];
			Map[PrepRowIndex].Nodes.Add(Node);
		}
		bShopAppearedInStage = true;
		UE_LOG(LogCNF, Log, TEXT("[NodeManager] 지도 생성: %d층(9층) 보스 직전 정비 갈림길 (모닥불/상점/전투) 배치"), PrepRowIndex + 1);
	}

	// 마지막 행 (보스 층): Boss 고정 1개
	{
		FCNF_MapNode Node;
		Node.RowIndex = BossRowIndex;
		Node.ColumnIndex = 0;
		Node.NodeType = ECNF_NodeType::Boss;
		Map[BossRowIndex].Nodes.Add(Node);
	}

	// 인접한 행끼리 경로(연결) 생성
	for (int32 Row = 0; Row < FloorsPerStage - 1; ++Row)
	{
		ConnectRows(Map[Row], Map[Row + 1].Nodes.Num());
	}

	return Map;
}

// ─────────────────────────────────────────────────────────────────────────────
// ConnectRows
// FromRow의 각 노드를, 정규화된 가로 위치가 가까운 ToRow 노드 1~2개와 연결한다.
// ToRow에 들어오는 연결이 하나도 없는 노드가 생기면, 위치가 가장 가까운 FromRow 노드에서 보정 연결한다.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::ConnectRows(FCNF_MapRow& FromRow, int32 ToNodeCount)
{
	const int32 FromCount = FromRow.Nodes.Num();
	if (FromCount == 0 || ToNodeCount == 0)
	{
		return;
	}

	auto NormalizedPos = [](int32 Index, int32 Count) -> float
	{
		return (Count > 1) ? (float)Index / (float)(Count - 1) : 0.5f;
	};

	TArray<bool> ToNodeHasIncoming;
	ToNodeHasIncoming.Init(false, ToNodeCount);

	for (int32 i = 0; i < FromCount; ++i)
	{
		FCNF_MapNode& FromNode = FromRow.Nodes[i];

		const int32 CenterCol = FMath::Clamp(FMath::RoundToInt(NormalizedPos(i, FromCount) * (ToNodeCount - 1)), 0, ToNodeCount - 1);

		TArray<int32> Candidates;
		for (int32 Offset = -1; Offset <= 1; ++Offset)
		{
			const int32 Col = CenterCol + Offset;
			if (Col >= 0 && Col < ToNodeCount)
			{
				Candidates.AddUnique(Col);
			}
		}

		// Candidates를 섞은 뒤, 최소 1개 - 종종(30% 확률) 2개까지 연결해 갈림길/합류 지점을 만든다.
		for (int32 i2 = Candidates.Num() - 1; i2 > 0; --i2)
		{
			const int32 j = FMath::RandRange(0, i2);
			Candidates.Swap(i2, j);
		}
		const int32 ConnectCount = FMath::Min(Candidates.Num(), (FMath::FRand() < 0.3f) ? 2 : 1);

		for (int32 c = 0; c < ConnectCount; ++c)
		{
			const int32 Col = Candidates[c];
			FromNode.NextColumnIndices.AddUnique(Col);
			ToNodeHasIncoming[Col] = true;
		}
	}

	// ToRow 중 들어오는 연결이 하나도 없는 노드를 보정: 위치가 가장 가까운 FromNode에서 연결 추가
	for (int32 ToCol = 0; ToCol < ToNodeCount; ++ToCol)
	{
		if (ToNodeHasIncoming[ToCol])
		{
			continue;
		}

		int32 BestFromIdx = 0;
		float BestDist = TNumericLimits<float>::Max();
		for (int32 i = 0; i < FromCount; ++i)
		{
			const float FromColEquivalent = NormalizedPos(i, FromCount) * (ToNodeCount - 1);
			const float Dist = FMath::Abs(FromColEquivalent - (float)ToCol);
			if (Dist < BestDist)
			{
				BestDist = Dist;
				BestFromIdx = i;
			}
		}

		FromRow.Nodes[BestFromIdx].NextColumnIndices.AddUnique(ToCol);
		ToNodeHasIncoming[ToCol] = true;
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// PickWeightedMiddleNodeType
// Combat/Event/Campfire/Shop 가중치 기반 무작위 타입 선택 (2~8층 분기 노드 1개용)
// ─────────────────────────────────────────────────────────────────────────────
ECNF_NodeType ACNF_NodeManager::PickWeightedMiddleNodeType() const
{
	const ECNF_NodeType Candidates[4] = { ECNF_NodeType::Combat, ECNF_NodeType::Event, ECNF_NodeType::Campfire, ECNF_NodeType::Shop };
	const float Weights[4] = {
		FMath::Max(0.f, CombatNodeChance),
		FMath::Max(0.f, EventNodeChance),
		FMath::Max(0.f, CampfireNodeChance),
		FMath::Max(0.f, ShopNodeChance)
	};
	const float TotalWeight = Weights[0] + Weights[1] + Weights[2] + Weights[3];
	if (TotalWeight <= 0.f)
	{
		return ECNF_NodeType::Combat;
	}

	float Roll = FMath::FRandRange(0.f, TotalWeight);
	for (int32 i = 0; i < 4; ++i)
	{
		if (Roll < Weights[i])
		{
			return Candidates[i];
		}
		Roll -= Weights[i];
	}
	return Candidates[0];
}

// ─────────────────────────────────────────────────────────────────────────────
// SelectMapNode
// ─────────────────────────────────────────────────────────────────────────────
bool ACNF_NodeManager::IsValidMapSelection(int32 NextColumnIndex) const
{
	if (!bAwaitingMapSelection || !StageMap.IsValidIndex(FloorInStage - 1))
	{
		return false;
	}

	const FCNF_MapRow& CurrentRow = StageMap[FloorInStage - 1];
	const int32 CurrentColumn = CurrentMapColumn;
	const FCNF_MapNode* CurrentNode = CurrentRow.Nodes.FindByPredicate(
		[CurrentColumn](const FCNF_MapNode& Node) { return Node.ColumnIndex == CurrentColumn; });

	return CurrentNode && CurrentNode->NextColumnIndices.Contains(NextColumnIndex);
}

bool ACNF_NodeManager::FindMapNode(int32 RowIndex, int32 ColumnIndex, FCNF_MapNode& OutNode) const
{
	if (!StageMap.IsValidIndex(RowIndex))
	{
		return false;
	}

	const FCNF_MapNode* Found = StageMap[RowIndex].Nodes.FindByPredicate(
		[ColumnIndex](const FCNF_MapNode& Node) { return Node.ColumnIndex == ColumnIndex; });

	if (Found)
	{
		OutNode = *Found;
		return true;
	}
	return false;
}

void ACNF_NodeManager::SelectMapNode(int32 NextColumnIndex)
{
	if (!HasAuthority() || !IsValidMapSelection(NextColumnIndex))
	{
		UE_LOG(LogCNF, Warning, TEXT("[NodeManager] SelectMapNode(%d) 실패: 현재 위치에서 연결되지 않은 노드이거나 선택 대기 상태가 아님"), NextColumnIndex);
		return;
	}

	bAwaitingMapSelection = false;
	CurrentMapColumn = NextColumnIndex;
	UE_LOG(LogCNF, Log, TEXT("[NodeManager] 지도 노드 선택 확정: 다음 열=%d"), NextColumnIndex);

	EnterFloor(FloorInStage + 1);
}

// ─────────────────────────────────────────────────────────────────────────────
// ResolveNode
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::ResolveNode(ECNF_NodeType NodeType)
{
	switch (NodeType)
	{
	case ECNF_NodeType::Combat:
	case ECNF_NodeType::Boss:
		if (ACNF_GameMode* GM = GetCNFGameMode())
		{
			GM->StartCombatEncounter(NodeType, StageIndex);
		}
		break;

	case ECNF_NodeType::Shop:
		if (ACNF_GameMode* GM = GetCNFGameMode())
		{
			UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d Floor=%d: 상점 노드 시작"), StageIndex, FloorInStage);
			GM->StartShopNode();
		}
		break;

	case ECNF_NodeType::Campfire:
		bCampfireActionConsumed = false;
		if (ACNF_GameMode* GM = GetCNFGameMode())
		{
			UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d Floor=%d: 모닥불(휴식터) 노드 시작 (행동 초기화)"), StageIndex, FloorInStage);
			GM->StartCampfireNode();
		}
		break;

	case ECNF_NodeType::Event:
		if (ACNF_GameMode* GM = GetCNFGameMode())
		{
			UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d Floor=%d: 이벤트방 노드 시작"), StageIndex, FloorInStage);
			GM->StartEventNode();
		}
		break;

	case ECNF_NodeType::Reward:
		// ⚠️ [DEPRECATED] 보상방 노드는 폐기되었으며, 전투 종료 시 PresentRoomReward(FCNF_BattleReward)를 통해 처리됩니다.
		UE_LOG(LogCNF, Warning, TEXT("[NodeManager] ResolveNode: Deprecated Reward 노드 진입 - 무시됨"));
		NotifyNodeResolved();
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
// 서버 권한으로 선택된 보상 카드의 유효성을 검증하고 GameInstance 및 DeckComponent에 안전하게 추가.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_NodeManager::ConfirmRoomReward(FName ChosenCardID)
{
	if (!HasAuthority() || !bAwaitingRewardChoice)
	{
		return;
	}
	bAwaitingRewardChoice = false;

	if (!ChosenCardID.IsNone() && IsValidRewardCard(ChosenCardID))
	{
		if (UCNF_GameInstance* GI = GetCNFGameInstance())
		{
			GI->AddCardToDeck(ChosenCardID);
			GI->SaveSession();
			UE_LOG(LogCNF, Log, TEXT("[NodeManager] 서버 권한 보상 카드 마스터 목록 추가: %s"), *ChosenCardID.ToString());
		}

		if (UWorld* World = GetWorld())
		{
			// 🛡️ 멀티플레이/관전자 환경에서 모든 플레이어에게 보상 카드가 복제되는 오염 방지: 활성 플레이어에게만 지급
			if (APlayerController* PC = World->GetFirstPlayerController())
			{
				if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
				{
					if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
					{
						DeckComp->AddCardToDeck(ChosenCardID);
						UE_LOG(LogCNF, Log, TEXT("[NodeManager] 서버 권한 진행 중인 DeckComponent 반영 완료: %s"), *ChosenCardID.ToString());
					}
				}
			}
		}
	}

	// 🎁 [전투 보상 지급] 골드, 물약, 성유물 지급 처리 (초기화 전 보장 지급)
	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		if (PendingRoomReward.GoldReward > 0)
		{
			GI->AddGold(PendingRoomReward.GoldReward);
			UE_LOG(LogCNF, Log, TEXT("[NodeManager] 전투 승리 골드 보상 지급: +%d G (현재 골드: %d)"),
				PendingRoomReward.GoldReward, GI->PlayerGold);
		}
		if (PendingRoomReward.bHasRelicReward && !PendingRoomReward.RelicReward.RelicID.IsNone())
		{
			GI->AcquiredRelicIDs.AddUnique(PendingRoomReward.RelicReward.RelicID);
			if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
			{
				SaveSub->UnlockCodexItem(PendingRoomReward.RelicReward.RelicID, FName(TEXT("Relic")));
			}
			UE_LOG(LogCNF, Log, TEXT("[NodeManager] 전투 승리 성유물 보상 GameInstance 지급: %s"),
				*PendingRoomReward.RelicReward.RelicID.ToString());
		}
		GI->SaveSession();
	}

	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (ACNF_CharacterBase* PlayerChar = Cast<ACNF_CharacterBase>(PC->GetPawn()))
			{
				if (PendingRoomReward.bHasPotionReward && !PendingRoomReward.PotionIDReward.IsNone())
				{
					if (UCNF_PotionComponent* PotionComp = PlayerChar->FindComponentByClass<UCNF_PotionComponent>())
					{
						PotionComp->EquipPotion(PendingRoomReward.PotionIDReward);
						UE_LOG(LogCNF, Log, TEXT("[NodeManager] 전투 승리 물약 보상 캐릭터 장착: %s"),
							*PendingRoomReward.PotionIDReward.ToString());
					}
				}
				if (PendingRoomReward.bHasRelicReward && !PendingRoomReward.RelicReward.RelicID.IsNone())
				{
					if (UCNF_RelicComponent* RelicComp = PlayerChar->FindComponentByClass<UCNF_RelicComponent>())
					{
						RelicComp->GrantRandomRelic({PendingRoomReward.RelicReward});
						UE_LOG(LogCNF, Log, TEXT("[NodeManager] 전투 승리 성유물 보상 컴포넌트 장착: %s"),
							*PendingRoomReward.RelicReward.RelicID.ToString());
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

	if (bAwaitingMapSelection || bAwaitingStageClearChoice)
	{
		UE_LOG(LogCNF, Warning, TEXT("[NodeManager] 이미 대기 중인 상태(MapSelection=%d, StageClear=%d)에서 NotifyNodeResolved 무시"),
			bAwaitingMapSelection, bAwaitingStageClearChoice);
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
	SyncToGameInstance();

	const bool bWasLastFloorOfStage = (FloorInStage >= FloorsPerStage);

	if (bWasLastFloorOfStage)
	{
		HandleStageCleared();
	}
	else
	{
		// 다음 층으로 곧장 넘어가지 않고, 플레이어가 지도에서 다음 노드를 고를 때까지 대기한다.
		bAwaitingMapSelection = true;
		UE_LOG(LogCNF, Log, TEXT("[NodeManager] Stage=%d Floor=%d 완료. 다음 노드 선택 대기"), StageIndex, FloorInStage);
		Multicast_OnAwaitingMapSelection();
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
	EnterFloor(1);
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
	// EnterFloor/ResolveNode 는 호출하지 않는다 - 지금은 Hall로 나가는 것이지 노드를 시작하는 게 아니다.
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

		if (const UWorld* World = GetWorld())
		{
			if (const APlayerController* PC = World->GetFirstPlayerController())
			{
				if (const APawn* Pawn = PC->GetPawn())
				{
					if (const UAbilitySystemComponent* ASC = Pawn->FindComponentByClass<UAbilitySystemComponent>())
					{
						const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
						const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
						if (MaxHP > 0.0f)
						{
							GI->PlayerCurrentHP = FMath::Clamp(CurHP, 0.0f, MaxHP);
							GI->PlayerMaxHP = MaxHP;
							GI->SaveSession();
							UE_LOG(LogCNF, Log, TEXT("[NodeManager] SyncToGameInstance: HP 동기화 및 세션 저장 완료 (%.0f / %.0f)"), GI->PlayerCurrentHP, GI->PlayerMaxHP);
						}
					}
				}
			}
		}
	}
}
