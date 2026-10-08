#include "Core/CNF_GameMode.h"
#include "CodeNeonForge.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_NodeManager.h"
#include "Core/CNF_EventManager.h"
#include "Core/CNF_BattleCamera.h"
#include "Core/CNF_MonsterSpawnPoint.h"
#include "Core/CNF_StageBackground.h"
#include "Core/CNF_GameInstance.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Subsystem/CNF_SettingsSubsystem.h"
#include "Subsystem/CNF_AchievementSubsystem.h"
#include "Data/CNF_EventDataRow.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
#include "Character/CNF_AIController.h"
#include "Data/CNF_BattleDataRow.h"
#include "Data/CNF_MonsterDataRow.h"
#include "Data/CNF_TowerThemeData.h"
#include "UI/Dungeon/CNF_ShopUI.h"
#include "UI/Dungeon/CNF_CampfireRestUI.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Camera/PlayerCameraManager.h"
#include "UObject/ConstructorHelpers.h"

ACNF_GameMode::ACNF_GameMode()
{
	DefaultPawnClass       = ACNF_CharacterBase::StaticClass();
	PlayerControllerClass  = ACNF_PlayerController::StaticClass();
	BattleManagerInstance  = nullptr;
	NodeManagerInstance    = nullptr;

	static ConstructorHelpers::FObjectFinder<UDataTable> BattleDTFinder(TEXT("/Game/Data/DT_BattleData"));
	if (BattleDTFinder.Succeeded())
	{
		BattleDataTable = BattleDTFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UDataTable> MonsterDTFinder(TEXT("/Game/Data/DT_MonsterData"));
	if (MonsterDTFinder.Succeeded())
	{
		MonsterDataTable = MonsterDTFinder.Object;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> ShopFinder(TEXT("/Game/UI/Dungeon/WBP_ShopUI"));
	if (ShopFinder.Succeeded())
	{
		ShopWidgetClass = ShopFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> CampfireFinder(TEXT("/Game/UI/Dungeon/WBP_CampfireRestUI"));
	if (CampfireFinder.Succeeded())
	{
		CampfireWidgetClass = CampfireFinder.Class;
	}
}

void ACNF_GameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UCNF_SettingsSubsystem* SettingsSub = GI->GetSubsystem<UCNF_SettingsSubsystem>())
		{
			SettingsSub->ApplyFastModeSettings();
			SettingsSub->ApplyAudioSettings();
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[GameMode] BeginPlay: 던전 레벨 진입"));

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UCNF_AchievementSubsystem* Achievements = GI->GetSubsystem<UCNF_AchievementSubsystem>())
		{
			Achievements->UnlockAchievement(FName("FirstDungeon"));
		}
	}

	FindBattleCameraActorInLevel();
	FindMonsterSpawnPointInLevel();
	FindStageBackgroundActorInLevel();

	// 던전 진행(스테이지/층/노드) 전담 매니저는 레벨당 1회만 스폰
	// TSubclassOf<->UClass* 양방향 암시적 변환 때문에 삼항연산자로 쓰면 "ambiguous conditional
	// expression" 컴파일 에러가 나므로, UClass* 로 먼저 명시적으로 뽑아낸 뒤 널 체크한다.
	UClass* NodeManagerClassToSpawn = NodeManagerClass.Get();
	if (!NodeManagerClassToSpawn)
	{
		NodeManagerClassToSpawn = ACNF_NodeManager::StaticClass();
	}
	NodeManagerInstance = GetWorld()->SpawnActor<ACNF_NodeManager>(NodeManagerClassToSpawn);
	if (!NodeManagerInstance)
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] NodeManager 스폰 실패!"));
		return;
	}

	// 이벤트(미스테리 룸) 진행 매니저도 레벨당 1회만 스폰
	UClass* EventManagerClassToSpawn = EventManagerClass.Get();
	if (!EventManagerClassToSpawn)
	{
		EventManagerClassToSpawn = ACNF_EventManager::StaticClass();
	}
	EventManagerInstance = GetWorld()->SpawnActor<ACNF_EventManager>(EventManagerClassToSpawn);
	if (EventManagerInstance)
	{
		EventManagerInstance->OnEventFinished.AddDynamic(this, &ACNF_GameMode::HandleEventFinished);
	}
	else
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] EventManager 스폰 실패!"));
	}

	const UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance());
	const int32 StartFloor = GI ? GI->CurrentBabelFloor : 1;

	// InitializeRun 내부에서 첫 노드(1층 Combat)를 즉시 확정하고 StartCombatEncounter 로 이어진다.
	NodeManagerInstance->InitializeRun(StartFloor);
}

void ACNF_GameMode::GetMonsterSpawnAxis(FVector& OutOrigin, FVector& OutForward) const
{
	// 기준점(원점 + 정면 방향 축)을 정한다: 레벨에 MonsterSpawnPointActor를 배치해뒀으면 그 액터가,
	// 아니면(안 두었으면) 예전처럼 플레이어 캐릭터가 그 역할을 대신한다. 몹이 여러 마리일 때
	// 이 축을 따라 한 줄로 늘어서는 계산 자체는 두 경우 모두 동일 - 그래서 몹 마릿수와 무관하게
	// 스폰 포인트 액터는 딱 1개만 있으면 된다.
	OutOrigin = FVector::ZeroVector;
	OutForward = FVector::ForwardVector;
	bool bUseFixedHeight = true; // 플레이어 기준 폴백일 때만 MonsterSpawnHeight로 높이를 강제한다.

	if (MonsterSpawnPointActor)
	{
		OutOrigin = MonsterSpawnPointActor->GetActorLocation();
		OutForward = MonsterSpawnPointActor->GetActorForwardVector();
		bUseFixedHeight = false; // 스폰 포인트 자신의 높이(Z)를 그대로 존중한다.
	}
	else if (BattleManagerInstance && BattleManagerInstance->PlayerCharacter)
	{
		OutOrigin = BattleManagerInstance->PlayerCharacter->GetActorLocation();
		OutForward = BattleManagerInstance->PlayerCharacter->GetActorForwardVector();
	}

	if (bUseFixedHeight)
	{
		OutOrigin.Z = MonsterSpawnHeight;
	}

	// Pitch/Roll을 제거해 수평면 기준으로만 정렬(몹이 위/아래 각도에 밀려나지 않도록).
	OutForward.Z = 0.0f;
	if (OutForward.IsNearlyZero())
	{
		OutForward = FVector::ForwardVector;
	}
	OutForward.Normalize();
}

FTransform ACNF_GameMode::MakeMonsterSpawnTransform(float DistanceFromOrigin) const
{
	FVector Origin, Forward;
	GetMonsterSpawnAxis(Origin, Forward);
	return FTransform(Forward.Rotation(), Origin + Forward * DistanceFromOrigin);
}

