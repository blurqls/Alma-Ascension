// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Data/CNF_EventDataRow.h"
#include "CNF_EventManager.generated.h"

class UDataTable;
class UCNF_EventRoomUI;

/* 이벤트 선택 처리(보상/패널티 적용)까지 끝나고 방이 닫혔을 때. NodeManager 가 다음 층 진행을 위해 구독. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEventFinished);

/**
 * 미스테리 이벤트룸 진행 담당. EventDataTable에서 row를 읽어 EventRoomUI를 띄우고
 * 선택 결과를 받아 적용한다.
 */
UCLASS(Blueprintable)
class CODENEONFORGE_API ACNF_EventManager : public AInfo
{
	GENERATED_BODY()

public:
	ACNF_EventManager();

	UPROPERTY(EditDefaultsOnly, Category = "Event")
	TObjectPtr<UDataTable> EventDataTable;

	UPROPERTY(EditDefaultsOnly, Category = "Event")
	TSubclassOf<UCNF_EventRoomUI> EventRoomWidgetClass;

	/* 카드 직접 제거 모달 위젯 클래스 (WBP_CardRemovalModal) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|UI")
	TSubclassOf<UUserWidget> CardRemovalModalClass;

	/* 카드 획득 드래프트 모달 위젯 클래스 (WBP_CardRewardDraft) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|UI")
	TSubclassOf<UUserWidget> CardRewardDraftClass;

	/* 통합 보상 화면 위젯 클래스 (WBP_CombatRewardScreen) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|UI")
	TSubclassOf<class UCNF_CombatRewardScreen> CombatRewardScreenClass;

	/* 카드 데이터테이블 에셋 (DT_CardData) */
	UPROPERTY(EditDefaultsOnly, Category = "Event|Data")
	TObjectPtr<UDataTable> CardDataTable;

	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FCNF_EventDataRow CurrentEventRow;

	UPROPERTY(BlueprintReadOnly, Category = "Event")
	TObjectPtr<UCNF_EventRoomUI> ActiveEventWidget;

	UPROPERTY()
	TObjectPtr<class UCNF_CombatRewardScreen> ActiveRewardScreen;

	UPROPERTY(BlueprintAssignable, Category = "Event|Delegates")
	FOnEventFinished OnEventFinished;

	UFUNCTION(BlueprintCallable, Category = "Event")
	void StartEvent(FName EventID);

	UFUNCTION(BlueprintCallable, Category = "Event")
	void EndEvent();

private:
	bool bChoiceHandled = false;

	UPROPERTY(BlueprintReadOnly, Category = "Event", meta = (AllowPrivateAccess = "true"))
	ECNF_CardEnchantment PendingEnchantmentToApply = ECNF_CardEnchantment::None;

	UFUNCTION()
	void HandleEventCardEnchantmentCompleted(FName SelectedCardID);

	UFUNCTION()
	void HandleChoiceSelected(int32 ChoiceIndex);

	UFUNCTION()
	void HandleEventCardRemovalCompleted(FName RemovedCardID);

	UFUNCTION()
	void HandleEventCardRewardSelected(FName ChosenCardID);

	UFUNCTION()
	void HandleEventCardRewardSkipped();

	UFUNCTION()
	void HandleEventCardDraftRequested(const TArray<FName>& CardOptions);

	UFUNCTION()
	void HandleEventRewardProceeded();

	/* CardRemoveCount/RelicRemoveCount 적용 */
	void ApplyCardRemoval(int32 Count, bool bPlayerChooses) const;
	void ApplyRelicRemoval(int32 Count, bool bPlayerChooses) const;
};
