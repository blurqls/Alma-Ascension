// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/CNF_PotionDataRow.h"
#include "CNF_PotionComponent.generated.h"

class UCNF_AttributeSet;


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPotionUsed,      int32, SlotIndex);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPotionEquipped, int32, SlotIndex, FName, PotionID);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CODENEONFORGE_API UCNF_PotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCNF_PotionComponent();

	
	UPROPERTY(BlueprintReadOnly, Category = "Potion")
	TArray<FCNF_PotionSlot> PotionSlots;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion")
	TObjectPtr<UDataTable> PotionDataTable;

	
	UFUNCTION(BlueprintCallable, Category = "Potion")
	bool UsePotion(int32 SlotIndex, AActor* TargetActor);

	
	UFUNCTION(BlueprintCallable, Category = "Potion")
	bool EquipPotion(FName PotionID);


	UFUNCTION(BlueprintCallable, Category = "Potion")
	void DiscardPotion(int32 SlotIndex);

	/* 치명상 발생 시 부활 물약(Resurrect)을 보유 중인지 확인하고, 있으면 즉시 자동 소모하여 부활 체력량을 반환 */
	UFUNCTION(BlueprintCallable, Category = "Potion")
	bool TryConsumeResurrectPotion(float MaxHealth, float& OutHealAmount, FName& OutPotionID);

	UFUNCTION(BlueprintPure, Category = "Potion")
	bool IsSlotEmpty(int32 SlotIndex) const;

	

	UPROPERTY(BlueprintAssignable, Category = "Potion|Delegates")
	FOnPotionUsed OnPotionUsed;

	UPROPERTY(BlueprintAssignable, Category = "Potion|Delegates")
	FOnPotionEquipped OnPotionEquipped;

protected:
	virtual void BeginPlay() override;

private:
	
	const FCNF_PotionDataRow* FindPotionRow(FName PotionID) const;

	
	UCNF_AttributeSet* GetOwnerAttributeSet() const;

	
	UCNF_AttributeSet* GetTargetAttributeSet(AActor* TargetActor) const;

	
	void ClearSlot(int32 SlotIndex);
};