FTransform ACNF_GameMode::GetMonsterSpawnTransform(int32 SpawnIndex, TConstArrayView<float> SlotSpriteScales) const
{
	// 가장 앞(SpawnIndex 0)은 MonsterSpawnDistance, 그 뒤로는 MonsterSpawnSpacing씩 더 멀어진다.
	float DistanceFromOrigin = MonsterSpawnDistance + SpawnIndex * MonsterSpawnSpacing;

	if (MonsterSpriteSheetWidth > 0.0f)
	{
		float ExtraHalfWidths = 0.0f;
		for (int32 Index = 0; Index <= SpawnIndex && Index < SlotSpriteScales.Num(); ++Index)
		{
			ExtraHalfWidths += (Index < SpawnIndex ? 2.0f : 1.0f) * (SlotSpriteScales[Index] - 1.0f);
		}
		DistanceFromOrigin += 0.5f * MonsterSpriteSheetWidth * ExtraHalfWidths;
	}

	return MakeMonsterSpawnTransform(DistanceFromOrigin);
}

FTransform ACNF_GameMode::GetRefillSpawnTransform(int32 SlotIndex, float NewSpriteScale) const
{
	FVector Origin, Forward;
	GetMonsterSpawnAxis(Origin, Forward);

	auto HalfWidth = [this](float Scale) { return 0.5f * MonsterSpriteSheetWidth * Scale; };
	auto DistanceOf = [&Origin, &Forward](const ACNF_CharacterBase* Monster)
	{
		return FVector::DotProduct(Monster->GetActorLocation() - Origin, Forward);
	};
	// 스케일 1끼리 붙어 있을 때의 몹-몹 사이 빈 간격. 원래 배치 간격을 기준으로 삼는다.
	const float BaseGap = MonsterSpawnSpacing - MonsterSpriteSheetWidth;

	// 살아 있는 몹은 움직이지 않고, 새 몹만 앞뒤 이웃(없으면 기준점) 사이 빈 공간에 맞춘다.
	// 사이에 빈 슬롯이 끼어 있으면 그 슬롯 수만큼 배치 간격을 더해 원래 슬롯 자리를 유지한다.
	float FrontBasedDistance = MonsterSpawnDistance - HalfWidth(1.0f) + SlotIndex * MonsterSpawnSpacing + HalfWidth(NewSpriteScale);
	for (int32 Index = SlotIndex - 1; Index >= 0; --Index)
	{
		if (const ACNF_CharacterBase* Front = MonsterSlots[Index].Get())
		{
			const float FrontEdge = DistanceOf(Front) + HalfWidth(MonsterSlotScales[Index]);
			FrontBasedDistance = FrontEdge + BaseGap + (SlotIndex - Index - 1) * MonsterSpawnSpacing + HalfWidth(NewSpriteScale);
			break;
		}
	}

	for (int32 Index = SlotIndex + 1; Index < MonsterSlots.Num(); ++Index)
	{
		if (const ACNF_CharacterBase* Back = MonsterSlots[Index].Get())
		{
			const float BackEdge = DistanceOf(Back) - HalfWidth(MonsterSlotScales[Index]);
			const float BackBasedDistance = BackEdge - BaseGap - (Index - SlotIndex - 1) * MonsterSpawnSpacing - HalfWidth(NewSpriteScale);
			return MakeMonsterSpawnTransform(0.5f * (FrontBasedDistance + BackBasedDistance));
		}
	}

	return MakeMonsterSpawnTransform(FrontBasedDistance);
}

// ─────────────────────────────────────────────────────────────────────────────
// StartCombatEncounter
// NodeManager 가 Combat/Boss 노드를 확정했을 때 호출된다.
// 이전 전투의 BattleManager/몬스터를 정리하고 새 BattleID 조우를 준비한 뒤 전투를 개시한다.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::StartCombatEncounter(ECNF_NodeType NodeType, int32 InStageIndex)
{
	const FName BattleID = ResolveBattleID(NodeType, InStageIndex);
	UE_LOG(LogCNF, Log, TEXT("[GameMode] 전투 노드 개시: NodeType=%d, Stage=%d, BattleID=%s"),
		(int32)NodeType, InStageIndex, *BattleID.ToString());

	// 스테이지가 바뀌었으면(1층 전투 시작 시점) 배경도 그 스테이지 테마로 갈아끼운다. 이미 같은
	// 테마면 ApplyTheme 내부에서 알아서 무시하므로, 스테이지 중간의 매 전투마다 호출돼도 안전하다.
	UpdateStageBackground(InStageIndex);

	// Boss 노드 승리 시에만 유물 드랍 대상(엘리트/보스 전투)으로 취급
	StartBattleEncounterWithID(BattleID, NodeType == ECNF_NodeType::Boss, BattleDataTable);
}

// ─────────────────────────────────────────────────────────────────────────────
// StartSpecificBattleEncounter
// EventManager 가 "전투 발생" 선택지를 확정했을 때 호출된다. ResolveBattleID(NodeType 기반 무작위 선정)를
// 거치지 않고 데이터로 지정된 BattleID를 그대로 사용한다.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::StartSpecificBattleEncounter(FName BattleID, bool bInIsEliteBattle)
{
	UE_LOG(LogCNF, Log, TEXT("[GameMode] 이벤트발 전투 개시: BattleID=%s"), *BattleID.ToString());
	StartBattleEncounterWithID(BattleID, bInIsEliteBattle, EventBattleDataTable);
}

