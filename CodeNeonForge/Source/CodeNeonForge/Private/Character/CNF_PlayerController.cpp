// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_PlayerController.h"
#include "CodeNeonForge.h"
#include "Character/CNF_CharacterBase.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_NodeManager.h"
#include "Core/CNF_GameInstance.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_PotionComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Subsystem/CNF_UISFXSubsystem.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "Data/CNF_CardDataRow.h"
#include "AbilitySystemComponent.h"
#include "GameplayTagContainer.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"

ACNF_PlayerController::ACNF_PlayerController()
{
#if !UE_BUILD_SHIPPING
	static ConstructorHelpers::FClassFinder<UUserWidget> CheatMenuFinder(TEXT("/Game/UI/WBP_DebugCheatMenu"));
	if (CheatMenuFinder.Succeeded())
	{
		DebugCheatMenuClass = CheatMenuFinder.Class;
	}
#endif
}

void ACNF_PlayerController::BeginPlay()
{
	Super::BeginPlay();

	// UI(마우스 조작)를 유지하면서도 F12 디버그 메뉴 및 단축키 키보드 입력을 정상 수신하기 위해 GameAndUI 모드로 설정
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	bShowMouseCursor = true;

	UE_LOG(LogCNF, Log, TEXT("[PlayerController] BeginPlay: %s (IsLocalController=%s)"),
		*GetName(), IsLocalController() ? TEXT("true") : TEXT("false"));
}

void ACNF_PlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

#if !UE_BUILD_SHIPPING
	if (InputComponent)
	{
		InputComponent->BindKey(DebugToggleKey, IE_Pressed, this, &ACNF_PlayerController::ToggleDebugMenu);
	}
#endif
}

void ACNF_PlayerController::ToggleDebugMenu()
{
#if !UE_BUILD_SHIPPING
	if (!IsLocalController())
	{
		return;
	}

	if (!DebugCheatMenuInstance || !DebugCheatMenuInstance->IsInViewport())
	{
		if (!DebugCheatMenuInstance)
		{
			if (DebugCheatMenuClass)
			{
				DebugCheatMenuInstance = CreateWidget<UUserWidget>(this, DebugCheatMenuClass);
			}
		}

		if (DebugCheatMenuInstance)
		{
			if (!DebugCheatMenuInstance->IsInViewport())
			{
				DebugCheatMenuInstance->AddToViewport(999);
			}
			DebugCheatMenuInstance->SetVisibility(ESlateVisibility::Visible);
			UE_LOG(LogCNF, Log, TEXT("[PlayerController] 디버그 메뉴 표시 (Z-Order: 999)"));
		}
		else
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] DebugCheatMenuClass가 지정되지 않았습니다!"));
		}
	}
	else
	{
		if (DebugCheatMenuInstance->IsVisible())
		{
			DebugCheatMenuInstance->SetVisibility(ESlateVisibility::Collapsed);
			DebugCheatMenuInstance->RemoveFromParent();
			FInputModeGameAndUI InputMode;
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			InputMode.SetHideCursorDuringCapture(false);
			SetInputMode(InputMode);
			bShowMouseCursor = true;
			UE_LOG(LogCNF, Log, TEXT("[PlayerController] 디버그 메뉴 숨김 및 제거"));
		}
		else
		{
			DebugCheatMenuInstance->SetVisibility(ESlateVisibility::Visible);
			UE_LOG(LogCNF, Log, TEXT("[PlayerController] 디버그 메뉴 표시"));
		}
	}
#endif
}



ACNF_BattleManager* ACNF_PlayerController::GetBattleManager() const
{
	return ACNF_BattleManager::Get(this);
}

ACNF_NodeManager* ACNF_PlayerController::GetNodeManager() const
{
	return ACNF_NodeManager::Get(this);
}

bool ACNF_PlayerController::IsPlayerInActiveShopNode() const
{
	ACNF_NodeManager* NM = GetNodeManager();
	if (!NM || NM->IsAwaitingMapSelection() || NM->IsAwaitingStageClearChoice() || NM->IsAwaitingRewardChoice())
	{
		return false;
	}

	FCNF_MapNode CurrentNode;
	if (!NM->FindMapNode(NM->FloorInStage - 1, NM->CurrentMapColumn, CurrentNode))
	{
		return false;
	}

	return CurrentNode.NodeType == ECNF_NodeType::Shop;
}

bool ACNF_PlayerController::IsPlayerInActiveCampfireNode() const
{
	ACNF_NodeManager* NM = GetNodeManager();
	if (!NM || NM->IsAwaitingMapSelection() || NM->IsAwaitingStageClearChoice() || NM->IsAwaitingRewardChoice())
	{
		return false;
	}

	FCNF_MapNode CurrentNode;
	if (!NM->FindMapNode(NM->FloorInStage - 1, NM->CurrentMapColumn, CurrentNode))
	{
		return false;
	}

	return CurrentNode.NodeType == ECNF_NodeType::Campfire;
}

