#include "Component/CNF_DeckComponent.h"
#include "Data/CNF_CardDataRow.h"
#include "Math/UnrealMathUtility.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

UCNF_DeckComponent::UCNF_DeckComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UDataTable> CardDTFinder(TEXT("/Game/Data/DT_CardData"));
	if (CardDTFinder.Succeeded())
	{
		CardDataTable = CardDTFinder.Object;
	}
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
		UE_LOG(LogCNF, Verbose, TEXT("[DeckComponent] InitDeck 스킵: MasterDeck이 비어있음 (%s)"),
			GetOwner() ? *GetOwner()->GetName() : TEXT("Owner없음"));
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

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] InitDeck 완료 (%s): %d장 셔플됨"),
		GetOwner() ? *GetOwner()->GetName() : TEXT("Owner없음"), Deck.Num());
}

// 카드 드로우
void UCNF_DeckComponent::DrawCards(int32 Count)
{
	if (Count <= 0)
	{
		return;
	}

	const int32 HandBefore = Hand.Num();
	bool bAnyDrawn = false;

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
		bAnyDrawn = true;
	}

	// 카드마다 매번 UI 전체를 다시 그리게 하지 않도록, 실제로 뽑힌 게 있을 때 한 번만 알립니다.
	if (bAnyDrawn)
	{
		OnCardDrawn.Broadcast(NAME_None);
	}

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] DrawCards(%d): 손패 %d→%d장, DrawPile=%d장 남음"),
		Count, HandBefore, Hand.Num(), Deck.Num());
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
					bShouldExhaust = CDO->CurrentCardData.bExhaust;
				}
			}
		}
	}

	if (bShouldExhaust)
	{
		ExhaustPile.Add(PlayedCardID);
		OnCardExhausted.Broadcast(PlayedCardID);
		UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 카드 소멸: %s → ExhaustPile"), *PlayedCardID.ToString());
	}
	else
	{
		DiscardPile.Add(PlayedCardID);
		OnCardDiscarded.Broadcast(PlayedCardID);
		UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 카드 사용: %s → DiscardPile"), *PlayedCardID.ToString());
	}
}

// 패 버리기
void UCNF_DeckComponent::DiscardHand()
{
	const int32 HandSizeBefore = Hand.Num();
	bool bAnyDiscarded = false;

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
						bEthereal = CDO->CurrentCardData.bEthereal;
					}
				}
			}
		}

		// bEthereal(휘발성) 카드는 턴 종료 시 미사용 시 소멸(Exhaust) 덱으로 이동
		if (bEthereal)
		{
			Hand.RemoveAt(i);
			ExhaustPile.Add(CardID);
			OnCardExhausted.Broadcast(CardID);
			bAnyDiscarded = true;
			UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 휘발성(Ethereal) 카드 턴 종료 소멸: %s → ExhaustPile"), *CardID.ToString());
			continue;
		}

		Hand.RemoveAt(i);
		DiscardPile.Add(CardID);
		bAnyDiscarded = true;
	}

	// 카드마다 매번 UI 전체를 다시 그리게 하지 않도록, 실제로 버려지거나 소멸된 게 있을 때 한 번만 알립니다.
	if (bAnyDiscarded)
	{
		OnCardDiscarded.Broadcast(NAME_None);
	}

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] DiscardHand: %d장 정리 완료 (남은 손패=%d장, 소멸덱=%d장)"),
		HandSizeBefore - Hand.Num(), Hand.Num(), ExhaustPile.Num());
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

	const int32 RecycledCount = DiscardPile.Num();
	Deck.Append(DiscardPile);
	DiscardPile.Empty();

	const int32 N = Deck.Num();
	for (int32 i = N - 1; i > 0; --i)
	{
		const int32 j = FMath::RandRange(0, i);
		Deck.Swap(i, j);
	}

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] DiscardPile → Deck 재셔플: %d장"), RecycledCount);
	OnDeckReshuffled.Broadcast();
}