void ACNF_GameMode::StartBattleEncounterWithID(FName BattleID, bool bInIsEliteBattle, UDataTable* SourceBattleDataTable)
{
	PendingBattleID = BattleID;
	PendingBattleDataTable = SourceBattleDataTable;

	// 새 전투 개시이므로 이전 전투의 종료 처리 플래그를 리셋
	bBattleFinishedHandled = false;

	// 화면 페이드아웃을 조우 시작과 동시에(정리/스폰보다 먼저) 걸어둔다. 노드를 클릭하면 클라이언트
	// 쪽 지도 UI는 즉시 사라지는데, 실제로 전투 카메라로 전환되기까지는 서버 RPC + 캐릭터 스폰
	// 지연(RegisterCombatantsAndStartBattle의 0.2초 대기 등)이 남아있어, 그 사이 화면에 아직
	// 배틀 카메라가 아닌 캐릭터 기본 시점(카메라 컴포넌트가 없어 엔진 기본 폴백 뷰)이 잠깐
	// 노출되던 문제를 막기 위해 최대한 일찍 페이드아웃을 시작한다. FadeToBattleCamera는 이 페이드가
	// 이미 진행 중이라고 가정하고 다시 걸지 않는다(중복 호출 시 알파가 순간적으로 되감겨 화면이
	// 다시 보였다가 재차 어두워지는 깜빡임이 생기므로).
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, BattleCameraFadeOutTime, FLinearColor::Black, false, true);
		}
	}

	// 층마다 반복되는 전투이므로 BattleManager/스폰된 몬스터는 조우마다 새로 초기화한다.
	ClearPreviousEncounter();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;

	// TSubclassOf<->UClass* 양방향 암시적 변환 때문에 삼항연산자로 쓰면 "ambiguous conditional
	// expression" 컴파일 에러가 나므로, UClass* 로 먼저 명시적으로 뽑아낸 뒤 널 체크한다.
	UClass* BattleManagerClassToSpawn = BattleManagerClass.Get();
	if (!BattleManagerClassToSpawn)
	{
		BattleManagerClassToSpawn = ACNF_BattleManager::StaticClass();
	}
	BattleManagerInstance = GetWorld()->SpawnActor<ACNF_BattleManager>(BattleManagerClassToSpawn, SpawnParams);
	if (!BattleManagerInstance)
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] BattleManager 스폰 실패!"));
		return;
	}
	BattleManagerInstance->OnBattleFinished.AddDynamic(this, &ACNF_GameMode::HandleBattleFinished);
	BattleManagerInstance->bIsEliteBattle = bInIsEliteBattle;

	// 캐릭터들의 BeginPlay(DeckComponent 덱 주입 포함)가 끝난 뒤 실행되도록 한 프레임 이상 지연시켜 전투를 개시한다.
	GetWorldTimerManager().SetTimer(
		CombatStartTimerHandle,
		this,
		&ACNF_GameMode::RegisterCombatantsAndStartBattle,
		0.2f,
		false);
}

// ─────────────────────────────────────────────────────────────────────────────
// ResolveBattleID
// NodeType/StageIndex 로부터 이번 조우에 쓸 BattleID(BattleDataTable Row)를 결정한다.
// ─────────────────────────────────────────────────────────────────────────────
FName ACNF_GameMode::ResolveBattleID(ECNF_NodeType NodeType, int32 InStageIndex) const
{
	if (!BattleDataTable)
	{
		return TestBattleID;
	}

	const TArray<FName> AllRowNames = BattleDataTable->GetRowNames();
	if (AllRowNames.IsEmpty())
	{
		return TestBattleID;
	}

	// 1. 현재 스테이지 내 실제 바벨 탑 층수 계산 (1~101층)
	int32 CurrentFloor = (InStageIndex - 1) * 10 + 1;
	if (NodeManagerInstance)
	{
		CurrentFloor = (NodeManagerInstance->StageIndex - 1) * NodeManagerInstance->FloorsPerStage + NodeManagerInstance->FloorInStage;
	}
	CurrentFloor = FMath::Max(1, CurrentFloor);

	const ECNF_TowerTheme CurrentTheme = FCNF_TowerThemeHelper::GetThemeForFloor(CurrentFloor);
	const FString ThemePrefix = FCNF_TowerThemeHelper::GetThemePrefix(CurrentTheme);
	const bool bIsBossNode = (NodeType == ECNF_NodeType::Boss);
	const bool bIsFloor1 = (CurrentFloor == 1);

	TArray<FName> Floor1Matches;
	TArray<FName> StrictThemeMatches;
	TArray<FName> PrefixMatches;
	TArray<FName> GenericCombatRows;

	for (const FName& RowName : AllRowNames)
	{
		const FCNF_BattleDataRow* Row = BattleDataTable->FindRow<FCNF_BattleDataRow>(RowName, TEXT("ResolveBattleID"));
		const FString RowStr = RowName.ToString();

		// 보스 노드일 때는 보스 행만, 일반 노드일 때는 일반 행만
		const bool bRowIsBoss = Row ? Row->bIsBossEncounter : RowStr.Contains(TEXT("Boss"), ESearchCase::IgnoreCase);
		if (bRowIsBoss != bIsBossNode)
		{
			continue;
		}

		if (Row)
		{
			// 1-1 층 진입 시: MinFloor > 1 설정된 여두목/엘리트 계열 강한 몬스터는 1-1층 조우에서 100% 제외!
			if (bIsFloor1 && Row->MinFloor > 1)
			{
				continue;
			}

			// 1-1 층 전용 쉬운 스타트 조우 수집
			if (bIsFloor1 && Row->bIsFloor1Encounter)
			{
				Floor1Matches.Add(RowName);
			}

			// ⭐️ 1단계: 테마가 일치하는 행 (에넘 지정)
			if (Row->Theme == CurrentTheme)
			{
				StrictThemeMatches.Add(RowName);
			}
			// ⭐️ 2단계: 커스텀 층수 범위(MinFloor~MaxFloor)가 세팅되어 있고 현재 층이 포함되는 경우
			else if (Row->MinFloor > 1 || Row->MaxFloor < 100)
			{
				if (CurrentFloor >= Row->MinFloor && CurrentFloor <= Row->MaxFloor)
				{
					StrictThemeMatches.Add(RowName);
				}
			}
		}

		// ⭐️ 3단계: 행 이름 접두사 일치 (예: "Library_Battle_01", "Ocean_Battle_01")
		if (RowStr.StartsWith(ThemePrefix, ESearchCase::IgnoreCase))
		{
			PrefixMatches.Add(RowName);
		}

		GenericCombatRows.Add(RowName);
	}

	// 우선순위 0: 1-1 층 진입 시 bIsFloor1Encounter 로 지정된 쉬운 스타트 조우 최우선 선택
	if (bIsFloor1 && !Floor1Matches.IsEmpty())
	{
		const FName PickedID = Floor1Matches[FMath::RandRange(0, Floor1Matches.Num() - 1)];
		UE_LOG(LogCNF, Log, TEXT("[GameMode] 1-1층 전용 시작 조우 선택: %s"), *PickedID.ToString());
		return PickedID;
	}

	// 우선순위 1: Theme 에넘 또는 MinFloor~MaxFloor 커스텀 범위가 정밀 일치하는 행
	if (!StrictThemeMatches.IsEmpty())
	{
		const FName PickedID = StrictThemeMatches[FMath::RandRange(0, StrictThemeMatches.Num() - 1)];
		UE_LOG(LogCNF, Log, TEXT("[GameMode] 테마(%s) 정밀 일치 조우 선택: %s (Floor=%d)"),
			*FCNF_TowerThemeHelper::GetThemeNameKR(CurrentTheme), *PickedID.ToString(), CurrentFloor);
		return PickedID;
	}

	// 우선순위 2: 행 이름 접두사("Library_", "Ocean_")가 일치하는 행
	if (!PrefixMatches.IsEmpty())
	{
		const FName PickedID = PrefixMatches[FMath::RandRange(0, PrefixMatches.Num() - 1)];
		UE_LOG(LogCNF, Log, TEXT("[GameMode] 접두사(%s) 일치 조우 선택: %s"), *ThemePrefix, *PickedID.ToString());
		return PickedID;
	}

	// 우선순위 3: 폴백 일반 조우
	if (!GenericCombatRows.IsEmpty())
	{
		const FName PickedID = GenericCombatRows[FMath::RandRange(0, GenericCombatRows.Num() - 1)];
		UE_LOG(LogCNF, Log, TEXT("[GameMode] 일반 폴백 조우 선택: %s"), *PickedID.ToString());
		return PickedID;
	}

	return TestBattleID;
}