// ─── Server_PlayCardAbility ─────────────────────

bool ACNF_PlayerController::Server_PlayCardAbility_Validate(int32 HandIndex, ACNF_CharacterBase* TargetChar, FName ExpectedCardID)
{
	// 🛡️ 기본 패킷 무결성 검증 (빈 카드 ID 및 비정상 손패 인덱스 전송 방어)
	return !ExpectedCardID.IsNone() && HandIndex >= 0 && HandIndex < 20;
}

void ACNF_PlayerController::Server_PlayCardAbility_Implementation(int32 HandIndex, ACNF_CharacterBase* TargetChar, FName ExpectedCardID)
{
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 카드 사용 요청: HandIndex=%d, ExpectedCardID=%s, Target=%s"),
		HandIndex, *ExpectedCardID.ToString(), TargetChar ? *TargetChar->GetName() : TEXT("없음"));

	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	if (!PlayerChar || !PlayerChar->IsAlive())
	{
		return;
	}

	// 🛡️ 턴 및 전투 진행 상태 검증
	ACNF_BattleManager* BM = GetBattleManager();
	if (!BM || BM->bBattleFinished || !BM->bIsPlayerTurn || BM->CurrentBattleState != ECNF_BattleState::PlayerTurn)
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_PlayCardAbility: 플레이어 턴이 아니거나 전투가 종료되어 카드 시전 거부"));
		return;
	}

	UCNF_DeckComponent* Deck = PlayerChar->FindComponentByClass<UCNF_DeckComponent>();
	UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent();
	if (!Deck || !ASC || !Deck->CardDataTable)
	{
		return;
	}

	if (ExpectedCardID.IsNone())
	{
		return;
	}

	int32 TargetHandIndex = HandIndex;
	if (!Deck->Hand.IsValidIndex(TargetHandIndex) || Deck->Hand[TargetHandIndex] != ExpectedCardID)
	{
		TargetHandIndex = Deck->Hand.IndexOfByKey(ExpectedCardID);
		if (TargetHandIndex == INDEX_NONE)
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_PlayCardAbility: ExpectedCardID(%s) 손패에서 찾을 수 없음"), *ExpectedCardID.ToString());
			return;
		}
	}

	const FName CardID = Deck->Hand[TargetHandIndex];
	FName BaseCardID;
	bool bIsUpgraded = false;
	int32 UpgradeLevel = 0;
	ECNF_CardEnchantment ParsedEnc = ECNF_CardEnchantment::None;
	FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded, UpgradeLevel, ParsedEnc);

	const FCNF_CardDataRow* Row = Deck->CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("Server_PlayCardAbility_Impl"));
	if (!Row || !Row->AbilityClass)
	{
		return;
	}

	const ECNF_CardEnchantment EffectiveEnc = (ParsedEnc != ECNF_CardEnchantment::None) ? ParsedEnc : Row->Enchantment;

	// TargetChar 가 지정된 경우 생존 여부, 적 팀 여부, 정식 등록 전투원 여부 검증
	if (TargetChar)
	{
		if (TargetChar->GetTeamID() == PlayerChar->GetTeamID() || !TargetChar->IsAlive())
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_PlayCardAbility: 유효하지 않은 타겟 (아군이거나 이미 사망함)"));
			return;
		}

		// 🛡️ 보안 검증: 타깃이 현재 배틀매니저에 정식 등록된 전투원인지 검증 (미배치/원거리 액터 조기 처치 방어)
		if (BM && !BM->Combatants.Contains(TargetChar))
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_PlayCardAbility: 미등록 전투원 대상 카드 시전 차단 (%s)"), *TargetChar->GetName());
			return;
		}
	}

	const int32 TimesDamaged = PlayerChar->GetTimesDamagedThisCombat();
	const int32 TurnCardsPlayed = BM->TurnCardsPlayedCount;

	// 🛡️ 플레이어 행동불가(Stun/Shock 4스택) 상태 시 카드 시전 원천 차단
	if (ASC->GetNumericAttribute(UCNF_AttributeSet::GetStunnedAttribute()) > 0.0f
		|| ASC->GetNumericAttribute(UCNF_AttributeSet::GetShockAttribute()) >= 4.0f)
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_PlayCardAbility 거부: 플레이어 행동불가(Stun/Shock) 상태 (%s)"), *CardID.ToString());
		return;
	}

	if (Row->IsUnplayable(bIsUpgraded, TimesDamaged, TurnCardsPlayed, EffectiveEnc))
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_PlayCardAbility: 시전 불가 카드 (%s)"), *CardID.ToString());
		return;
	}

	const int32 EnergyCost = Row->GetEffectiveEnergyCost(bIsUpgraded, TimesDamaged, TurnCardsPlayed, EffectiveEnc);
	const float CurrentMana = ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
	if (CurrentMana < static_cast<float>(EnergyCost))
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_PlayCardAbility: 마나 부족 (현재: %.0f, 필요: %d)"), CurrentMana, EnergyCost);
		return;
	}

	// FGameplayEventData 페이로드에 TargetChar를 담아 스레드 안전하게 전달
	FGameplayEventData EventData;
	EventData.Target = TargetChar;
	EventData.Instigator = PlayerChar;

	bool bActivated = false;
	FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromClass(Row->AbilityClass);
	if (!Spec)
	{
		// 런 도중 새로 획득한 카드 어빌리티를 즉석에서 안전하게 등록 (Lazy Registration)
		const FGameplayAbilitySpecHandle NewHandle = ASC->GiveAbility(FGameplayAbilitySpec(Row->AbilityClass, 1, -1, PlayerChar));
		Spec = ASC->FindAbilitySpecFromHandle(NewHandle);
	}

	if (Spec)
	{
		// 시전 직전에 이 카드의 강화 상태가 반영된 Effective 값과 런타임 CardID(강화 구분자 포함)를 어빌리티 인스턴스에 주입
		UCNF_Ability_CardBase* AbilityInstance = Cast<UCNF_Ability_CardBase>(Spec->GetPrimaryInstance());
		if (!AbilityInstance && Spec->Ability)
		{
			// 아직 인스턴스화되지 않은 InstancedPerActor 어빌리티를 사전 인스턴스화하여 첫 시전 시 CardData 누락(대미지 0) 방어
			AbilityInstance = NewObject<UCNF_Ability_CardBase>(PlayerChar, Spec->Ability->GetClass());
			Spec->NonReplicatedInstances.Add(AbilityInstance);
			AbilityInstance->OnGiveAbility(ASC->AbilityActorInfo.Get(), *Spec);
		}

		if (AbilityInstance)
		{
			FCNF_CardDataRow EffectiveRow = *Row;
			EffectiveRow.CardID = CardID; // 런타임 카드 ID (강화+ 및 인챈트 포함) 원본 보존
			EffectiveRow.Enchantment = EffectiveEnc;
			AbilityInstance->SetCardData(EffectiveRow);
		}

		// 카드를 시전하기 위해 일단 손패에서 제거 (어빌리티 실행 중 손패 전수 참조 시 자기자신 중복 소멸 등 방지)
		Deck->OnCardPlayed(TargetHandIndex);

		bActivated = ASC->TriggerAbilityFromGameplayEvent(Spec->Handle, ASC->AbilityActorInfo.Get(), FGameplayTag(), &EventData, *ASC);

		// 발동 실패 시 롤백: 버린 더미/소멸 더미에서 카드를 회수하여 원래 손패 위치로 복구
		if (!bActivated)
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 카드 활성화 실패: %s ➔ 손패 복구(Rollback) 수행"), *CardID.ToString());
			if (!Deck->DiscardPile.IsEmpty() && Deck->DiscardPile.Last() == CardID)
			{
				Deck->DiscardPile.Pop();
			}
			else
			{
				Deck->DiscardPile.RemoveSingle(CardID);
				Deck->ExhaustPile.RemoveSingle(CardID);
			}

			const int32 SafeInsertIndex = FMath::Clamp(TargetHandIndex, 0, Deck->Hand.Num());
			Deck->Hand.Insert(CardID, SafeInsertIndex);
			Deck->OnCardDrawn.Broadcast(CardID);
		}
	}
	else
	{
		Deck->OnCardPlayed(TargetHandIndex);
		bActivated = ASC->TryActivateAbilityByClass(Row->AbilityClass);

		if (!bActivated)
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 카드 활성화 실패 (Spec 없음): %s ➔ 손패 복구 수행"), *CardID.ToString());
			Deck->DiscardPile.RemoveSingle(CardID);
			Deck->ExhaustPile.RemoveSingle(CardID);
			const int32 SafeInsertIndex = FMath::Clamp(TargetHandIndex, 0, Deck->Hand.Num());
			Deck->Hand.Insert(CardID, SafeInsertIndex);
			Deck->OnCardDrawn.Broadcast(CardID);
		}
	}

	// 어빌리티 활성화 로깅 (유물 통보는 UCNF_Ability_CardBase::CommitAbility에서 일괄 처리)
	if (bActivated)
	{
		UE_LOG(LogCNF, Log, TEXT("[PlayerController] 카드 활성화 성공: %s"), *CardID.ToString());
		UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::CardDropSuccess);
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 카드 활성화 실패: %s (GAS에 등록됐는지 확인)"), *CardID.ToString());
	}
}

