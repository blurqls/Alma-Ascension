#include "Component/CNF_DeckComponent.h"
#include "Data/CNF_CardDataRow.h"
#include "Math/UnrealMathUtility.h"

UCNF_DeckComponent::UCNF_DeckComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCNF_DeckComponent::BeginPlay()
{
	Super::BeginPlay();
	InitDeck();
}

void UCNF_DeckComponent::InitDeck()
{
	if (MasterDeck.IsEmpty())
	{
		return;
	}

	Deck = MasterDeck;
	DiscardPile.Empty();
	ExhaustPile.Empty();
	Hand.Empty();

	// 피셔-예이트 셔플
	for (int32 i = Deck.Num() - 1; i > 0; --i)
	{
		const int32 j = FMath::RandRange(0, i);
		Deck.Swap(i, j);
	}
}

// 카드 드로우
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

		const FName DrawnCardID = Deck.Pop();
		Hand.Add(DrawnCardID);
		OnCardDrawn.Broadcast(DrawnCardID);
	}
}

void UCNF_DeckComponent::OnCardPlayed(int32 HandIndex)
{
	if (!Hand.IsValidIndex(HandIndex))
	{
		return;
	}

	const FName PlayedCardID = Hand[HandIndex];
	Hand.RemoveAt(HandIndex);

	bool bShouldExhaust = false;
	if (CardDataTable && !PlayedCardID.IsNone())
	{
		if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(
			PlayedCardID, TEXT("CNF_DeckComponent::OnCardPlayed")))
		{
			bShouldExhaust = Row->bExhaust;
			if (!bShouldExhaust && Row->AbilityClass)
			{
				if (const UCNF_Ability_CardBase* CDO = Row->AbilityClass->GetDefaultObject<UCNF_Ability_CardBase>())
				{
					bShouldExhaust = CDO->bExhausted;
				}
			}
		}
	}

	if (bShouldExhaust)
	{
		ExhaustPile.Add(PlayedCardID);
		OnCardExhausted.Broadcast(PlayedCardID);
	}
	else
	{
		DiscardPile.Add(PlayedCardID);
		OnCardDiscarded.Broadcast(PlayedCardID);
	}
}

// 패 버리기
void UCNF_DeckComponent::DiscardHand()
{
	for (int32 i = Hand.Num() - 1; i >= 0; --i)
	{
		const FName CardID = Hand[i];
		bool bEthereal = false;

		if (CardDataTable && !CardID.IsNone())
		{
			if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(
				CardID, TEXT("CNF_DeckComponent::DiscardHand")))
			{
				bEthereal = Row->bEthereal;
				if (!bEthereal && Row->AbilityClass)
				{
					if (const UCNF_Ability_CardBase* CDO = Row->AbilityClass->GetDefaultObject<UCNF_Ability_CardBase>())
					{
						bEthereal = CDO->bEthereal;
					}
				}
			}
		}

		// bEthereal 카드는 턴 종료 시 손패에 유지
		if (bEthereal)
		{
			continue;
		}

		Hand.RemoveAt(i);
		DiscardPile.Add(CardID);
		OnCardDiscarded.Broadcast(CardID);
	}
}

// Exhaust 카드 추가
void UCNF_DeckComponent::ExhaustCard(int32 HandIndex)
{
	if (!Hand.IsValidIndex(HandIndex))
	{
		return;
	}

	const FName CardID = Hand[HandIndex];
	Hand.RemoveAt(HandIndex);
	ExhaustPile.Add(CardID);
	OnCardExhausted.Broadcast(CardID);
}

// 덱에 카드 추가
void UCNF_DeckComponent::AddCardToDeck(FName NewCardID)
{
	if (!NewCardID.IsNone())
	{
		Deck.Add(NewCardID);
	}
}

// 덱에서 카드 제거 
bool UCNF_DeckComponent::RemoveCardFromDeck(int32 DeckIndex)
{
	if (!Deck.IsValidIndex(DeckIndex))
	{
		return false;
	}

	Deck.RemoveAt(DeckIndex);
	return true;
}

// 피셔-예이트 방식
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