// ─────────────────────────────────────────────────────────────────────────────
// ClearPreviousEncounter
// 이전 조우에서 남은 BattleManager/몬스터 잔해를 정리한다. 층마다 반복 전투를 지원하기 위해 필요.
//
// Destroy() 를 즉시 호출하지 않고 SetLifeSpan 으로 한 틱 미뤄서 파괴한다: 승리 판정은
// (플레이어가 마지막 몹을 카드로 처치한 경우) 그 몹 자신의 사망 콜백
// (AttributeSet::OnOutOfHealth → CharacterBase::HandleDeath → BattleManager::CheckWinCondition
// → Multicast_OnBattleFinished → GameMode::HandleBattleFinished → NodeManager → 여기)
// 콜스택 안에서 동기적으로 이어질 수 있다. 그 상태에서 그 몹/BattleManager를 즉시 Destroy() 하면
// 아직 되감기 중인 자기 자신의 콜스택을 파괴하는 재진입 문제가 생길 수 있어 한 프레임 지연시킨다.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::ClearPreviousEncounter()
{
	for (const TObjectPtr<ACNF_CharacterBase>& OldMonster : SpawnedMonsters)
	{
		if (OldMonster)
		{
			// 🛡️ 컨트롤러 액터 메모리 누수 방지: 폰과 함께 컨트롤러도 안전하게 소멸
			if (AController* Ctrl = OldMonster->GetController())
			{
				Ctrl->SetLifeSpan(0.01f);
			}
			OldMonster->SetLifeSpan(0.01f);
		}
	}
	SpawnedMonsters.Empty();
	MonsterSlots.Empty();
	MonsterSlotScales.Empty();

	if (BattleManagerInstance)
	{
		BattleManagerInstance->SetLifeSpan(0.01f);
		BattleManagerInstance = nullptr;
	}
	ACNF_BattleManager::ResetActiveInstance();
}

// ─────────────────────────────────────────────────────────────────────────────
// RegisterCombatantsAndStartBattle
// 레벨에 존재하는 캐릭터(플레이어)를 먼저 등록하고, TryStartBattleEvent 로 몹을 스폰·등록한 뒤 전투를 개시한다.
// TryStartBattleEvent 가 실패하면(BattleID 미조회 등) 전투를 시작하지 않는다 - 적 없이 시작되면
// 플레이어가 턴을 넘기는 즉시 자동 승리 판정이 나버리는 문제를 방지.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::RegisterCombatantsAndStartBattle()
{
	if (!BattleManagerInstance)
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameMode] RegisterCombatantsAndStartBattle 스킵: BattleManagerInstance가 null"));
		return;
	}

	TArray<AActor*> FoundCharacters;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACNF_CharacterBase::StaticClass(), FoundCharacters);

	for (AActor* Actor : FoundCharacters)
	{
		if (ACNF_CharacterBase* Character = Cast<ACNF_CharacterBase>(Actor))
		{
			BattleManagerInstance->RegisterCombatant(Character);
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[GameMode] 참전자 %d명 등록 완료 → 화면 암전 후 몹 조우 스폰 예정(BattleID=%s)"),
		FoundCharacters.Num(), *PendingBattleID.ToString());

	// 화면이 완전히 암전된 뒤에야 몬스터를 스폰한다 - 그래야 몬스터/체력바가 아직 전환 전인
	// 구 카메라 화면 위로 노출되는 미완성 화면이 보이지 않는다.
	FadeToBattleCamera([this]()
	{
		if (BattleManagerInstance)
		{
			BattleManagerInstance->StartBattle();
		}
	});
}

// 맵에서 BattleCameraTag를 가진 ACNF_BattleCamera를 찾아 캐싱한다.
void ACNF_GameMode::FindBattleCameraActorInLevel()
{
	TArray<AActor*> FoundCameras;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACNF_BattleCamera::StaticClass(), FoundCameras);

	for (AActor* FoundCamera : FoundCameras)
	{
		if (FoundCamera && FoundCamera->ActorHasTag(BattleCameraTag))
		{
			BattleCameraActor = Cast<ACNF_BattleCamera>(FoundCamera);
			break;
		}
	}

	if (!BattleCameraActor)
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] FindBattleCameraActorInLevel: 태그 '%s' 카메라를 맵에서 찾지 못함"),
			*BattleCameraTag.ToString());
		return;
	}

	// 던전 진입 시점부터 항상 이 카메라만 사용한다. ACNF_CharacterBase에는 카메라 컴포넌트가
	// 없어서, 뷰 타겟이 캐릭터로 돌아가면 엔진 기본 폴백 시점(의도치 않은 각도/줌)이 그대로
	// 노출되는 문제가 있었다 - 그래서 전투 종료 후에도 더 이상 캐릭터로 되돌리지 않고
	// (DeactivateBattleCamera 제거) 계속 이 카메라에 머무르도록 한다.
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetViewTarget(BattleCameraActor);
	}
}

// 맵에서 MonsterSpawnPointTag를 가진 ACNF_MonsterSpawnPoint를 찾아 캐싱한다(여러 개 있으면 첫
// 번째만 사용). 하나도 없으면 GetMonsterSpawnTransform이 예전 방식(플레이어 기준 계산)으로 폴백한다.
void ACNF_GameMode::FindMonsterSpawnPointInLevel()
{
	TArray<AActor*> FoundPoints;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACNF_MonsterSpawnPoint::StaticClass(), FoundPoints);

	for (AActor* FoundPoint : FoundPoints)
	{
		if (FoundPoint && FoundPoint->ActorHasTag(MonsterSpawnPointTag))
		{
			MonsterSpawnPointActor = Cast<ACNF_MonsterSpawnPoint>(FoundPoint);
			break;
		}
	}

	if (!MonsterSpawnPointActor)
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameMode] FindMonsterSpawnPointInLevel: 태그 '%s' 스폰 포인트를 맵에서 찾지 못함 - 플레이어 기준 계산으로 폴백"),
			*MonsterSpawnPointTag.ToString());
	}
}