// ─── Server_UsePotion ─────────────────────────

bool ACNF_PlayerController::Server_UsePotion_Validate(int32 SlotIndex, ACNF_CharacterBase* TargetChar)
{
	// 🛡️ 슬롯 인덱스 유효 범위(0~2) 검증
	return SlotIndex >= 0 && SlotIndex < 3;
}

void ACNF_PlayerController::Server_UsePotion_Implementation(int32 SlotIndex, ACNF_CharacterBase* TargetChar)
{
	ACNF_BattleManager* BM = GetBattleManager();
	if (!BM || !BM->bIsPlayerTurn || BM->bBattleFinished || BM->CurrentBattleState != ECNF_BattleState::PlayerTurn)
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_UsePotion: 플레이어 턴이 아니거나 전투가 종료됨"));
		return;
	}

	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	if (!PlayerChar || !PlayerChar->IsAlive())
	{
		return;
	}

	// 🛡️ 기절(Stun/Shock 4스택) 상태에서 포션 사용 규칙 우회 원천 차단
	if (UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent())
	{
		if (ASC->GetNumericAttribute(UCNF_AttributeSet::GetStunnedAttribute()) > 0.0f
			|| ASC->GetNumericAttribute(UCNF_AttributeSet::GetShockAttribute()) >= 4.0f)
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_UsePotion 거부: 플레이어 기절/감전(Stun/Shock) 상태"));
			return;
		}
	}

	if (TargetChar && (!TargetChar->IsAlive() || (BM && !BM->Combatants.Contains(TargetChar))))
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_UsePotion: 대상이 이미 사망했거나 전투 참가자가 아님"));
		return;
	}

	UCNF_PotionComponent* PotionComp = PlayerChar->FindComponentByClass<UCNF_PotionComponent>();
	if (PotionComp && !PotionComp->IsSlotEmpty(SlotIndex))
	{
		PotionComp->UsePotion(SlotIndex, TargetChar);
	}
}

