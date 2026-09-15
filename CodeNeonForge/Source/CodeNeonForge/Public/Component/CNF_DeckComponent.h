// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "CNF_DeckComponent.generated.h"

// UI 연동 델리게이트 (FName CardID 기반)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardDrawn,      FName, DrawnCardID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardDiscarded,  FName, DiscardedCardID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardExhausted,  FName, ExhaustedCardID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDeckReshuffled);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CODENEONFORGE_API UCNF_DeckComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCNF_DeckComponent();

	// ─── 4대 카드 메모리 영역 (FName CardID 경량화) ───────────────────────────────

	/* 뽑을 덱 (Draw Pile) */
	UPROPERTY(BlueprintReadOnly, Category = "Deck")
	TArray<FName> Deck;

	/* 현재 손패 (Hand) */
	UPROPERTY(BlueprintReadOnly, Category = "Deck")
	TArray<FName> Hand;

	/* 버림 더미 (Discard Pile) */
	UPROPERTY(BlueprintReadOnly, Category = "Deck")
	TArray<FName> DiscardPile;

	/* 소멸 덱 (Exhaust Pile) — 해당 전투 동안 영구 제외 */
	UPROPERTY(BlueprintReadOnly, Category = "Deck")
	TArray<FName> ExhaustPile;

	// ─── 설정 값 ────────────────────────────────────────────────────────────

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Deck")
	int32 MaxHandSize = 10;

	/** 마스터 덱 카드 ID 목록 (GameInstance 등에서 주입). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Deck")
	TArray<FName> MasterDeck;

	/* 카드 마스터 데이터 테이블 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Deck")
	TObjectPtr<UDataTable> CardDataTable;

	// ─── 핵심 알고리즘──────────────────────────────────────────────────────────

	/* MasterDeck 으로부터 Deck 복사 및 Fisher-Yates 셔플 수행 */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void InitDeck();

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

	/* 카드 소멸(Exhaust) 공통 처리 및 턴 버프(무감각 등) 연계 트리거 일원화 */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void HandleCardExhaustedEffects(FName ExhaustedCardID);

	/* DiscardPile 을 Fisher-Yates 셔플하여 Deck 으로 재구성. */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void ShuffleDiscardPileIntoDeck();

	/* Deck 끝에 카드 ID 추가 (전투 중 카드 획득 등). */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void AddCardToDeck(FName NewCardID);

	/** Deck[DeckIndex] 의 카드를 제거. 유효하지 않은 인덱스면 false 반환. */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	bool RemoveCardFromDeck(int32 DeckIndex);

	/** MasterDeck 에서 해당 CardID 를 찾아 안전하게 제거. 유효하지 않거나 없으면 false 반환. */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	bool RemoveCardFromDeckByID(FName CardID);

	/** MasterDeck[DeckIndex] 의 카드를 강화(+) 버전으로 업그레이드. */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	bool UpgradeCardInDeck(int32 DeckIndex);

	/** MasterDeck[DeckIndex] 의 카드에 지정된 마법 부여(인챈트) 속성을 부여. */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	bool EnchantCardInDeck(int32 DeckIndex, ECNF_CardEnchantment Enchantment);

	/* 전투 진입 시 마스터 덱 카드 에셋(VFX, SFX, 애니메이션, 텍스처)을 메모리에 사전 로드하여 첫 시전 시 끊김(Hitch)을 방지 */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void PreloadDeckAssets();

	/* 🛡️ 사전 로드된 카드 에셋 캐시를 해제하여 메모리 누수 및 장시간 플레이 시 VRAM/RAM 팽창 방지 */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void ClearPreloadedAssets();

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
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/* 프리로드된 에셋들이 GC에 의해 수집되지 않도록 메모리에 상주시키는 캐시 배열 */
	UPROPERTY()
	TArray<TObjectPtr<UObject>> PreloadedCardAssets;
};