// 맵에서 StageBackgroundTag를 가진 ACNF_StageBackground를 찾아 캐싱한다(여러 개 있으면 첫 번째만
// 사용). 하나도 없으면 UpdateStageBackground가 그냥 아무 일도 하지 않는다(경고 로그만 남김).
void ACNF_GameMode::FindStageBackgroundActorInLevel()
{
	TArray<AActor*> FoundBackgrounds;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACNF_StageBackground::StaticClass(), FoundBackgrounds);

	for (AActor* FoundBackground : FoundBackgrounds)
	{
		if (FoundBackground && FoundBackground->ActorHasTag(StageBackgroundTag))
		{
			StageBackgroundActor = Cast<ACNF_StageBackground>(FoundBackground);
			break;
		}
	}

	if (!StageBackgroundActor)
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameMode] FindStageBackgroundActorInLevel: 태그 '%s' 배경 액터를 맵에서 찾지 못함 - 스테이지 전환 시 배경이 바뀌지 않음"),
			*StageBackgroundTag.ToString());
	}
}

// InStageIndex로부터 층 테마를 구해 StageBackgroundActor에 적용한다.
void ACNF_GameMode::UpdateStageBackground(int32 InStageIndex)
{
	if (!StageBackgroundActor)
	{
		return;
	}

	const ECNF_TowerTheme Theme = UCNF_TowerThemeLibrary::GetThemeForStage(InStageIndex);
	StageBackgroundActor->ApplyTheme(Theme);
}

// ─────────────────────────────────────────────────────────────────────────────
// FadeToBattleCamera
// 화면을 먼저 완전히 페이드아웃한 뒤, 암전된 상태에서만 몬스터를 스폰하고 배틀 카메라로 전환한다.
// 페이드아웃 자체는 StartBattleEncounterWithID가 조우 시작 시점에 이미 걸어뒀으므로(가능한 한
// 일찍 화면을 가리기 위함) 여기서 다시 StartCameraFade(0→1)를 호출하지 않는다 - 다시 걸면 진행
// 중이던 알파가 순간적으로 되감겨 화면이 잠깐 다시 보였다가 재차 어두워지는 깜빡임이 생긴다.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::FadeToBattleCamera(TFunction<void()> OnComplete)
{
	GetWorldTimerManager().SetTimer(BattleCameraFadeTimerHandle, [this, OnComplete]()
	{
		// 화면이 완전히 검게 된 뒤에야 몬스터를 스폰한다.
		if (!TryStartBattleEvent(PendingBattleID))
		{
			UE_LOG(LogCNF, Error, TEXT("[GameMode] FadeToBattleCamera: TryStartBattleEvent(%s) 실패 - 전투를 시작하지 않고 페이드인만 진행"),
				*PendingBattleID.ToString());

			// 스폰이 실패해도 화면은 암전 상태로 남으면 안 되므로 원래 뷰로 페이드인만 되돌린다.
			APlayerController* InnerPC = UGameplayStatics::GetPlayerController(this, 0);
			if (InnerPC && InnerPC->PlayerCameraManager)
			{
				InnerPC->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, BattleCameraFadeInTime, FLinearColor::Black, false, true);
			}
			// 🛡️ 전투 개시 실패로 인한 영구 소프트락 방어: 노드 해결 상태를 통보하여 맵으로 정상 복구
			if (NodeManagerInstance)
			{
				NodeManagerInstance->NotifyNodeResolved();
			}
			return;
		}

		ActivateBattleCamera(OnComplete);
	}, BattleCameraFadeOutTime, false);
}

// ─────────────────────────────────────────────────────────────────────────────
// ActivateBattleCamera
//
// 화면이 이미 암전된 상태(FadeToBattleCamera가 보장)를 가정하고, 배틀 화면 (사이드뷰) 로
// 카메라를 전환한 뒤 페이드인하는 함수.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::ActivateBattleCamera(TFunction<void()> OnComplete)
{
	auto RestoreCameraFadeIfStuck = [this]()
	{
		if (APlayerController* FallbackPC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (FallbackPC->PlayerCameraManager)
			{
				FallbackPC->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, BattleCameraFadeInTime, FLinearColor::Black, false, true);
			}
		}
	};

	if (!BattleManagerInstance || !BattleManagerInstance->PlayerCharacter)
	{
		RestoreCameraFadeIfStuck();
		if (OnComplete)
		{
			OnComplete();
		}
		return;
	}

	const bool bHasValidMonster = SpawnedMonsters.ContainsByPredicate(
		[](const TObjectPtr<ACNF_CharacterBase>& Monster) { return Monster != nullptr; });
	if (!bHasValidMonster)
	{
		RestoreCameraFadeIfStuck();
		if (OnComplete)
		{
			OnComplete();
		}
		return;
	}

	if (!BattleCameraActor)
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] ActivateBattleCamera: BattleCameraActor가 없어 전투 카메라로 전환할 수 없음."));
		RestoreCameraFadeIfStuck();
		if (OnComplete)
		{
			OnComplete();
		}
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		if (OnComplete)
		{
			OnComplete();
		}
		return;
	}

	// 화면은 이미 FadeToBattleCamera가 암전시켜 놓은 상태이므로, 그 가려진 사이에 바로 뷰 타겟을
	// 전환하고 페이드인만 시작한다.
	PC->SetViewTarget(BattleCameraActor);

	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, BattleCameraFadeInTime, FLinearColor::Black, false, true);
	}

	// 페이드인까지 완전히 끝난 뒤에 후속 처리(카드 드로우/배틀 HUD 등)를 실행한다.
	if (OnComplete)
	{
		GetWorldTimerManager().SetTimer(BattleCameraFadeTimerHandle, MoveTemp(OnComplete), BattleCameraFadeInTime, false);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// PlayBattleCameraShake
// 실제 흔들림 계산/타이머는 ACNF_BattleCamera 자신이 들고 있으므로, GameMode는 그냥 요청만 전달한다.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::PlayBattleCameraShake(float IntensityScale)
{
	if (!BattleCameraActor)
	{
		return;
	}

	BattleCameraActor->PlayShake(IntensityScale);
}

// ─────────────────────────────────────────────────────────────────────────────
// TryStartBattleEvent
// BattleDataTable 에서 BattleID로 몹 구성(MonsterComposition)을 조회해 각 몬스터를 스폰하고
// BattleManager 에 등록한다. 스폰된 몬스터는 다음 조우 시작 전 정리를 위해 SpawnedMonsters 에 기록된다.
// ─────────────────────────────────────────────────────────────────────────────
ACNF_CharacterBase* ACNF_GameMode::SpawnMonsterAtTransform(FName MonsterID, const FTransform& SpawnTransform)
{
	const FCNF_MonsterDataRow* MonsterRow = MonsterDataTable->FindRow<FCNF_MonsterDataRow>(MonsterID, TEXT("SpawnMonsterAtTransform"));
	if (!MonsterRow)
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameMode] SpawnMonsterAtTransform: MonsterID '%s' 를 찾을 수 없음"), *MonsterID.ToString());
		return nullptr;
	}

	ACNF_CharacterBase* SpawnedMonster = GetWorld()->SpawnActor<ACNF_CharacterBase>(
		DefaultMonsterClass, SpawnTransform.GetLocation(), SpawnTransform.Rotator());
	if (!SpawnedMonster)
	{
		return nullptr;
	}

	ACNF_AIController* AIController = Cast<ACNF_AIController>(SpawnedMonster->GetController());
	if (!AIController)
	{
		AIController = GetWorld()->SpawnActor<ACNF_AIController>();
		AIController->Possess(SpawnedMonster);
	}

	SpawnedMonster->InitializeFromMonsterData(*MonsterRow);
	if (BattleManagerInstance)
	{
		BattleManagerInstance->RegisterCombatant(SpawnedMonster);
	}
	SpawnedMonsters.Add(SpawnedMonster);

	// 아카식 도감(Codex) 몬스터 자동 해금
	if (UCNF_SaveGameSubsystem* SaveSub = GetGameInstance()->GetSubsystem<UCNF_SaveGameSubsystem>())
	{
		SaveSub->UnlockCodexItem(MonsterID, FName(TEXT("Monster")));
	}

	return SpawnedMonster;
}

