// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "CNF_CampfireRestUI.generated.h"

class UTextBlock;
class UButton;
class UCNF_GameInstance;
class ACNF_CharacterBase;
class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCampfireRestCompleted);

/**
 * 바벨탑 휴식터(Campfire Rest) 화로 정비 화면 C++ 베이스 클래스
 * 1) 휴식 (체력 30% 회복), 2) 제련 (카드 1장 강화), 3) 성유물 연금술 선택지를 제공합니다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_CampfireRestUI : public UCNF_PopupBaseUI
{
	GENERATED_BODY()

public:
	UCNF_CampfireRestUI(const FObjectInitializer& ObjectInitializer);

	/* 뷰포트 Z-Order 명명 상수 */
	static constexpr int32 ZOrder_CampfireStatusBar = 100;
	static constexpr int32 ZOrder_CampfireSubModal  = 15;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	// ─── UI 위젯 바인딩 ─────────────────────────────────────────────────────────────

	/* 현재 플레이어 체력 표출 텍스트 (예: "HP 45 / 80") */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_HealthStatus;

	/* 상단 던전 상태 바 위젯 (WBP_DungeonStatusBar) 바인딩 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<class UCNF_DungeonStatusBar> WBP_DungeonStatusBar;

	/* 던전 상태 바 클래스 (WBP_DungeonStatusBar) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campfire|UI")
	TSubclassOf<class UCNF_DungeonStatusBar> DungeonStatusBarClass;

	/* 🛌 휴식 선택지 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Rest;

	/* 휴식 회복량 표시 텍스트 (예: "+24 HP 회복") */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_RestAmount;

	/* 🔨 제련 선택지 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Forge;

	/* 🔮 성유물 연금술 선택지 버튼. 같은 3대 선택지인 Btn_Rest/Btn_Forge 와 동일하게 필수로 지정 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Fusion;

	// 없으면 제련/연금술 완료 후(서브 모달 종료 후) 이 화면을 나갈 방법이 없어 진행이 막히므로
	// (ExecuteRestOption 경로는 자동으로 CompleteAndProceed 를 타지만, Forge/Fusion 경로는
	// 서브 모달 종료 후 이 버튼을 눌러야만 OnCampfireCompleted 가 브로드캐스트됨) 필수 바인딩으로 지정.
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Proceed;

	// ─── 서브 모달 위젯 클래스 지정 ──────────────────────────────────────────────────

	/* 카드 제련 모달 위젯 클래스 (WBP_CardUpgradeModal) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campfire|UI")
	TSubclassOf<UUserWidget> CardUpgradeModalClass;

	/* 성유물 연금술 모달 위젯 클래스 (WBP_RelicFusionModal) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campfire|UI")
	TSubclassOf<UUserWidget> RelicFusionModalClass;

	/* 카드 데이터테이블 에셋 (DT_CardData) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> CardDataTable;

	// ─── 수치 및 설정 ───────────────────────────────────────────────────────────────

	/* 기본 휴식 체력 회복 비율 (기본값: 30% = 0.30f) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campfire")
	float BaseHealRatio = 0.30f;

	/* 승천 5단계 이상 시 패널티 회복 비율 (20% = 0.20f) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Campfire")
	float AscensionHealRatio = 0.20f;

	/* 계산된 실제 회복 체력 수치 */
	UPROPERTY(BlueprintReadOnly, Category = "Campfire")
	float CalculatedHealAmount = 0.0f;

public:
	// ─── 델리게이트 이벤트 ─────────────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Campfire")
	FOnCampfireRestCompleted OnCampfireCompleted;

public:
	// ─── 정비 실행 인터페이스 (블루프린트 호출 가능) ─────────────────────────────────

	/* 🛌 휴식 실행 (체력 회복) */
	UFUNCTION(BlueprintCallable, Category = "Campfire")
	void ExecuteRestOption();

	/* 🔨 제련 실행 (카드 강화 모달 호출) */
	UFUNCTION(BlueprintCallable, Category = "Campfire")
	void ExecuteForgeOption();

	/* 🔮 성유물 연금술 실행 */
	UFUNCTION(BlueprintCallable, Category = "Campfire")
	void ExecuteFusionOption();

	/* 정비 완료 후 지도/다음 층 전이 */
	UFUNCTION(BlueprintCallable, Category = "Campfire")
	void CompleteAndProceed();

private:
	UFUNCTION()
	void OnRestButtonClicked();

	UFUNCTION()
	void OnForgeButtonClicked();

	UFUNCTION()
	void OnFusionButtonClicked();

	UFUNCTION()
	void OnProceedButtonClicked();

	UFUNCTION()
	void HandleChildModalCompleted(FName ResultID);

	UFUNCTION()
	void HandleChildModalCancelled();

	void SetCampfireButtonsEnabled(bool bEnabled);

	void UpdateRestUI();
	UCNF_GameInstance* GetCNFGameInstance() const;
	ACNF_CharacterBase* GetPlayerCharacter() const;

	/* 상호작용 진행 중 중복 클릭 방어 플래그 */
	bool bActionInProgress = false;

	/* 🛡️ 카드 제련 서브 모달 인스턴스 (수명주기 동기화 및 고아 위젯 방어) */
	UPROPERTY()
	TObjectPtr<class UCNF_CardUpgradeModal> ActiveUpgradeModal;

	/* 🛡️ 성유물 융합 서브 모달 인스턴스 (수명주기 동기화 및 고아 위젯 방어) */
	UPROPERTY()
	TObjectPtr<class UCNF_RelicFusionModal> ActiveFusionModal;
};
