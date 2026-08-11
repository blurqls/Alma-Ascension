// Fill out your copyright notice in the Description page of Project Settings.

#include "Component/CNF_RelicComponent.h"
#include "Math/UnrealMathUtility.h"

UCNF_RelicComponent::UCNF_RelicComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCNF_RelicComponent::BeginPlay()
{
	Super::BeginPlay();
}

const FCNF_RelicDataRow* UCNF_RelicComponent::FindRelicRow(FName RelicID) const
{
	if (!RelicDataTable || RelicID.IsNone())
	{
		return nullptr;
	}
	return RelicDataTable->FindRow<FCNF_RelicDataRow>(RelicID, TEXT("CNF_RelicComponent"));
}

TArray<FCNF_RelicItem> UCNF_RelicComponent::FilterRelicPool(const TArray<FCNF_RelicItem>& Pool) const
{
	TSet<FName> OwnedIDs;
	for (const FCNF_RelicItem& Owned : Relics)
	{
		OwnedIDs.Add(Owned.RelicID);
	}

	TArray<FCNF_RelicItem> Filtered;
	for (const FCNF_RelicItem& Item : Pool)
	{
		if (!Item.bIsRecipeExclusive && !OwnedIDs.Contains(Item.RelicID))
		{
			Filtered.Add(Item);
		}
	}
	return Filtered;
}

bool UCNF_RelicComponent::CheckRecipeMatch(const TArray<FName>& IngredientIDs, FName& OutResultID) const
{
	if (!RecipeDataTable || IngredientIDs.IsEmpty())
	{
		return false;
	}

	TArray<FName> SortedInput = IngredientIDs;
	SortedInput.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });

	bool bMatched = false;
	RecipeDataTable->ForeachRow<FCNF_RelicRecipeRow>(
		TEXT("CheckRecipeMatch"),
		[&](const FName& /*Key*/, const FCNF_RelicRecipeRow& Row)
		{
			if (bMatched || Row.IngredientRelicIDs.Num() != SortedInput.Num())
			{
				return;
			}

			TArray<FName> SortedRecipe = Row.IngredientRelicIDs;
			SortedRecipe.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });

			if (SortedRecipe == SortedInput)
			{
				OutResultID = Row.ResultRelicID;
				bMatched    = true;
			}
		});

	return bMatched;
}

void UCNF_RelicComponent::ConsumeIngredients(const TArray<int32>& IngredientIndices)
{
	TArray<int32> UniqueSorted = IngredientIndices;
	// 중복 인덱스 제거 후 내림차순 정렬하여 안전하게 RemoveAt 실행
	UniqueSorted.Sort([](int32 A, int32 B) { return A > B; });

	int32 LastIdx = -1;
	for (int32 Idx : UniqueSorted)
	{
		if (Idx != LastIdx && Relics.IsValidIndex(Idx))
		{
			Relics.RemoveAt(Idx);
			LastIdx = Idx;
		}
	}
}

FCNF_RelicItem UCNF_RelicComponent::MakeRelicItem(FName RelicID) const
{
	FCNF_RelicItem Item;
	Item.RelicID = RelicID;

	if (const FCNF_RelicDataRow* Row = FindRelicRow(RelicID))
	{
		Item.bIsRecipeExclusive = Row->bIsRecipeExclusive;
	}

	return Item;
}



FCNF_RelicItem UCNF_RelicComponent::SynthesizeWithRecipe(
	const TArray<int32>&          IngredientIndices,
	const TArray<FCNF_RelicItem>& RandomFallbackPool)
{
	
	TArray<FName> IngredientIDs;
	for (int32 Idx : IngredientIndices)
	{
		if (Relics.IsValidIndex(Idx))
		{
			IngredientIDs.Add(Relics[Idx].RelicID);
		}
	}

	FCNF_RelicItem ResultRelic;
	FName ResultID;

	
	if (CheckRecipeMatch(IngredientIDs, ResultID))
	{
		ResultRelic = MakeRelicItem(ResultID);
	}
	else
	{
		
		TArray<FCNF_RelicItem> ValidPool = FilterRelicPool(RandomFallbackPool);
		if (ValidPool.Num() > 0)
		{
			ResultRelic = ValidPool[FMath::RandRange(0, ValidPool.Num() - 1)];
		}
	}

	
	ConsumeIngredients(IngredientIndices);

	if (!ResultRelic.RelicID.IsNone())
	{
		Relics.Add(ResultRelic);
		CardPlayCounters.Add(ResultRelic.RelicID, 0);
		OnRelicObtained.Broadcast(ResultRelic);
	}

	return ResultRelic;
}



FCNF_RelicItem UCNF_RelicComponent::GrantRandomRelic(const TArray<FCNF_RelicItem>& CandidatePool)
{
	TArray<FCNF_RelicItem> ValidPool = FilterRelicPool(CandidatePool);

	FCNF_RelicItem ResultRelic;
	if (ValidPool.Num() > 0)
	{
		ResultRelic = ValidPool[FMath::RandRange(0, ValidPool.Num() - 1)];
		Relics.Add(ResultRelic);
		CardPlayCounters.Add(ResultRelic.RelicID, 0);
		OnRelicObtained.Broadcast(ResultRelic);
	}

	return ResultRelic;
}



void UCNF_RelicComponent::OnBattleStart()
{
	CardPlayCounters.Empty();

	FCNF_RelicBattleBonus TotalBonus;

	for (const FCNF_RelicItem& Item : Relics)
	{
		CardPlayCounters.Add(Item.RelicID, 0);

		const FCNF_RelicDataRow* Row = FindRelicRow(Item.RelicID);
		if (!Row)
		{
			continue;
		}

		TotalBonus.BonusMana     += Row->BonusMana;
		TotalBonus.BonusBlock    += Row->BonusBlock;
		TotalBonus.BonusStrength += Row->BonusStrength;
	}

	OnRelicBattleStartBonus.Broadcast(TotalBonus);
}


void UCNF_RelicComponent::OnCardPlayed(bool bIsAttackCard)
{
	if (!bIsAttackCard)
	{
		return;
	}

	for (const FCNF_RelicItem& Item : Relics)
	{
		const FCNF_RelicDataRow* Row = FindRelicRow(Item.RelicID);
		if (!Row || Row->CardTriggerInterval <= 0)
		{
			continue;
		}

		int32& Counter = CardPlayCounters.FindOrAdd(Item.RelicID);
		++Counter;

		if (Counter >= Row->CardTriggerInterval)
		{
			Counter = 0;
			OnRelicDamageMultiplier.Broadcast(Item.RelicID, Row->AttackDamageMultiplier);
		}
	}
}



void UCNF_RelicComponent::OnBattleEnd()
{
	float TotalHeal = 0.f;

	for (const FCNF_RelicItem& Item : Relics)
	{
		const FCNF_RelicDataRow* Row = FindRelicRow(Item.RelicID);
		if (Row)
		{
			TotalHeal += Row->EndBattleHealAmount;
		}
	}

	OnRelicBattleEndHeal.Broadcast(TotalHeal);
}