bool ACNF_GameMode::TryStartBattleEvent(FName BattleID)
{
	if (!HasAuthority() || !BattleManagerInstance || !PendingBattleDataTable || !MonsterDataTable || !DefaultMonsterClass)
	{
		return false;
	}

	const FCNF_BattleDataRow* BattleRow = PendingBattleDataTable->FindRow<FCNF_BattleDataRow>(
		BattleID, TEXT("TryStartBattleEvent"));
	if (!BattleRow)
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] %s에서 BattleID '%s' 를 찾을 수 없음"),
			*PendingBattleDataTable->GetName(), *BattleID.ToString());
		return false;
	}

	PendingMonsterQueue.Empty();

	// 몬스터 배치: 최초 MaxVisibleMonsters 마리만 즉시 스폰, 나머지는 대기열로
	TArray<FName> VisibleMonsterIDs;
	for (const FName& MonsterID : BattleRow->MonsterComposition)
	{
		if (VisibleMonsterIDs.Num() >= MaxVisibleMonsters)
		{
			PendingMonsterQueue.Add(MonsterID);
			continue;
		}
		VisibleMonsterIDs.Add(MonsterID);
	}

	// 뒤 슬롯 위치가 앞 슬롯들의 크기에 따라 달라지므로, 스폰 전에 슬롯별 스케일을 먼저 모은다.
	TArray<float> SlotSpriteScales;
	for (const FName& MonsterID : VisibleMonsterIDs)
	{
		const FCNF_MonsterDataRow* MonsterRow = MonsterDataTable->FindRow<FCNF_MonsterDataRow>(MonsterID, TEXT("TryStartBattleEvent"), false);
		SlotSpriteScales.Add(MonsterRow ? MonsterRow->SpriteScale : 1.0f);
	}

	MonsterSlots.Init(nullptr, VisibleMonsterIDs.Num());
	MonsterSlotScales = SlotSpriteScales;
	for (int32 SpawnIndex = 0; SpawnIndex < VisibleMonsterIDs.Num(); ++SpawnIndex)
	{
		MonsterSlots[SpawnIndex] = SpawnMonsterAtTransform(VisibleMonsterIDs[SpawnIndex], GetMonsterSpawnTransform(SpawnIndex, SlotSpriteScales));
	}

	return true;
}

void ACNF_GameMode::ScheduleRefillFromQueue(ACNF_CharacterBase* DeadMonster, float DelaySeconds)
{
	// 죽은 몹은 증원 여부와 상관없이 바로 슬롯에서 빼서, 다른 슬롯 증원 시 이웃으로 계산되지 않게 한다.
	// 딜레이 동안 시체 액터가 사라질 수 있으므로 슬롯 번호는 지금 확정해 둔다.
	const int32 SlotIndex = MonsterSlots.IndexOfByPredicate([DeadMonster](const TWeakObjectPtr<ACNF_CharacterBase>& Slot)
	{
		return Slot.Get() == DeadMonster;
	});
	if (SlotIndex != INDEX_NONE)
	{
		MonsterSlots[SlotIndex] = nullptr;
	}

	if (!HasAuthority() || PendingMonsterQueue.IsEmpty() || !BattleManagerInstance || BattleManagerInstance->IsBattleFinished())
	{
		return;
	}

	PendingMonsterRefillTimerHandles.RemoveAll([this](const FTimerHandle& Handle)
	{
		return !GetWorldTimerManager().IsTimerActive(Handle);
	});
	FTimerHandle NewHandle;
	GetWorldTimerManager().SetTimer(
		NewHandle,
		FTimerDelegate::CreateUObject(this, &ACNF_GameMode::TryRefillFromQueue, SlotIndex),
		FMath::Max(0.05f, DelaySeconds),
		false);
	PendingMonsterRefillTimerHandles.Add(NewHandle);
}

void ACNF_GameMode::CancelPendingRefill()
{
	for (FTimerHandle Handle : PendingMonsterRefillTimerHandles)
	{
		GetWorldTimerManager().ClearTimer(Handle);
	}
	PendingMonsterRefillTimerHandles.Empty();
}

bool ACNF_GameMode::HasActiveRefillTimer() const
{
	return PendingMonsterRefillTimerHandles.ContainsByPredicate([this](const FTimerHandle& Handle)
	{
		return GetWorldTimerManager().IsTimerActive(Handle);
	});
}

