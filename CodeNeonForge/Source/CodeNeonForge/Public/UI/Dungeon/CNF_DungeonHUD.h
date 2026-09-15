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
class UCNF_DungeonStatusBar;

/**
 *
 */
UCLASS()
class CODENEONFORGE_API ACNF_DungeonHUD : public AHUD
{
	GENERATED_BODY()

public:
	ACNF_DungeonHUD();

public:
	/* 뷰포트 Z-Order 명명 상수 */
	static constexpr int32 ZOrder_MainDungeon   = 0;
	static constexpr int32 ZOrder_StageClear    = 1;
	static constexpr int32 ZOrder_CombatReward  = 2;
	static constexpr int32 ZOrder_CardDraft     = 3;
	static constexpr int32 ZOrder_StatusBar     = 10;
	static constexpr int32 ZOrder_NodeSelect    = 50;

	/* NodeManager 스폰 대기 지연 재시도 간격(초) */
	static constexpr float NodeManagerBindRetryInterval = 0.3f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/* 던전 메인 전투/손패 UI 위젯 클래스 (WBP_DungeonUI) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Classes")
	TSubclassOf<UCNF_DungeonWidget> DungeonWidgetClass;

	UPROPERTY()
	TObjectPtr<UCNF_DungeonWidget> DungeonWidgetInstance;

	/* 2~9층 노드 3택 지도 UI 클래스 (WBP_NodeSelectUI) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Classes")
	TSubclassOf<UCNF_NodeSelectUI> NodeSelectWidgetClass;

	UPROPERTY()
	TObjectPtr<UCNF_NodeSelectUI> NodeSelectWidgetInstance;

	/* 슬레이 더 스파이어 스타일 전투 승리 전리품 보상 화면 클래스 (WBP_CombatRewardScreen) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Classes")
	TSubclassOf<UCNF_CombatRewardScreen> CombatRewardScreenClass;

	UPROPERTY()
	TObjectPtr<UCNF_CombatRewardScreen> CombatRewardScreenInstance;

	/* 카드 보상 3장 선택 드래프트 UI 클래스 (WBP_CardRewardDraft) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Classes")
	TSubclassOf<UCNF_CardRewardDraft> CardRewardDraftClass;

	UPROPERTY()
	TObjectPtr<UCNF_CardRewardDraft> CardRewardDraftInstance;

	/* 스테이지(10층) 보스 클리어 후 2택 UI 클래스 (WBP_StageClearUI) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Classes")
	TSubclassOf<UCNF_StageClearUI> StageClearWidgetClass;

	UPROPERTY()
	TObjectPtr<UCNF_StageClearUI> StageClearWidgetInstance;

	// 던전 진행 중 상시 표시되는 상단 상태바(지도 보기/설정 버튼 + 층수/골드/체력) UI 인스턴스 참조.
	// 더 이상 이 HUD가 별도로 생성/AddToViewport 하지 않는다 - WBP_DungeonUI 디자이너 안에 직접
	// 배치된 자식 위젯을, DungeonWidgetInstance 생성 직후 GetStatusBar()로 참조만 가져와 캐싱한다
	// (OnMapButtonClicked 구독을 위해 필요).
	UPROPERTY()
	TObjectPtr<UCNF_DungeonStatusBar> StatusBarWidgetInstance;

private:
	/* NodeSelectWidgetInstance 단일 생성 및 반환 헬퍼 (중복 생성 방지) */
	UCNF_NodeSelectUI* GetOrCreateNodeSelectWidget();

	// StatusBarWidgetInstance::OnMapButtonClicked 구독 콜백. NodeSelectWidgetInstance를 보기 모드로 토글한다.
	UFUNCTION()
	void HandleMapButtonClicked();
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
