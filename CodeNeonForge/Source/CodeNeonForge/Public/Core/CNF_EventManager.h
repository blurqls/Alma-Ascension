// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Data/CNF_EventDataRow.h"
#include "CNF_EventManager.generated.h"

class UDataTable;
class UCNF_EventRoomUI;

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

	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FCNF_EventDataRow CurrentEventRow;

	UPROPERTY(BlueprintReadOnly, Category = "Event")
	TObjectPtr<UCNF_EventRoomUI> ActiveEventWidget;

	UFUNCTION(BlueprintCallable, Category = "Event")
	void StartEvent(FName EventID);

	UFUNCTION(BlueprintCallable, Category = "Event")
	void EndEvent();

private:
	UFUNCTION()
	void HandleChoiceSelected(int32 ChoiceIndex);
};