// ─────────────────────────────────────────────────────────────────────────────
// TryRefillFromQueue
// 몹 사망으로 빈 자리에 PendingMonsterQueue 맨 앞 몹을 스폰한다.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::TryRefillFromQueue(int32 SlotIndex)
{
	PendingMonsterRefillTimerHandles.RemoveAll([this](const FTimerHandle& Handle)
	{
		return !GetWorldTimerManager().IsTimerActive(Handle);
	});

	if (!HasAuthority() || PendingMonsterQueue.IsEmpty() || !BattleManagerInstance || BattleManagerInstance->IsBattleFinished())
	{
		return;
	}

	const FName NextMonsterID = PendingMonsterQueue[0];
	PendingMonsterQueue.RemoveAt(0);

	if (!MonsterSlots.IsValidIndex(SlotIndex) || MonsterSlots[SlotIndex].IsValid())
	{
		SlotIndex = MonsterSlots.IndexOfByPredicate([](const TWeakObjectPtr<ACNF_CharacterBase>& Slot) { return !Slot.IsValid(); });
	}

	// 🛡️ 빈 슬롯이 존재하지 않을 경우 꺼낸 몬스터 ID를 큐 맨 앞에 원상 복구하고 다음 기회로 지연
	if (!MonsterSlots.IsValidIndex(SlotIndex))
	{
		PendingMonsterQueue.Insert(NextMonsterID, 0);
		UE_LOG(LogCNF, Warning, TEXT("[GameMode] TryRefillFromQueue: 가용 빈 슬롯이 없어 몬스터(%s)를 큐로 되돌림"), *NextMonsterID.ToString());
		return;
	}

	const FCNF_MonsterDataRow* MonsterRow = MonsterDataTable ? MonsterDataTable->FindRow<FCNF_MonsterDataRow>(NextMonsterID, TEXT("TryRefillFromQueue"), false) : nullptr;
	const float NewSpriteScale = MonsterRow ? MonsterRow->SpriteScale : 1.0f;
	const FTransform SpawnTransform = MonsterSlots.IsValidIndex(SlotIndex)
		? GetRefillSpawnTransform(SlotIndex, NewSpriteScale)
		: GetMonsterSpawnTransform(0);

	ACNF_CharacterBase* Spawned = SpawnMonsterAtTransform(NextMonsterID, SpawnTransform);
	if (Spawned && MonsterSlots.IsValidIndex(SlotIndex))
	{
		MonsterSlots[SlotIndex] = Spawned;
		MonsterSlotScales[SlotIndex] = NewSpriteScale;
	}
	if (!Spawned && BattleManagerInstance)
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameMode] TryRefillFromQueue: 몬스터(%s) 스폰 실패"), *NextMonsterID.ToString());
		if (!PendingMonsterQueue.IsEmpty())
		{
			// 남은 증원 몬스터가 있으면 즉시 다음 증원 스폰을 스케줄링하여 큐 고착 및 턴 전환 소프트락 방지.
			// 이 경로는 스폰 자체가 실패해 Spawned가 nullptr인 경우라 넘길 죽은 몬스터 액터가 없다 -
			// nullptr을 넘기면 첫 번째 빈 슬롯(실패한 슬롯 포함)으로 재시도가 예약된다.
			ScheduleRefillFromQueue(nullptr, 0.1f);
		}
		else
		{
			// 큐가 완전히 비었을 때 승패 판정 수행
			BattleManagerInstance->CheckWinCondition();
		}
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// StartEventNode
// EventManagerInstance::EventDataTable 에서 무작위 이벤트를 골라 이벤트방을 시작한다.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::StartEventNode()
{
	if (!EventManagerInstance || !EventManagerInstance->EventDataTable)
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] StartEventNode: EventManagerInstance/EventDataTable 미설정 - 노드를 즉시 통과시킴"));
		if (NodeManagerInstance)
		{
			NodeManagerInstance->NotifyNodeResolved();
		}
		return;
	}


	const TArray<FName> AllRowNames = EventManagerInstance->EventDataTable->GetRowNames();
	if (AllRowNames.IsEmpty())
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] StartEventNode: EventDataTable에 행이 없음 - 노드를 즉시 통과시킴"));
		if (NodeManagerInstance)
		{
			NodeManagerInstance->NotifyNodeResolved();
		}
		return;
	}

	// ⭐️ 슬더스 방식: 아직 보지 않은 이벤트 우선 필터링 (중복 연속 출현 방지)
	TArray<FName> UnseenEventIDs;
	for (const FName& Candidate : AllRowNames)
	{
		if (!SeenEventIDs.Contains(Candidate))
		{
			UnseenEventIDs.Add(Candidate);
		}
	}

	// 모든 이벤트를 한 번씩 다 경험했으면 히스토리를 리셋하고 재사용
	if (UnseenEventIDs.IsEmpty())
	{
		SeenEventIDs.Empty();
		UnseenEventIDs = AllRowNames;
	}

	// 안 본 이벤트 중에서 무작위 1개 선택
	const FName EventID = UnseenEventIDs[FMath::RandRange(0, UnseenEventIDs.Num() - 1)];
	SeenEventIDs.Add(EventID);

	UE_LOG(LogCNF, Log, TEXT("[GameMode] 슬더스 방식 무작위 미스테리 이벤트 선택: %s (남은 이벤트 풀: %d개)"),
		*EventID.ToString(), UnseenEventIDs.Num() - 1);

	EventManagerInstance->StartEvent(EventID);
}

void ACNF_GameMode::HandleEventFinished()
{
	UE_LOG(LogCNF, Log, TEXT("[GameMode] 이벤트방 종료 통보 수신 ➔ 다음 층 전이"));
	if (NodeManagerInstance)
	{
		NodeManagerInstance->NotifyNodeResolved();
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// StartShopNode / HandleShopFinished
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::StartShopNode()
{
	UE_LOG(LogCNF, Log, TEXT("[GameMode] 상점 노드 시작"));
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		if (NodeManagerInstance)
		{
			NodeManagerInstance->NotifyNodeResolved();
		}
		return;
	}

	UClass* ClassToSpawn = ShopWidgetClass.Get();
	if (!ClassToSpawn)
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameMode] ShopWidgetClass가 지정되지 않아 기본 C++ 클래스로 폴백합니다."));
		ClassToSpawn = UCNF_ShopUI::StaticClass();
	}

	if (UCNF_ShopUI* ShopWidget = CreateWidget<UCNF_ShopUI>(PC, ClassToSpawn))
	{
		ShopWidget->OnShopClosed.AddUniqueDynamic(this, &ACNF_GameMode::HandleShopFinished);
		ShopWidget->AddToViewport(10);
		ShopWidget->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] ShopWidget 생성 실패 - 노드를 즉시 통과시킴"));
		if (NodeManagerInstance)
		{
			NodeManagerInstance->NotifyNodeResolved();
		}
	}
}

void ACNF_GameMode::HandleShopFinished()
{
	UE_LOG(LogCNF, Log, TEXT("[GameMode] 상점 종료 통보 수신 ➔ 다음 층 전이"));
	if (NodeManagerInstance)
	{
		NodeManagerInstance->NotifyNodeResolved();
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// StartCampfireNode / HandleCampfireFinished
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_GameMode::StartCampfireNode()
{
	UE_LOG(LogCNF, Log, TEXT("[GameMode] 모닥불(휴식터) 노드 시작"));
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		if (NodeManagerInstance)
		{
			NodeManagerInstance->NotifyNodeResolved();
		}
		return;
	}

	UClass* ClassToSpawn = CampfireWidgetClass.Get();
	if (!ClassToSpawn)
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameMode] CampfireWidgetClass가 지정되지 않아 기본 C++ 클래스로 폴백합니다."));
		ClassToSpawn = UCNF_CampfireRestUI::StaticClass();
	}

	if (UCNF_CampfireRestUI* CampfireWidget = CreateWidget<UCNF_CampfireRestUI>(PC, ClassToSpawn))
	{
		CampfireWidget->OnCampfireCompleted.AddUniqueDynamic(this, &ACNF_GameMode::HandleCampfireFinished);
		CampfireWidget->AddToViewport(10);
		CampfireWidget->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] CampfireWidget 생성 실패 - 노드를 즉시 통과시킴"));
		if (NodeManagerInstance)
		{
			NodeManagerInstance->NotifyNodeResolved();
		}
	}
}

