// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_EventManager.h"
#include "CodeNeonForge.h"
#include "UI/Dungeon/CNF_EventRoomUI.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/PlayerController.h"

ACNF_EventManager::ACNF_EventManager()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FClassFinder<UCNF_EventRoomUI> EventRoomFinder(TEXT("/Game/UI/WBP_EventRoomUI"));
	if (EventRoomFinder.Succeeded())
	{
		EventRoomWidgetClass = EventRoomFinder.Class;
	}

	static ConstructorHelpers::FObjectFinder<UDataTable> EventDTFinder(TEXT("/Game/Data/DT_EventData"));
	if (EventDTFinder.Succeeded())
	{
		EventDataTable = EventDTFinder.Object;
	}
}

void ACNF_EventManager::StartEvent(FName EventID)
{
	if (!EventDataTable || !EventRoomWidgetClass)
	{
		return;
	}

	const FCNF_EventDataRow* Row = EventDataTable->FindRow<FCNF_EventDataRow>(EventID, TEXT("StartEvent"));
	if (!Row)
	{
		return;
	}

	CurrentEventRow = *Row;

	// TODO:: Widget 적용을 위한 임시 코드 -> 올바른 PlayerController로 교체하기
	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	if (!OwningPlayer)
	{
		return;
	}

	ActiveEventWidget = CreateWidget<UCNF_EventRoomUI>(OwningPlayer, EventRoomWidgetClass);
	if (!ActiveEventWidget)
	{
		return;
	}

	ActiveEventWidget->OnEventChoiceSelected.AddDynamic(this, &ACNF_EventManager::HandleChoiceSelected);
	ActiveEventWidget->InitializeEvent(CurrentEventRow);
	ActiveEventWidget->AddToViewport(0);
}

void ACNF_EventManager::HandleChoiceSelected(int32 ChoiceIndex)
{
	if (!CurrentEventRow.Choices.IsValidIndex(ChoiceIndex))
	{
		return;
	}

	const FCNF_EventChoice& Choice = CurrentEventRow.Choices[ChoiceIndex];

	if (Choice.GoldDelta != 0)
	{
		if (UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>())
		{
			GameInstance->PlayerGold = FMath::Max(0, GameInstance->PlayerGold + Choice.GoldDelta);
		}
	}

	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	ACNF_CharacterBase* PlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
	UAbilitySystemComponent* ASC = PlayerChar ? PlayerChar->GetAbilitySystemComponent() : nullptr;

	// MaxHealth를 먼저 적용
	if (ASC && Choice.MaxHealthDelta != 0.f)
	{
		const float CurMaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetMaxHealthAttribute(), FMath::Max(CurMaxHP + Choice.MaxHealthDelta, 1.f));
	}

	if (ASC && Choice.HealthDelta != 0.f)
	{
		const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
		const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Clamp(CurHP + Choice.HealthDelta, 0.f, MaxHP));
	}

	if (!Choice.RewardCardID.IsNone())
	{
		if (UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>())
		{
			GameInstance->AddCardToDeck(Choice.RewardCardID);
		}

		// GameInstance::MasterDeckCardIDs 는 "다음에 캐릭터가 스폰될 때 주입될 마스터 목록"일 뿐이라
		// 이미 스폰되어 이번 런을 진행 중인 캐릭터의 DeckComponent 에는 자동으로 반영되지 않는다.
		// 지금 뽑고 있는 덱에도 즉시 반영되도록 살아있는 캐릭터에 직접 추가한다.
		if (PlayerChar)
		{
			if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
			{
				DeckComp->AddCardToDeck(Choice.RewardCardID);
			}
		}
	}

	ApplyCardRemoval(Choice.CardRemoveCount, Choice.bPlayerChoosesCardRemoval);

	if (!Choice.RewardRelicID.IsNone())
	{
		if (UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>())
		{
			GameInstance->AcquiredRelicIDs.AddUnique(Choice.RewardRelicID);
		}

		if (PlayerChar)
		{
			if (UCNF_RelicComponent* RelicComp = PlayerChar->FindComponentByClass<UCNF_RelicComponent>())
			{
				FCNF_RelicItem Item;
				Item.RelicID = Choice.RewardRelicID;
				RelicComp->Relics.Add(Item);
				UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 보상 성유물 런타임 주입: %s (총 %d개)"),
					*Choice.RewardRelicID.ToString(), RelicComp->Relics.Num());
			}
		}
	}

	ApplyRelicRemoval(Choice.RelicRemoveCount, Choice.bPlayerChoosesRelicRemoval);

	// TODO:: 결과화면이 있는 경우 결과화면 UI처리
	EndEvent();
}

