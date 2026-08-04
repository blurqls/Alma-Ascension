// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CNF_PlayerController.generated.h"

class ACNF_BattleManager;
class ACNF_CharacterBase;

UENUM(BlueprintType)
enum class ECNFPotionType : uint8
{
	None			UMETA(DisplayName = "None"),
	HealthPotion	UMETA(DisplayName = "Health Potion"),
	ManaPotion		UMETA(DisplayName = "Mana Potion"),
	PoisonPotion	UMETA(DisplayName = "Poison/Vulnerable Potion"),
	BombPotion		UMETA(DisplayName = "Bomb Potion"),
};

UCLASS()
class CODENEONFORGE_API ACNF_PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACNF_PlayerController();

	/* 물약 슬롯 (인덱스 0~2). ECNFPotionType::None 이면 비어 있음 */
	UPROPERTY(BlueprintReadWrite, Replicated, Category = "Potion")
	TArray<ECNFPotionType> PotionSlots;

	// ─── Server RPCs ─────────────

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_PlayCardAbility(int32 HandIndex, ACNF_CharacterBase* TargetChar);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_UsePotion(int32 SlotIndex, ACNF_CharacterBase* TargetChar);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_EndPlayerTurn();

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	ACNF_BattleManager* GetBattleManager() const;
};
