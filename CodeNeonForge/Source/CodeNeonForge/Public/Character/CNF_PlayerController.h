// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/CNF_BattleManager.h"
#include "CNF_PlayerController.generated.h"

class ACNF_CharacterBase;

UCLASS()
class CODENEONFORGE_API ACNF_PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACNF_PlayerController();

	/* 물약 슬롯 (인덱스 0~2). ECNFPotionType::None 이면 비어 있음. */
	UPROPERTY(BlueprintReadWrite, Replicated, Category = "Potion")
	TArray<ECNFPotionType> PotionSlots;

	// ─── Server RPCs ─────────────────────────────────────────────────────────

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_PlayCardAbility(int32 HandIndex, ACNF_CharacterBase* TargetChar);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_UsePotion(int32 SlotIndex, ACNF_CharacterBase* TargetChar);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_EndPlayerTurn();

	/* 2~9층 3택 선택지 중 하나를 선택. UI(Node Select)에서 호출. */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_SelectDungeonNode(int32 OptionIndex);

	/* 스테이지 클리어 후 "다음 스테이지 진행" 선택. UI(Stage Clear)에서 호출. */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_ChooseNextStage();

	/* 스테이지 클리어 후 "진행 저장 + Hall 복귀" 선택. UI(Stage Clear)에서 호출. */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_ChooseReturnToHall();

	/* 보상방에서 제시된 카드 3장 중 하나를 선택해(또는 NAME_None 으로 스킵) 보상을 확정. UI(CardRewardDraft)에서 호출. */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_ConfirmRoomReward(FName ChosenCardID);

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	ACNF_BattleManager* GetBattleManager() const;
	class ACNF_NodeManager* GetNodeManager() const;
};