// ─── Server_EndPlayerTurn ───────────────────────

bool ACNF_PlayerController::Server_EndPlayerTurn_Validate()
{
	// 🛡️ 전투 중이 아니거나 플레이어 턴이 아닐 때의 무단 턴 종료 RPC 패킷 스팸 방어
	ACNF_BattleManager* BM = GetBattleManager();
	return BM && BM->bIsPlayerTurn && !BM->bBattleFinished && BM->CurrentBattleState == ECNF_BattleState::PlayerTurn;
}

void ACNF_PlayerController::Server_EndPlayerTurn_Implementation()
{
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 턴 종료 RPC 수신"));

	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	if (!PlayerChar)
	{
		return;
	}

	// DiscardHand는 BattleManager::EndPlayerTurn() 내부에서 처리
	ACNF_BattleManager* BM = GetBattleManager();
	if (BM)
	{
		if (!BM->bIsPlayerTurn || BM->bBattleFinished || BM->CurrentBattleState != ECNF_BattleState::PlayerTurn)
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_EndPlayerTurn: 이미 턴이 종료되었거나 유효하지 않은 턴 상태 ➔ 무시"));
			return;
		}

		BM->EndPlayerTurn();
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_EndPlayerTurn: BattleManager를 찾을 수 없음"));
	}
}

// ─── Server_SelectDungeonNode ───────────────────

bool ACNF_PlayerController::Server_SelectDungeonNode_Validate(int32 OptionIndex)
{
	// 🛡️ 던전 노드 선택지 인덱스 범위(최대 8개 열 허용) 검증 (행당 최대 노드 수가 4개 이상일 때 정상 선택 시 킥 방어)
	return OptionIndex >= 0 && OptionIndex < 8;
}

