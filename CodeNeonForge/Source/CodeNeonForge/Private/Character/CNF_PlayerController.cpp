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

// ─── Server_PlayCardAbility ─────────────────────

bool ACNF_PlayerController::Server_PlayCardAbility_Validate(int32 HandIndex, ACNF_CharacterBase* TargetChar, FName ExpectedCardID)
{
	ACNF_BattleManager* BM = GetBattleManager();
	if (!BM || !BM->bIsPlayerTurn)
	{
		return false;
	}

	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	if (!PlayerChar)
	{
		return false;
	}

	UCNF_DeckComponent* Deck = PlayerChar->FindComponentByClass<UCNF_DeckComponent>();
	if (!Deck || !Deck->CardDataTable)
	{
		return false;
	}

	// 🛡️ 보안 검증: ExpectedCardID는 필수여야 하며 NAME_None으로 전달하여 일치 검증을 우회하는 것을 방지
	if (ExpectedCardID.IsNone())
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 카드 사용 검증 실패: ExpectedCardID가 NAME_None임"));
		return false;
	}

	int32 ValidatedIndex = HandIndex;
	if (!Deck->Hand.IsValidIndex(ValidatedIndex) || Deck->Hand[ValidatedIndex] != ExpectedCardID)
	{
		ValidatedIndex = Deck->Hand.IndexOfByKey(ExpectedCardID);
		if (ValidatedIndex == INDEX_NONE)
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 카드 사용 검증 실패: ExpectedCardID(%s) 손패 미존재"), *ExpectedCardID.ToString());
			return false;
		}
	}

	const FName CardID = Deck->Hand[ValidatedIndex];
	FName BaseCardID;
	bool bIsUpgraded = false;
	int32 UpgradeLevel = 0;
	ECNF_CardEnchantment ParsedEnc = ECNF_CardEnchantment::None;
	FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded, UpgradeLevel, ParsedEnc);

	const FCNF_CardDataRow* Row = Deck->CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("Server_PlayCardAbility_Validate"));
	if (!Row || !Row->AbilityClass)
	{
		return false;
	}

	const ECNF_CardEnchantment EffectiveEnc = (ParsedEnc != ECNF_CardEnchantment::None) ? ParsedEnc : Row->Enchantment;

	UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent();
	if (!ASC)
	{
		return false;
	}

	// TargetChar 가 지정된 경우 생존 여부 및 적 팀 여부 검증
	if (TargetChar)
	{
		if (TargetChar->GetTeamID() == PlayerChar->GetTeamID())
		{
			return false;
		}

		if (UAbilitySystemComponent* TargetASC = TargetChar->GetAbilitySystemComponent())
		{
			const float Health = TargetASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			if (Health <= 0.0f)
			{
				return false;
			}
		}
	}

	const int32 TimesDamaged = PlayerChar ? PlayerChar->GetTimesDamagedThisCombat() : 0;
	int32 TurnCardsPlayed = 0;
	if (BM)
	{
		TurnCardsPlayed = BM->TurnCardsPlayedCount;
	}

	if (Row->IsUnplayable(bIsUpgraded, TimesDamaged, TurnCardsPlayed, EffectiveEnc))
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 시전 불가 카드 (%s): bUnplayable=%s, Cost=%d"),
			*CardID.ToString(), Row->bUnplayable ? TEXT("True") : TEXT("False"), Row->GetEffectiveEnergyCost(bIsUpgraded, TimesDamaged, TurnCardsPlayed, EffectiveEnc));
		return false;
	}

	const int32 EnergyCost = Row->GetEffectiveEnergyCost(bIsUpgraded, TimesDamaged, TurnCardsPlayed, EffectiveEnc);
	const float CurrentMana = ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
	return CurrentMana >= static_cast<float>(EnergyCost);
}

void ACNF_PlayerController::Server_PlayCardAbility_Implementation(int32 HandIndex, ACNF_CharacterBase* TargetChar, FName ExpectedCardID)
{
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 카드 사용 요청: HandIndex=%d, ExpectedCardID=%s, Target=%s"),
		HandIndex, *ExpectedCardID.ToString(), TargetChar ? *TargetChar->GetName() : TEXT("없음"));

	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	if (!PlayerChar)
	{
		return;
	}

	// 승패가 이미 결정된 뒤(결과 발표가 타격 Notify를 기다리는 짧은 틈 포함)엔 카드를 낼 수 없다.
	if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
	{
		if (BM->bBattleFinished)
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_PlayCardAbility: 전투가 이미 종료되어 카드 시전 거부"));
			return;
		}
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
		if (UCNF_Ability_CardBase* AbilityInstance = Cast<UCNF_Ability_CardBase>(Spec->GetPrimaryInstance()))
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
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[PlayerController] 카드 활성화 실패: %s (GAS에 등록됐는지 확인)"), *CardID.ToString());
	}
}

// ─── Server_UsePotion ─────────────────────────

