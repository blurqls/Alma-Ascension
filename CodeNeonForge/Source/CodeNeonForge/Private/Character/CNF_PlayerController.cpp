// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_PlayerController.h"
#include "Character/CNF_CharacterBase.h"
#include "Core/CNF_BattleManager.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_PotionComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "AbilitySystemComponent.h"
#include "GameplayTagContainer.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

ACNF_PlayerController::ACNF_PlayerController()
{
}

void ACNF_PlayerController::BeginPlay()
{
	Super::BeginPlay();
	PotionSlots.Init(ECNFPotionType::None, 3);

	// 카드 배틀은 전적으로 UI(마우스) 조작이므로 입력 모드를 UI 전용으로 고정
	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
}

void ACNF_PlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACNF_PlayerController, PotionSlots);
}

ACNF_BattleManager* ACNF_PlayerController::GetBattleManager() const
{
	return Cast<ACNF_BattleManager>(
		UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_BattleManager::StaticClass())
	);
}

// ─── Server_PlayCardAbility ─────────────────────

bool ACNF_PlayerController::Server_PlayCardAbility_Validate(int32 HandIndex, ACNF_CharacterBase* TargetChar)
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
	if (!Deck || !Deck->Hand.IsValidIndex(HandIndex))
	{
		return false;
	}

	TSubclassOf<UCNF_Ability_CardBase> CardClass = Deck->Hand[HandIndex];
	if (!CardClass)
	{
		return false;
	}

	UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent();
	if (!ASC)
	{
		return false;
	}

	const float CurrentMana = ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
	const float EnergyCost  = static_cast<float>(CardClass.GetDefaultObject()->EnergyCost);
	return CurrentMana >= EnergyCost;
}

void ACNF_PlayerController::Server_PlayCardAbility_Implementation(int32 HandIndex, ACNF_CharacterBase* TargetChar)
{
	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	if (!PlayerChar)
	{
		return;
	}

	UCNF_DeckComponent* Deck = PlayerChar->FindComponentByClass<UCNF_DeckComponent>();
	UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent();
	if (!Deck || !ASC)
	{
		return;
	}

	TSubclassOf<UCNF_Ability_CardBase> CardClass = Deck->Hand[HandIndex];

	// GenericAttack이 TriggerEventData 대신 BM에서 대상을 읽도록 사전 설정
	ACNF_BattleManager* BM = GetBattleManager();
	if (BM)
	{
		BM->PendingTargetCharacter = TargetChar;
	}

	// 마나 차감 및 시전 — CommitAbility 내부에서 마나 차감 처리
	ASC->TryActivateAbilityByClass(CardClass);

	// 손패에서 버림 더미(bExhausted 이면 소멸 더미)로 이동
	Deck->OnCardPlayed(HandIndex);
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
	ACNF_CharacterBase* PlayerChar = GetPawn<ACNF_CharacterBase>();
	if (!PlayerChar)
	{
		return;
	}

	UCNF_DeckComponent* Deck = PlayerChar->FindComponentByClass<UCNF_DeckComponent>();
	if (Deck)
	{
		Deck->DiscardHand();
	}

	ACNF_BattleManager* BM = GetBattleManager();
	if (BM)
	{
		BM->EndPlayerTurn();
	}
}