void ACNF_PlayerController::Server_SelectDungeonNode_Implementation(int32 OptionIndex)
{
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 던전 지도 노드 선택 RPC 수신: 다음 열=%d"), OptionIndex);

	// 🛡️ [치트 방어] 사망 상태거나 패배 상태에서 노드 이동 우회 패킷 차단
	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	if (!PlayerChar || !PlayerChar->IsAlive())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_SelectDungeonNode 거부: 플레이어 사망 상태"));
		return;
	}

	if (ACNF_BattleManager* BM = GetBattleManager())
	{
		if (BM->bBattleFinished && BM->CurrentBattleState == ECNF_BattleState::Defeat)
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_SelectDungeonNode 거부: 전투 패배 상태"));
			return;
		}

		if (BM->CurrentBattleState == ECNF_BattleState::Initializing ||
			BM->CurrentBattleState == ECNF_BattleState::PlayerTurn ||
			BM->CurrentBattleState == ECNF_BattleState::EnemyTurn)
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_SelectDungeonNode 거부: 전투 진행 중 노드 이동 불가"));
			return;
		}
	}

	if (ACNF_NodeManager* NM = GetNodeManager())
	{
		if (!NM->IsAwaitingMapSelection() || !NM->IsValidMapSelection(OptionIndex))
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_SelectDungeonNode: 유효하지 않은 지도 노드 선택 (OptionIndex=%d, IsAwaiting=%d)"),
				OptionIndex, NM->IsAwaitingMapSelection());
			return;
		}
		NM->SelectMapNode(OptionIndex);
	}
}

// ─── Server_ChooseNextStage ───────────────────

bool ACNF_PlayerController::Server_ChooseNextStage_Validate()
{
	ACNF_NodeManager* NM = GetNodeManager();
	return NM && NM->IsAwaitingStageClearChoice();
}

void ACNF_PlayerController::Server_ChooseNextStage_Implementation()
{
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 다음 스테이지 진행 RPC 수신"));

	if (ACNF_NodeManager* NM = GetNodeManager())
	{
		NM->ChooseContinueNextStage();
	}
}

// ─── Server_ChooseReturnToHall ───────────────────

bool ACNF_PlayerController::Server_ChooseReturnToHall_Validate()
{
	ACNF_NodeManager* NM = GetNodeManager();
	return NM && NM->IsAwaitingStageClearChoice();
}

void ACNF_PlayerController::Server_ChooseReturnToHall_Implementation()
{
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 진행 저장 후 Hall 복귀 RPC 수신"));

	if (ACNF_NodeManager* NM = GetNodeManager())
	{
		NM->ChooseSaveAndReturnToHall();
	}
}

// ─── Server_ConfirmRoomReward ───────────────────

bool ACNF_PlayerController::Server_ConfirmRoomReward_Validate(FName ChosenCardID)
{
	ACNF_NodeManager* NM = GetNodeManager();
	return NM && NM->IsAwaitingRewardChoice() && NM->IsValidRewardCard(ChosenCardID);
}

void ACNF_PlayerController::Server_ConfirmRoomReward_Implementation(FName ChosenCardID)
{
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 보상방 카드 선택 RPC 수신: CardID=%s"), *ChosenCardID.ToString());

	if (ACNF_NodeManager* NM = GetNodeManager())
	{
		if (!NM->IsAwaitingRewardChoice())
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_ConfirmRoomReward 거부: 이미 보상이 처리되었거나 대기 상태가 아님"));
			return;
		}
		NM->ConfirmRoomReward(ChosenCardID);

		// 🛡️ [멀티플레이어 보정] RPC를 보낸 클라이언트의 로컬 덱 컴포넌트에도 카드 지급 보장 (NodeManager는 FirstPlayerController 기준)
		if (!ChosenCardID.IsNone() && NM->IsValidRewardCard(ChosenCardID))
		{
			if (!IsLocalController())
			{
				if (ACNF_CharacterBase* CallingPlayer = GetPawn<ACNF_CharacterBase>())
				{
					if (UCNF_DeckComponent* DeckComp = CallingPlayer->FindComponentByClass<UCNF_DeckComponent>())
					{
						DeckComp->AddCardToDeck(ChosenCardID);
					}
				}
			}
		}
	}
}

// ─── Server_PurchaseShopCard ───────────────────

bool ACNF_PlayerController::Server_PurchaseShopCard_Validate(FName CardID, int32 Price)
{
	if (CardID.IsNone() || Price < 0 || !IsPlayerInActiveShopNode())
	{
		return false;
	}
	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI)
	{
		return false;
	}

	for (const FCNF_CachedShopItem& CachedCard : GI->CachedShopStock.Cards)
	{
		if (CachedCard.ItemID == CardID && !CachedCard.bSoldOut)
		{
			return (Price >= CachedCard.Price && GI->CanAffordGold(CachedCard.Price));
		}
	}
	return false;
}