void ACNF_GameMode::HandleCampfireFinished()
{
	UE_LOG(LogCNF, Log, TEXT("[GameMode] 모닥불(휴식터) 종료 통보 수신 ➔ 다음 층 전이"));
	if (NodeManagerInstance)
	{
		NodeManagerInstance->NotifyNodeResolved();
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// GenerateRoomReward
// 전투 없이 보상만 생성한다. BattleManager::GenerateBattleReward() 로직(골드/카드3장/포션 Pity)을
// 그대로 재사용하기 위해 임시 BattleManager 를 하나 스폰해서 위임하고 곧바로 정리한다.
// 보상방은 전투가 아니므로 유물(엘리트/보스 전용 보상)은 지급하지 않는다.
// ─────────────────────────────────────────────────────────────────────────────
FCNF_BattleReward ACNF_GameMode::GenerateRoomReward()
{
	if (BattleManagerInstance)
	{
		return BattleManagerInstance->GenerateBattleReward();
	}

	UClass* BMClass = BattleManagerClass.Get();
	if (!BMClass)
	{
		BMClass = ACNF_BattleManager::StaticClass();
	}

	ACNF_BattleManager* TempBattleManager = GetWorld()->SpawnActor<ACNF_BattleManager>(BMClass);
	if (!TempBattleManager)
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] GenerateRoomReward: 임시 BattleManager 스폰 실패"));
		return FCNF_BattleReward();
	}

	TArray<AActor*> FoundCharacters;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACNF_CharacterBase::StaticClass(), FoundCharacters);
	for (AActor* Actor : FoundCharacters)
	{
		if (ACNF_CharacterBase* Character = Cast<ACNF_CharacterBase>(Actor))
		{
			if (Character->GetTeamID() == 0)
			{
				TempBattleManager->RegisterCombatant(Character);
				break;
			}
		}
	}

	TempBattleManager->bIsEliteBattle = false;
	const FCNF_BattleReward Reward = TempBattleManager->GenerateBattleReward();

	// ClearPreviousEncounter 와 동일한 이유로 즉시 Destroy 대신 한 틱 지연 파괴
	TempBattleManager->SetLifeSpan(0.01f);

	return Reward;
}

void ACNF_GameMode::HandleBattleFinished(bool bIsPlayerVictory, FCNF_BattleReward RewardData)
{
	if (bBattleFinishedHandled)
	{
		return;
	}
	bBattleFinishedHandled = true;

	// 전투가 끝나도 카메라는 계속 배틀 카메라에 머무른다(FindBattleCameraActorInLevel 참고) -
	// 캐릭터로 되돌리지 않는다.

	UE_LOG(LogCNF, Log, TEXT("[GameMode] 전투 종료: %s (Gold=%d, 카드후보=%d장, 물약=%s)"),
		bIsPlayerVictory ? TEXT("승리") : TEXT("패배"),
		RewardData.GoldReward,
		RewardData.CardDraftOptions.Num(),
		RewardData.bHasPotionReward ? TEXT("있음") : TEXT("없음"));

	UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance());
	if (!GI)
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] HandleBattleFinished: GameInstance 캐스트 실패"));
		return;
	}

	if (!bIsPlayerVictory)
	{
		HandlePlayerDefeat();
		return;
	}

	// 승리 시 슬레이 더 스파이어 스타일 전투 보상 화면(CombatRewardScreen)으로 보상 데이터 전달.
	// 단, 이벤트 전투(TriggerBattleID) 승리에 인챈트 보너스가 걸려 있으면 카드 선택 모달을 먼저 띄우고,
	// 그 선택이 끝난 뒤에 기본 보상 화면을 이어서 띄운다 (기본 보상은 그대로 유지, 인챈트는 추가 보너스).
	if (EventManagerInstance && EventManagerInstance->HasPendingBattleEnchantment())
	{
		EventManagerInstance->GrantPendingBattleEnchantment(
			FSimpleDelegate::CreateUObject(this, &ACNF_GameMode::PresentBattleVictoryReward, RewardData));
		return;
	}

	PresentBattleVictoryReward(RewardData);
}

void ACNF_GameMode::PresentBattleVictoryReward(FCNF_BattleReward RewardData)
{
	if (NodeManagerInstance)
	{
		NodeManagerInstance->PresentRoomReward(RewardData);

		UE_LOG(LogCNF, Log, TEXT("[GameMode] 승리 보상 화면(CombatRewardScreen) 호출 완료 (Gold=%d, 카드=%d장, 물약=%s, 유물=%s)"),
			RewardData.GoldReward,
			RewardData.CardDraftOptions.Num(),
			RewardData.bHasPotionReward ? *RewardData.PotionIDReward.ToString() : TEXT("없음"),
			RewardData.bHasRelicReward ? *RewardData.RelicReward.RelicID.ToString() : TEXT("없음"));
	}
	else
	{
		UE_LOG(LogCNF, Error, TEXT("[GameMode] HandleBattleFinished: NodeManagerInstance가 null"));
	}
}

void ACNF_GameMode::TransitionToLevel(FName LevelName)
{
	// 지정된 레벨로 즉시 전환 (카메라 페이드 및 트랜지션 연출은 선행 플로우/서브시스템에서 처리됨)
	UGameplayStatics::OpenLevel(this, LevelName);
}

void ACNF_GameMode::HandlePlayerDefeat()
{
	UE_LOG(LogCNF, Log, TEXT("[GameMode] 패배 처리: 세션 리셋 후 Hall(%s)로 이동"), *HallLevelName.ToString());
	if (EventManagerInstance)
	{
		// 이벤트 전투에서 패배했거나 이벤트 도중 사망했다면 대기 중이던 승리 보너스 인챈트는 정리한다.
		EventManagerInstance->ClearPendingBattleEnchantment();
	}
	if (NodeManagerInstance)
	{
		// 🛡️ 노드 매니저의 대기 중이던 보상 상태 안전 초기화
		NodeManagerInstance->PendingRoomReward = FCNF_BattleReward();
	}
	if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
	{
		GI->ResetSession();
	}
	TransitionToLevel(HallLevelName);
}