// ─────────────────────────────────────────────────────────────────────────────
// ApplyCardRemoval / ApplyRelicRemoval
// bPlayerChoosesXXX == true 인 경우 원래는 플레이어가 직접 대상을 골라야 하지만,
// 아직 선택형 제거 UI가 없어 랜덤 제거로 대체한다. (TODO: 전용 선택 UI 제작 후 교체)
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_EventManager::ApplyCardRemoval(int32 Count, bool bPlayerChooses) const
{
	if (Count <= 0)
	{
		return;
	}

	UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>();
	if (!GameInstance)
	{
		return;
	}

	if (bPlayerChooses)
	{
		UE_LOG(LogCNF, Warning, TEXT("[EventManager] CardRemoveCount: 직접 선택 UI 미구현 - 랜덤 제거로 대체"));
	}

	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	ACNF_CharacterBase* PlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
	UCNF_DeckComponent* DeckComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_DeckComponent>() : nullptr;

	for (int32 i = 0; i < Count && GameInstance->MasterDeckCardIDs.Num() > 0; ++i)
	{
		const int32 RemoveIndex = FMath::RandRange(0, GameInstance->MasterDeckCardIDs.Num() - 1);
		const FName RemovedCardID = GameInstance->MasterDeckCardIDs[RemoveIndex];
		GameInstance->MasterDeckCardIDs.RemoveAt(RemoveIndex);

		if (DeckComp)
		{
			if (DeckComp->MasterDeck.IsValidIndex(RemoveIndex))
			{
				DeckComp->MasterDeck.RemoveAt(RemoveIndex);
			}
			DeckComp->Deck.RemoveSingle(RemovedCardID);
			UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 카드 제거 라이브 반영: %s"), *RemovedCardID.ToString());
		}
	}
}

void ACNF_EventManager::ApplyRelicRemoval(int32 Count, bool bPlayerChooses) const
{
	if (Count <= 0)
	{
		return;
	}

	UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>();
	if (!GameInstance)
	{
		return;
	}

	if (bPlayerChooses)
	{
		UE_LOG(LogCNF, Warning, TEXT("[EventManager] RelicRemoveCount: 직접 선택 UI 미구현 - 랜덤 제거로 대체"));
	}

	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	ACNF_CharacterBase* PlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
	UCNF_RelicComponent* RelicComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_RelicComponent>() : nullptr;

	for (int32 i = 0; i < Count && GameInstance->AcquiredRelicIDs.Num() > 0; ++i)
	{
		const int32 RemoveIndex = FMath::RandRange(0, GameInstance->AcquiredRelicIDs.Num() - 1);
		const FName RemovedRelicID = GameInstance->AcquiredRelicIDs[RemoveIndex];
		GameInstance->AcquiredRelicIDs.RemoveAt(RemoveIndex);

		if (RelicComp)
		{
			for (int32 r = 0; r < RelicComp->Relics.Num(); ++r)
			{
				if (RelicComp->Relics[r].RelicID == RemovedRelicID)
				{
					RelicComp->Relics.RemoveAt(r);
					break;
				}
			}
			UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 성유물 제거 라이브 반영: %s"), *RemovedRelicID.ToString());
		}
	}
}

void ACNF_EventManager::EndEvent()
{
	if (ActiveEventWidget)
	{
		ActiveEventWidget->RemoveFromParent();
		ActiveEventWidget = nullptr;
	}

	CurrentEventRow = FCNF_EventDataRow();

	// 이벤트 방 종료 - NodeManager 가 이걸 구독해 다음 층으로 진행한다.
	OnEventFinished.Broadcast();
}