void ACNF_PlayerController::Server_PurchaseShopCard_Implementation(FName CardID, int32 Price)
{
	// 🛡️ [SEC-03] 전투 중 원격 상점 구매 방어: 활성 상점 노드 상태 검증
	if (!IsPlayerInActiveShopNode())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 상점 카드 구매 거부: 활성 상점 노드가 아님"));
		return;
	}

	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI)
	{
		return;
	}

	FCNF_CachedShopItem* FoundCard = nullptr;
	for (FCNF_CachedShopItem& CachedCard : GI->CachedShopStock.Cards)
	{
		if (CachedCard.ItemID == CardID && !CachedCard.bSoldOut)
		{
			FoundCard = &CachedCard;
			break;
		}
	}

	if (!FoundCard)
	{
		return;
	}

	const int32 ActualPrice = FoundCard->Price;
	if (!GI->TrySpendGold(ActualPrice, /*bPlaySound=*/ false))
	{
		return;
	}

	FoundCard->bSoldOut = true;
	GI->AddCardToDeck(CardID);

	if (ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>())
	{
		if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
		{
			DeckComp->AddCardToDeck(CardID);
		}
	}

	GI->SaveSession();
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 서버 상점 카드 구매 처리 완료: %s (실제 차감: %dG, 남은 골드: %dG)"),
		*CardID.ToString(), ActualPrice, GI->PlayerGold);
}

// ─── Server_PurchaseShopRelic ───────────────────

bool ACNF_PlayerController::Server_PurchaseShopRelic_Validate(FName RelicID, int32 Price)
{
	if (RelicID.IsNone() || Price < 0 || !IsPlayerInActiveShopNode())
	{
		return false;
	}
	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI)
	{
		return false;
	}

	for (const FCNF_CachedShopItem& CachedRelic : GI->CachedShopStock.Relics)
	{
		if (CachedRelic.ItemID == RelicID && !CachedRelic.bSoldOut)
		{
			return (Price >= CachedRelic.Price && GI->CanAffordGold(CachedRelic.Price));
		}
	}
	return false;
}

void ACNF_PlayerController::Server_PurchaseShopRelic_Implementation(FName RelicID, int32 Price)
{
	// 🛡️ [SEC-03] 전투 중 원격 상점 구매 방어: 활성 상점 노드 상태 검증
	if (!IsPlayerInActiveShopNode())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 상점 성유물 구매 거부: 활성 상점 노드가 아님"));
		return;
	}

	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI)
	{
		return;
	}

	// 🛡️ [SEC-04] 이미 소지한 성유물 중복 구매 원천 방어
	if (GI->AcquiredRelicIDs.Contains(RelicID))
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 성유물 구매 거부: 이미 보유 중인 성유물 (%s)"), *RelicID.ToString());
		return;
	}

	FCNF_CachedShopItem* FoundRelic = nullptr;
	for (FCNF_CachedShopItem& CachedRelic : GI->CachedShopStock.Relics)
	{
		if (CachedRelic.ItemID == RelicID && !CachedRelic.bSoldOut)
		{
			FoundRelic = &CachedRelic;
			break;
		}
	}

	if (!FoundRelic)
	{
		return;
	}

	const int32 ActualPrice = FoundRelic->Price;
	if (!GI->TrySpendGold(ActualPrice, /*bPlaySound=*/ false))
	{
		return;
	}

	FoundRelic->bSoldOut = true;
	GI->AcquiredRelicIDs.AddUnique(RelicID);
	if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
	{
		SaveSub->UnlockCodexItem(RelicID, FName(TEXT("Relic")));
	}

	if (ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>())
	{
		if (UCNF_RelicComponent* RelicComp = PlayerChar->FindComponentByClass<UCNF_RelicComponent>())
		{
			FCNF_RelicItem Item;
			Item.RelicID = RelicID;
			RelicComp->Relics.Add(Item);
			RelicComp->ProcessOnAcquireEffects(Item);
			RelicComp->OnRelicObtained.Broadcast(Item);
			RelicComp->OnRelicsChanged.Broadcast();
		}
	}

	GI->SaveSession();
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 서버 상점 성유물 구매 처리 완료: %s (실제 차감: %dG, 남은 골드: %dG)"),
		*RelicID.ToString(), ActualPrice, GI->PlayerGold);
}

// ─── Server_PurchaseShopPotion ──────────────────

bool ACNF_PlayerController::Server_PurchaseShopPotion_Validate(FName PotionID, int32 Price)
{
	if (PotionID.IsNone() || Price < 0 || !IsPlayerInActiveShopNode())
	{
		return false;
	}
	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI)
	{
		return false;
	}

	for (const FCNF_CachedShopItem& CachedPotion : GI->CachedShopStock.Potions)
	{
		if (CachedPotion.ItemID == PotionID && !CachedPotion.bSoldOut)
		{
			return (Price >= CachedPotion.Price && GI->CanAffordGold(CachedPotion.Price));
		}
	}
	return false;
}

