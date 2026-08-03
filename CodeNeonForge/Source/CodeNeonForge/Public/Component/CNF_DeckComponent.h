// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "CNF_DeckComponent.generated.h"

// UI 연동 델리게이트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardDrawn,      TSubclassOf<UCNF_Ability_CardBase>, DrawnCard);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardDiscarded,  TSubclassOf<UCNF_Ability_CardBase>, DiscardedCard);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardExhausted,  TSubclassOf<UCNF_Ability_CardBase>, ExhaustedCard);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDeckReshuffled);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CODENEONFORGE_API UCNF_DeckComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCNF_DeckComponent();

	// ─── 4대 카드 메모리 영역 ───────────────────────────────────────────────

	/* 뽑을 덱 (Draw Pile) */
	UPROPERTY(BlueprintReadOnly, Category = "Deck")
	TArray<TSubclassOf<UCNF_Ability_CardBase>> Deck;

	/* 현재 손패 (Hand) */
	UPROPERTY(BlueprintReadOnly, Category = "Deck")
	TArray<TSubclassOf<UCNF_Ability_CardBase>> Hand;

	/* 버림 더미 (Discard Pile) */
	UPROPERTY(BlueprintReadOnly, Category = "Deck")
	TArray<TSubclassOf<UCNF_Ability_CardBase>> DiscardPile;

	/* 소멸 덱 (Exhaust Pile) — 해당 전투 동안 영구 제외 */
	UPROPERTY(BlueprintReadOnly, Category = "Deck")
	TArray<TSubclassOf<UCNF_Ability_CardBase>> ExhaustPile;

	// ─── 설정 값 ────────────────────────────────────────────────────────────

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Deck")
	int32 MaxHandSize = 10;

	/** 마스터 덱 목록. BeginPlay 시 Deck 으로 복사 후 셔플. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Deck")
	TArray<TSubclassOf<UCNF_Ability_CardBase>> MasterDeck;

	// ─── 핵심 알고리즘──────────────────────────────────────────────────────────

	/*
	 * Count 만큼 손패로 드로우.
	 * Deck 고갈 시 DiscardPile 을 Fisher-Yates 셔플하여 Deck 재생성 후 이어서 드로우.
	 * Hand 가 MaxHandSize 에 도달하면 즉시 중단.
	 */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void DrawCards(int32 Count);

	/*
	 * 카드 시전 처리.
	 * bExhausted == true 이면 ExhaustPile, 아니면 DiscardPile 로 이동.
	 * @param HandIndex Hand 배열 내 인덱스
	 */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void OnCardPlayed(int32 HandIndex);

	/*
	 * 턴 종료 시 손패 버림.
	 * bEthereal 카드는 버리지 않고 유지.
	 */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void DiscardHand();

	/* Hand[HandIndex] 를 ExhaustPile 로 이동. */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void ExhaustCard(int32 HandIndex);

	/* DiscardPile 을 Fisher-Yates 셔플하여 Deck 으로 재구성. */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void ShuffleDiscardPileIntoDeck();

	/* Deck 끝에 카드 추가 (전투 중 카드 획득 등). */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void AddCardToDeck(TSubclassOf<UCNF_Ability_CardBase> NewCard);

	/** Deck[DeckIndex] 의 카드를 제거. 유효하지 않은 인덱스면 false 반환. */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	bool RemoveCardFromDeck(int32 DeckIndex);

	// ─── UMG UI 델리게이트 ──────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Deck|Delegates")
	FOnCardDrawn OnCardDrawn;

	UPROPERTY(BlueprintAssignable, Category = "Deck|Delegates")
	FOnCardDiscarded OnCardDiscarded;

	UPROPERTY(BlueprintAssignable, Category = "Deck|Delegates")
	FOnCardExhausted OnCardExhausted;

	UPROPERTY(BlueprintAssignable, Category = "Deck|Delegates")
	FOnDeckReshuffled OnDeckReshuffled;

protected:
	virtual void BeginPlay() override;
};
