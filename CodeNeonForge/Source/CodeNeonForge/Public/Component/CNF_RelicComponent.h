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

	

	UPROPERTY(BlueprintAssignable, Category = "Relic|Delegates")
	FOnRelicObtained OnRelicObtained;

	UPROPERTY(BlueprintAssignable, Category = "Relic|Delegates")
	FOnRelicBattleStartBonus OnRelicBattleStartBonus;

	UPROPERTY(BlueprintAssignable, Category = "Relic|Delegates")
	FOnRelicDamageMultiplier OnRelicDamageMultiplier;

	UPROPERTY(BlueprintAssignable, Category = "Relic|Delegates")
	FOnRelicBattleEndHeal OnRelicBattleEndHeal;

protected:
	virtual void BeginPlay() override;

private:
	
	TMap<FName, int32> CardPlayCounters;

	
	const FCNF_RelicDataRow* FindRelicRow(FName RelicID) const;

	
	TArray<FCNF_RelicItem> FilterRelicPool(const TArray<FCNF_RelicItem>& Pool) const;

	
	bool CheckRecipeMatch(const TArray<FName>& IngredientIDs, FName& OutResultID) const;

	
	void ConsumeIngredients(const TArray<int32>& IngredientIndices);

	
	FCNF_RelicItem MakeRelicItem(FName RelicID) const;
};
