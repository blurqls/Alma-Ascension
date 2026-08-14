// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Core/CNF_BattleManager.h"
#include "CNF_DungeonHUD.generated.h"

class UCNF_DungeonWidget;
class UCNF_NodeSelectUI;
class UCNF_CardRewardDraft;
class UCNF_StageClearUI;
class UCNF_CombatRewardScreen;

/**
 *
 */
UCLASS()
class CODENEONFORGE_API ACNF_DungeonHUD : public AHUD
{
	GENERATED_BODY()

public:
	ACNF_DungeonHUD();

protected:
	virtual void BeginPlay() override;

	// 던전 위젯 클래스 , 인스턴스
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCNF_DungeonWidget> DungeonWidgetClass;

	UPROPERTY()
	TObjectPtr<UCNF_DungeonWidget> DungeonWidgetInstance;

	// 2~9층 노드 3택 UI 클래스, 인스턴스
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCNF_NodeSelectUI> NodeSelectWidgetClass;

	UPROPERTY()
	TObjectPtr<UCNF_NodeSelectUI> NodeSelectWidgetInstance;

	// 슬레이 더 스파이어 스타일 전투 승리 보상 화면 클래스, 인스턴스
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCNF_CombatRewardScreen> CombatRewardScreenClass;

	UPROPERTY()
	TObjectPtr<UCNF_CombatRewardScreen> CombatRewardScreenInstance;

	// 보상방(카드 드래프트) UI 클래스, 인스턴스. 기존 UCNF_CardRewardDraft(WBP_CardRewardDraft)를 재사용.
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCNF_CardRewardDraft> CardRewardDraftClass;

	UPROPERTY()
	TObjectPtr<UCNF_CardRewardDraft> CardRewardDraftInstance;

	// 스테이지(10층) 클리어 후 2택 UI 클래스, 인스턴스
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCNF_StageClearUI> StageClearWidgetClass;

	UPROPERTY()
	TObjectPtr<UCNF_StageClearUI> StageClearWidgetInstance;

private:
	/* NodeManager 가 BeginPlay 시점에 아직 스폰/리플리케이트되지 않았을 수 있어 약간 지연 후 바인딩한다. */
	FTimerHandle BindNodeManagerTimerHandle;

	void BindToNodeManager();

	UFUNCTION()
	void HandleRewardReady(FCNF_BattleReward Reward);

	UFUNCTION()
	void HandleCardDraftRequested(const TArray<FName>& CardOptions);

	UFUNCTION()
	void HandleCardRewardSelected(FName ChosenCardID);

	UFUNCTION()
	void HandleCardRewardSkipped();

	UFUNCTION()
	void HandleCombatRewardProceeded();
};
