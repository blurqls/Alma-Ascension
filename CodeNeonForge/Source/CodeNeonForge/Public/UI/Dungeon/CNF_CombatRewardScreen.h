// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Core/CNF_BattleManager.h"
#include "CNF_CombatRewardScreen.generated.h"

class UTextBlock;
class UButton;
class UVerticalBox;
class UDataTable;
class UCNF_GameInstance;
class UCNF_CardRewardDraft;
class UCNF_RewardRowWidget;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCombatRewardProceeded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardDraftRequested, const TArray<FName>&, CardOptions);

/**
 * 슬레이 더 스파이어(Slay the Spire) 스타일 전투 승리 보상 목록 화면
 * 골드, 물약, 성유물, 카드 보상 항목을 나열하고 유저가 개별 수령 후 진행(PROCEED)할 수 있는 UI
 */
UCLASS()
class CODENEONFORGE_API UCNF_CombatRewardScreen : public UCNF_PopupBaseUI
{
	GENERATED_BODY()

public:
	UCNF_CombatRewardScreen(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	// ─── UI 바인딩 위젯 ─────────────────────────────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_Title;

	/* 보상 항목들이 세로로 나열되는 수직 박스 (Vertical Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> RewardListContainer;

	/* 보상 수령 후 다음 층으로 이동하는 계속 진행하기 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Proceed;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_Proceed;

	// ─── 데이터 테이블 참조 ───────────────────────────────────────────────────

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> RelicDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> PotionDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> CardDataTable;

	/* 카드 보상 클릭 시 띄울 3장 선택 드래프트 위젯 클래스 (WBP_CardRewardDraft) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UCNF_CardRewardDraft> CardRewardDraftWidgetClass;

	/* 보상 행(골드/물약/성유물/카드) 한 줄을 만드는 데 쓸 위젯 클래스 (WBP_RewardRow).
	   SetupRewards()가 필요한 종류마다 이 클래스로 CreateWidget해서 RewardListContainer에 추가한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UCNF_RewardRowWidget> RewardRowWidgetClass;

	/* 보상 행들 사이의 위/아래 간격(픽셀). 행 하나의 VerticalBoxSlot Padding(Top/Bottom)에
	   이 값이 그대로 들어가므로, 위아래로 붙어있는 두 행 사이의 실제 간격은 이 값의 2배가 된다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI", meta = (ClampMin = "0.0"))
	float RewardRowSpacing = 6.f;

	// ─── 보상 종류별 배경 이미지 ─────────────────────────────────────────────────
	// 예전에는 보상 종류를 버튼 틴트 색(네온 톤)으로 구분했는데, 그 대신 종류별로 이 텍스처를
	// 행의 배경 이미지로 보여준다. 비워두면(None) 그 종류는 배경 이미지 없이 표시된다.

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Background")
	TObjectPtr<UTexture2D> GoldRewardBackgroundImage;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Background")
	TObjectPtr<UTexture2D> PotionRewardBackgroundImage;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Background")
	TObjectPtr<UTexture2D> RelicRewardBackgroundImage;

	UPROPERTY(EditDefaultsOnly, Category = "Reward|Background")
	TObjectPtr<UTexture2D> CardRewardBackgroundImage;

public:
	// ─── 델리게이트 ─────────────────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Reward")
	FOnCombatRewardProceeded OnCombatRewardProceeded;

	UPROPERTY(BlueprintAssignable, Category = "Reward")
	FOnCardDraftRequested OnCardDraftRequested;

public:
	// ─── 인터페이스 ─────────────────────────────────────────────────────────────

	/* 전투 결과 보상 데이터를 바탕으로 UI 행을 동적으로 구성 */
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void SetupRewards(const FCNF_BattleReward& InReward);

	/* 카드 드래프트 창에서 카드를 선택하거나 스킵했을 때 호출되어 카드 행을 완료 상태로 갱신 */
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void MarkCardRewardClaimed(FName InChosenCardID = NAME_None);

	/* 카드 드래프트 창을 취소(스킵)하고 보상 화면으로 복귀했을 때 카드 버튼을 다시 활성화 */
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void ReEnableCardRewardButton();

private:
	// ─── 내부 상태 및 이벤트 핸들러 ─────────────────────────────────────────────

	FCNF_BattleReward CachedReward;
	FName ClaimedCardID = NAME_None;
	bool bGoldClaimed   = false;
	bool bPotionClaimed = false;
	bool bRelicClaimed  = false;
	bool bCardClaimed   = false;

	// 보상 행 위젯 참조 캐싱 (상태 갱신용). RewardRowWidgetClass로 SetupRewards마다 새로 만들어진다.
	UPROPERTY()
	TObjectPtr<UCNF_RewardRowWidget> GoldRewardRow;

	UPROPERTY()
	TObjectPtr<UCNF_RewardRowWidget> PotionRewardRow;

	UPROPERTY()
	TObjectPtr<UCNF_RewardRowWidget> RelicRewardRow;

	UPROPERTY()
	TObjectPtr<UCNF_RewardRowWidget> CardRewardRow;

	UFUNCTION()
	void OnGoldClicked();

	UFUNCTION()
	void OnPotionClicked();

	UFUNCTION()
	void OnRelicClicked();

	UFUNCTION()
	void OnCardClicked();

	UFUNCTION()
	void OnProceedClicked();

	/* 물약 슬롯 가득 참 피드백 텍스트 복구 핸들러 */
	UFUNCTION()
	void ResetPotionRewardText();

	UCNF_GameInstance* GetCNFGameInstance() const;

	/* 중복 진행 클릭 방어 플래그 */
	bool bProceedClicked = false;

	FTimerHandle PotionFeedbackTimerHandle;
	FText OriginalPotionRewardText;
};
