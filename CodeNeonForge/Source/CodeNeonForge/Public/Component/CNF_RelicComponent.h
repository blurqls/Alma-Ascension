// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/CNF_RelicDataRow.h"
#include "CNF_RelicComponent.generated.h"

// 혹시 몰라서 (UI 쪽 연동 델리게이트도 미리 작성해두었습니다!) 

/* 성유물 획득 시 . */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRelicObtained,         FCNF_RelicItem,        NewRelic);

/* OnBattleStart -> 보유 성유물 스탯 합산 결과 방송. BattleManager 가 수신해 AttributeSet 에 적용. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRelicBattleStartBonus, FCNF_RelicBattleBonus, Bonus);

/* 공격 카드 N번 시전 트리거 발동 시. BattleManager 가 수신해 대미지 연산에 반영. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRelicDamageMultiplier, FName, RelicID, float, Multiplier);

/* OnBattleEnd -> 보유 성유물 회복량 합산 결과 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRelicBattleEndHeal,    float, TotalHealAmount);

/* 보유 성유물 목록이 변경(시작 유물 주입/전투 개시 등)될 때 방송. UI(RelicBar)가 수신해 전체 갱신. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRelicsChanged);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CODENEONFORGE_API UCNF_RelicComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCNF_RelicComponent();
	
	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	TArray<FCNF_RelicItem> Relics;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic")
	TObjectPtr<UDataTable> RelicDataTable;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic")
	TObjectPtr<UDataTable> RecipeDataTable;

	/* 저주 유물 전용 DataTable (FCNF_RelicDataRow 재사용, ExpireScope/MaxTriggerCount 등 필드만 채워서 사용).
	 * 일반 RelicDataTable 과 완전히 분리되어 상점/합성/도감 등 기존 유물 UI 에 노출되지 않는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Relic")
	TObjectPtr<UDataTable> TimedRelicDataTable;

	/* 저주 유물 지급 (EventManager 전용 진입점). TimedRelicDataTable 에서 조회해 Relics 에 등록하고
	 * GameInstance::ActiveTimedRelics 에도 진행 상태를 기록해 Level 재로드에도 살아남게 한다. */
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void GrantTimedRelic(FName TimedRelicID);


	UFUNCTION(BlueprintCallable, Category = "Relic")
	FCNF_RelicItem SynthesizeWithRecipe(
		const TArray<int32>&          IngredientIndices,
		const TArray<FCNF_RelicItem>& RandomFallbackPool);

	
	UFUNCTION(BlueprintCallable, Category = "Relic")
	FCNF_RelicItem GrantRandomRelic(const TArray<FCNF_RelicItem>& CandidatePool);

	/* ⭐️ 유물 획득 즉시 1회성 효과 (골드 지급, 최대체력 증가, 체력 회복) 연산 */
	void ProcessOnAcquireEffects(const FCNF_RelicItem& Item);

	UFUNCTION(BlueprintCallable, Category = "Relic")
	void OnBattleStart();

	
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void OnCardPlayed(bool bIsAttackCard);

	
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void OnBattleEnd();

	/* 치명상 발생 시 부활 성유물(bCanResurrect)을 보유 중인지 확인하고, 있으면 1회 발동하여 소모 처리 후 부활 체력량을 반환 */
	UFUNCTION(BlueprintCallable, Category = "Relic")
	bool TryConsumeResurrectRelic(float MaxHealth, float& OutHealAmount, FName& OutRelicID);

	

	UPROPERTY(BlueprintAssignable, Category = "Relic|Delegates")
	FOnRelicObtained OnRelicObtained;

	UPROPERTY(BlueprintAssignable, Category = "Relic|Delegates")
	FOnRelicBattleStartBonus OnRelicBattleStartBonus;

	UPROPERTY(BlueprintAssignable, Category = "Relic|Delegates")
	FOnRelicDamageMultiplier OnRelicDamageMultiplier;

	UPROPERTY(BlueprintAssignable, Category = "Relic|Delegates")
	FOnRelicBattleEndHeal OnRelicBattleEndHeal;

	/* 보유 성유물 목록이 바뀌면 방송 → UI 자동 갱신 (시작 유물 주입/전투 개시 포함). */
	UPROPERTY(BlueprintAssignable, Category = "Relic|Delegates")
	FOnRelicsChanged OnRelicsChanged;

	/* 현재 예약된 공격 대미지 배율 (기본 1.0f, 유물 조건 달성 시 배율 세팅) */
	UPROPERTY(BlueprintReadOnly, Category = "Relic")
	float PendingAttackDamageMultiplier = 1.0f;

	/* 예약된 대미지 배율을 가져오고 1.0f 로 초기화 */
	UFUNCTION(BlueprintCallable, Category = "Relic")
	float ConsumeAttackDamageMultiplier();

	/* 현재 예약된 대미지 배율 조회 (소비하지 않음) */
	UFUNCTION(BlueprintPure, Category = "Relic")
	float GetPendingAttackDamageMultiplier() const { return PendingAttackDamageMultiplier; }

protected:
	virtual void BeginPlay() override;

private:
	
	TMap<FName, int32> CardPlayCounters;

	
	const FCNF_RelicDataRow* FindRelicRow(FName RelicID, bool bIsTimed = false) const;

	
	TArray<FCNF_RelicItem> FilterRelicPool(const TArray<FCNF_RelicItem>& Pool) const;

	
	bool CheckRecipeMatch(const TArray<FName>& IngredientIDs, FName& OutResultID) const;

	
	void ConsumeIngredients(const TArray<int32>& IngredientIndices);

	
	FCNF_RelicItem MakeRelicItem(FName RelicID) const;
};