void ACNF_PlayerController::Server_PurchaseShopPotion_Implementation(FName PotionID, int32 Price)
{
	// 🛡️ [SEC-03] 전투 중 원격 상점 구매 방어: 활성 상점 노드 상태 검증
	if (!IsPlayerInActiveShopNode())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 상점 물약 구매 거부: 활성 상점 노드가 아님"));
		return;
	}

	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI)
	{
		return;
	}

	FCNF_CachedShopItem* FoundPotion = nullptr;
	for (FCNF_CachedShopItem& CachedPotion : GI->CachedShopStock.Potions)
	{
		if (CachedPotion.ItemID == PotionID && !CachedPotion.bSoldOut)
		{
			FoundPotion = &CachedPotion;
			break;
		}
	}

	if (!FoundPotion || !GI->CanAffordGold(FoundPotion->Price))
	{
		return;
	}

	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	UCNF_PotionComponent* PotionComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_PotionComponent>() : nullptr;
	if (!PotionComp || !PotionComp->EquipPotion(PotionID))
	{
		return;
	}

	const int32 ActualPrice = FoundPotion->Price;
	GI->TrySpendGold(ActualPrice, /*bPlaySound=*/ false);
	FoundPotion->bSoldOut = true;

	GI->SaveSession();
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 서버 상점 물약 구매 처리 완료: %s (실제 차감: %dG, 남은 골드: %dG)"),
		*PotionID.ToString(), ActualPrice, GI->PlayerGold);
}

// ─── Server_PurchaseCardRemoval ─────────────────

bool ACNF_PlayerController::Server_PurchaseCardRemoval_Validate(FName CardID, int32 Price)
{
	if (CardID.IsNone() || Price < 0 || !IsPlayerInActiveShopNode())
	{
		return false;
	}
	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI || GI->CachedShopStock.bCardRemovalPurchased)
	{
		return false;
	}

	if (!GI->MasterDeckCardIDs.Contains(CardID))
	{
		return false;
	}

	const int32 ExpectedCost = GI->GetCurrentCardRemovalCost();
	return (Price >= ExpectedCost && GI->CanAffordGold(ExpectedCost));
}

void ACNF_PlayerController::Server_PurchaseCardRemoval_Implementation(FName CardID, int32 Price)
{
	// 🛡️ [SEC-03] 전투 중 원격 상점 구매 방어: 활성 상점 노드 상태 검증
	if (!IsPlayerInActiveShopNode())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 상점 카드 제거 거부: 활성 상점 노드가 아님"));
		return;
	}

	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI || GI->CachedShopStock.bCardRemovalPurchased)
	{
		return;
	}

	const int32 ActualCost = GI->GetCurrentCardRemovalCost();
	if (!GI->TrySpendGold(ActualCost, /*bPlaySound=*/ false))
	{
		return;
	}

	GI->CardRemovalCount++;
	GI->CachedShopStock.bCardRemovalPurchased = true;

	if (ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>())
	{
		if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
		{
			DeckComp->RemoveCardFromDeckByID(CardID);
		}
		else
		{
			GI->MasterDeckCardIDs.RemoveSingle(CardID);
		}
	}
	else
	{
		GI->MasterDeckCardIDs.RemoveSingle(CardID);
	}

	GI->SaveSession();
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 서버 상점 카드 제거 처리 완료: %s (실제 차감: %dG, 남은 골드: %dG)"),
		*CardID.ToString(), ActualCost, GI->PlayerGold);
}

// ─── Server_ExecuteCampfireRest ─────────────────

bool ACNF_PlayerController::Server_ExecuteCampfireRest_Validate()
{
	ACNF_NodeManager* NM = GetNodeManager();
	return IsPlayerInActiveCampfireNode() && NM && NM->IsAwaitingCampfireAction();
}

void ACNF_PlayerController::Server_ExecuteCampfireRest_Implementation()
{
	// 🛡️ [SEC-01] 활성 휴식터 노드 검증
	if (!IsPlayerInActiveCampfireNode())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_ExecuteCampfireRest 거부: 활성 휴식터 노드가 아님"));
		return;
	}

	ACNF_NodeManager* NM = GetNodeManager();
	if (!NM || !NM->IsAwaitingCampfireAction())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_ExecuteCampfireRest: 이미 캠프파이어 행동을 소모함"));
		return;
	}

	NM->ConsumeCampfireAction();

	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	if (!PlayerChar || !PlayerChar->IsAlive())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_ExecuteCampfireRest 거부: 유효하지 않거나 사망한 캐릭터"));
		return;
	}

	if (UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent())
	{
		UWorld* World = GetWorld();
		UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;

		const float CurrentHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
		const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
		const float HealRatio = (GI && GI->AscensionLevel >= 5) ? 0.20f : 0.30f;
		const float HealAmount = FMath::RoundToFloat(MaxHP * HealRatio);
		const float NewHP = FMath::Min(MaxHP, CurrentHP + HealAmount);

		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewHP);

		if (GI)
		{
			GI->PlayerCurrentHP = NewHP;
			GI->PlayerMaxHP = MaxHP;
			GI->SaveSession();
		}

		UE_LOG(LogCNF, Log, TEXT("[PlayerController] 서버 권한 휴식 실행 완료: HP %.0f → %.0f (+%.0f)"), CurrentHP, NewHP, HealAmount);
	}
}