bool ACNF_PlayerController::Server_UsePotion_Validate(int32 SlotIndex, ACNF_CharacterBase* TargetChar)
{
	ACNF_BattleManager* BM = GetBattleManager();
	if (!BM || !BM->bIsPlayerTurn)
	{
		return false;
	}

	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	if (!PlayerChar)
	{
		return false;
	}

	if (TargetChar && !TargetChar->IsAlive())
	{
		return false;
	}

	UCNF_PotionComponent* PotionComp = PlayerChar->FindComponentByClass<UCNF_PotionComponent>();
	return PotionComp && !PotionComp->IsSlotEmpty(SlotIndex);
}

void ACNF_PlayerController::Server_UsePotion_Implementation(int32 SlotIndex, ACNF_CharacterBase* TargetChar)
{
	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	if (!PlayerChar)
	{
		return;
	}

	UCNF_PotionComponent* PotionComp = PlayerChar->FindComponentByClass<UCNF_PotionComponent>();
	if (PotionComp)
	{
		PotionComp->UsePotion(SlotIndex, TargetChar);
	}
}

// ─── Server_EndPlayerTurn ───────────────────────

bool ACNF_PlayerController::Server_EndPlayerTurn_Validate()
{
	ACNF_BattleManager* BM = GetBattleManager();
	return BM && BM->bIsPlayerTurn;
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
	ACNF_NodeManager* NM = GetNodeManager();
	if (!NM || !NM->IsValidMapSelection(OptionIndex))
	{
		return false;
	}

	// ⭐️ 전투 진행 중 노드 강제 이동 패킷 전송 차단 (전투 스킵/치트 방지)
	if (ACNF_BattleManager* BM = GetBattleManager())
	{
		if (BM->CurrentBattleState == ECNF_BattleState::Initializing ||
			BM->CurrentBattleState == ECNF_BattleState::PlayerTurn ||
			BM->CurrentBattleState == ECNF_BattleState::EnemyTurn)
		{
			UE_LOG(LogCNF, Warning, TEXT("[PlayerController] Server_SelectDungeonNode_Validate 거부: 전투 진행 중 노드 이동 불가"));
			return false;
		}
	}

	return true;
}

void ACNF_PlayerController::Server_SelectDungeonNode_Implementation(int32 OptionIndex)
{
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 던전 지도 노드 선택 RPC 수신: 다음 열=%d"), OptionIndex);

	if (ACNF_NodeManager* NM = GetNodeManager())
	{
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
		NM->ConfirmRoomReward(ChosenCardID);
	}
}

// ─── Server_PurchaseShopCard ───────────────────

bool ACNF_PlayerController::Server_PurchaseShopCard_Validate(FName CardID, int32 Price)
{
	if (CardID.IsNone() || !IsPlayerInActiveShopNode())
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
			return (GI->PlayerGold >= CachedCard.Price);
		}
	}
	return false;
}

void ACNF_PlayerController::Server_PurchaseShopCard_Implementation(FName CardID, int32 Price)
{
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

	if (!FoundCard || GI->PlayerGold < FoundCard->Price)
	{
		return;
	}

	const int32 ActualPrice = FoundCard->Price;
	GI->PlayerGold -= ActualPrice;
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
	if (RelicID.IsNone() || !IsPlayerInActiveShopNode())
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
			return (GI->PlayerGold >= CachedRelic.Price);
		}
	}
	return false;
}

void ACNF_PlayerController::Server_PurchaseShopRelic_Implementation(FName RelicID, int32 Price)
{
	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI)
	{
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

	if (!FoundRelic || GI->PlayerGold < FoundRelic->Price)
	{
		return;
	}

	const int32 ActualPrice = FoundRelic->Price;
	GI->PlayerGold -= ActualPrice;
	FoundRelic->bSoldOut = true;
	GI->AcquiredRelicIDs.AddUnique(RelicID);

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
	if (PotionID.IsNone() || !IsPlayerInActiveShopNode())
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
			return (GI->PlayerGold >= CachedPotion.Price);
		}
	}
	return false;
}

void ACNF_PlayerController::Server_PurchaseShopPotion_Implementation(FName PotionID, int32 Price)
{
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

	if (!FoundPotion || GI->PlayerGold < FoundPotion->Price)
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
	GI->PlayerGold -= ActualPrice;
	FoundPotion->bSoldOut = true;

	GI->SaveSession();
	UE_LOG(LogCNF, Log, TEXT("[PlayerController] 서버 상점 물약 구매 처리 완료: %s (실제 차감: %dG, 남은 골드: %dG)"),
		*PotionID.ToString(), ActualPrice, GI->PlayerGold);
}

// ─── Server_PurchaseCardRemoval ─────────────────

bool ACNF_PlayerController::Server_PurchaseCardRemoval_Validate(FName CardID, int32 Price)
{
	if (CardID.IsNone() || !IsPlayerInActiveShopNode())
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
	return (GI->PlayerGold >= ExpectedCost);
}

void ACNF_PlayerController::Server_PurchaseCardRemoval_Implementation(FName CardID, int32 Price)
{
	UWorld* World = GetWorld();
	UCNF_GameInstance* GI = World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
	if (!GI || GI->CachedShopStock.bCardRemovalPurchased)
	{
		return;
	}

	const int32 ActualCost = GI->GetCurrentCardRemovalCost();
	if (GI->PlayerGold < ActualCost)
	{
		return;
	}

	GI->PlayerGold = FMath::Max(0, GI->PlayerGold - ActualCost);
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

