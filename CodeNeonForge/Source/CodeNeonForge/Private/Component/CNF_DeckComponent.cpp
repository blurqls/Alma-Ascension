// Fill out your copyright notice in the Description page of Project Settings.

#include "Component/CNF_DeckComponent.h"
#include "Math/UnrealMathUtility.h"

UCNF_DeckComponent::UCNF_DeckComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCNF_DeckComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!ensureMsgf(!MasterDeck.IsEmpty(), TEXT("CNF_DeckComponent: MasterDeck이 비어 있습니다. 블루프린트에서 카드를 채워주세요.")))
	{
		return;
	}

	Deck = MasterDeck;

	// 초기 셔플은 델리게이트 없이 인플레이스로 수행 (UI 미준비 상태)
	for (int32 i = Deck.Num() - 1; i > 0; --i)
	{
		const int32 j = FMath::RandRange(0, i);
		Deck.Swap(i, j);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// DrawCards
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_DeckComponent::DrawCards(int32 Count)
{
	if (Count <= 0)
	{
		return;
	}

	for (int32 i = 0; i < Count; ++i)
	{
		if (Hand.Num() >= MaxHandSize)
		{
			break;
		}

		// Deck 고갈 시 DiscardPile 셔플하여 재생성
		if (Deck.IsEmpty())
		{
			if (DiscardPile.IsEmpty())
			{
				break;
			}
			ShuffleDiscardPileIntoDeck();
		}

		TSubclassOf<UCNF_Ability_CardBase> DrawnCard = Deck.Pop();
		Hand.Add(DrawnCard);
		OnCardDrawn.Broadcast(DrawnCard);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// OnCardPlayed
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_DeckComponent::OnCardPlayed(int32 HandIndex)
{
	if (!Hand.IsValidIndex(HandIndex))
	{
		return;
	}

	TSubclassOf<UCNF_Ability_CardBase> PlayedCard = Hand[HandIndex];
	Hand.RemoveAt(HandIndex);

	const UCNF_Ability_CardBase* CardCDO = PlayedCard ? PlayedCard->GetDefaultObject<UCNF_Ability_CardBase>() : nullptr;
	const bool bShouldExhaust = CardCDO && CardCDO->bExhausted;

	if (bShouldExhaust)
	{
		ExhaustPile.Add(PlayedCard);
		OnCardExhausted.Broadcast(PlayedCard);
	}
	else
	{
		DiscardPile.Add(PlayedCard);
		OnCardDiscarded.Broadcast(PlayedCard);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// DiscardHand
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_DeckComponent::DiscardHand()
{
	for (int32 i = Hand.Num() - 1; i >= 0; --i)
	{
		TSubclassOf<UCNF_Ability_CardBase> Card = Hand[i];
		const UCNF_Ability_CardBase* CDO = Card ? Card->GetDefaultObject<UCNF_Ability_CardBase>() : nullptr;

		// bEthereal 카드는 턴 종료 시 유지
		if (CDO && CDO->bEthereal)
		{
			continue;
		}

		Hand.RemoveAt(i);
		DiscardPile.Add(Card);
		OnCardDiscarded.Broadcast(Card);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// ExhaustCard
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_DeckComponent::ExhaustCard(int32 HandIndex)
{
	if (!Hand.IsValidIndex(HandIndex))
	{
		return;
	}

	TSubclassOf<UCNF_Ability_CardBase> Card = Hand[HandIndex];
	Hand.RemoveAt(HandIndex);
	ExhaustPile.Add(Card);
	OnCardExhausted.Broadcast(Card);
}

// ─────────────────────────────────────────────────────────────────────────────
// AddCardToDeck
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_DeckComponent::AddCardToDeck(TSubclassOf<UCNF_Ability_CardBase> NewCard)
{
	if (NewCard)
	{
		Deck.Add(NewCard);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// RemoveCardFromDeck
// ─────────────────────────────────────────────────────────────────────────────
bool UCNF_DeckComponent::RemoveCardFromDeck(int32 DeckIndex)
{
	if (!Deck.IsValidIndex(DeckIndex))
	{
		return false;
	}

	Deck.RemoveAt(DeckIndex);
	return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// ShuffleDiscardPileIntoDeck  (Fisher-Yates)
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_DeckComponent::ShuffleDiscardPileIntoDeck()
{
	if (DiscardPile.IsEmpty())
	{
		return;
	}

	Deck.Append(DiscardPile);
	DiscardPile.Empty();

	const int32 N = Deck.Num();
	for (int32 i = N - 1; i > 0; --i)
	{
		const int32 j = FMath::RandRange(0, i);
		Deck.Swap(i, j);
	}

	OnDeckReshuffled.Broadcast();
}