// ─── Server_ExecuteCampfireUpgrade ──────────────

bool ACNF_PlayerController::Server_ExecuteCampfireUpgrade_Validate(int32 DeckIndex)
{
	ACNF_NodeManager* NM = GetNodeManager();
	if (!IsPlayerInActiveCampfireNode() || !NM || !NM->IsAwaitingCampfireAction() || DeckIndex < 0)
	{
		return false;
	}

	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI || !GI->MasterDeckCardIDs.IsValidIndex(DeckIndex))
	{
		return false;
	}

	// 🛡️ 이미 강화된 카드의 무한 제련 방어 검증 (bAllowInfiniteUpgrade 허용 카드가 아니면 중복 강화 차단)
	const FName CardID = GI->MasterDeckCardIDs[DeckIndex];
	FName BaseCardID;
	bool bIsUpgraded = false;
	int32 UpgradeLevel = 0;
	FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded, UpgradeLevel);

	if (bIsUpgraded)
	{
		UDataTable* CardTable = GI->GetCardDataTable();
		const FCNF_CardDataRow* Row = CardTable ? CardTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("ServerUpgradeValidate")) : nullptr;
		if (!Row || !Row->bAllowInfiniteUpgrade)
		{
			return false;
		}
	}

	return true;
}

void ACNF_PlayerController::Server_ExecuteCampfireUpgrade_Implementation(int32 DeckIndex)
{
	// 🛡️ [SEC-01] 활성 휴식터 노드 검증
	if (!IsPlayerInActiveCampfireNode())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_ExecuteCampfireUpgrade 거부: 활성 휴식터 노드가 아님"));
		return;
	}

	ACNF_NodeManager* NM = GetNodeManager();
	if (!NM || !NM->IsAwaitingCampfireAction())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_ExecuteCampfireUpgrade: 이미 캠프파이어 행동을 소모함"));
		return;
	}

	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI || !GI->MasterDeckCardIDs.IsValidIndex(DeckIndex))
	{
		return;
	}

	// 🛡️ [SEC-05] 이미 강화된 카드의 무한 제련 방어 안전 검증
	const FName TargetCardID = GI->MasterDeckCardIDs[DeckIndex];
	FName BaseCardID;
	bool bIsAlreadyUpgraded = false;
	int32 CurrentUpgradeLevel = 0;
	FCNF_CardDataRow::ParseCardID(TargetCardID, BaseCardID, bIsAlreadyUpgraded, CurrentUpgradeLevel);

	if (bIsAlreadyUpgraded)
	{
		UDataTable* CardTable = GI->GetCardDataTable();
		const FCNF_CardDataRow* Row = CardTable ? CardTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("ServerUpgradeImpl")) : nullptr;
		if (!Row || !Row->bAllowInfiniteUpgrade)
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 카드 제련 거부: 이미 강화된 카드 (%s)"), *TargetCardID.ToString());
			return;
		}
	}

	NM->ConsumeCampfireAction();

	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	UCNF_DeckComponent* DeckComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_DeckComponent>() : nullptr;
	if (DeckComp)
	{
		DeckComp->UpgradeCardInDeck(DeckIndex);
	}
	else
	{
		const FName CardID = GI->MasterDeckCardIDs[DeckIndex];
		const FName UpgradedCardID = FCNF_CardDataRow::MakeUpgradedCardID(CardID);
		GI->MasterDeckCardIDs[DeckIndex] = UpgradedCardID;
		GI->SaveSession();
	}

	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 서버 권한 카드 제련 실행 완료: DeckIndex=%d"), DeckIndex);
}

// ─── Server_FinishCampfire ──────────────────────

bool ACNF_PlayerController::Server_FinishCampfire_Validate()
{
	return IsPlayerInActiveCampfireNode();
}

void ACNF_PlayerController::Server_FinishCampfire_Implementation()
{
	// 🛡️ [SEC-01] 활성 휴식터 노드 검증: 전투/보스전 중 무단 완료 호출로 인한 방 스킵 원천 차단
	if (!IsPlayerInActiveCampfireNode())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_FinishCampfire 거부: 활성 휴식터 노드가 아님"));
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 휴식터 종료 통보 수신 ➔ 노드 해결 통보"));
	if (ACNF_NodeManager* NM = GetNodeManager())
	{
		NM->NotifyNodeResolved();
	}
}

