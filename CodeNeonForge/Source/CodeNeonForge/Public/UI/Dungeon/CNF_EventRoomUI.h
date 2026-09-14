// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/CNF_EventDataRow.h"
#include "CNF_EventRoomUI.generated.h"

class UImage;
class UTextBlock;
class UVerticalBox;
class UCNF_EventChoiceButton;
class UCNF_DungeonStatusBar;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEventChoiceSelected, int32, ChoiceIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEventResultConfirmed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEventResultRetryRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEventLeaveRequested);

UCLASS()
class CODENEONFORGE_API UCNF_EventRoomUI : public UUserWidget
{
	GENERATED_BODY()

public:
	UCNF_EventRoomUI(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintCallable, Category = "Event")
	void InitializeEvent(const FCNF_EventDataRow& EventRow);

	/* 확률 판정 결과(성공/실패) 텍스트를 보여준다. 새 위젯 없이 기존 EventDescriptionTextBlock에
	 * 결과 텍스트를 띄우고, ButtonBox를 "확인"(+ bCanRetry면 "재도전") 선택지 버튼으로 재구성한다. */
	UFUNCTION(BlueprintCallable, Category = "Event")
	void ShowResult(const FText& ResultText, bool bCanRetry);

	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnEventChoiceSelected OnEventChoiceSelected;

	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnEventResultConfirmed OnEventResultConfirmed;

	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnEventResultRetryRequested OnEventResultRetryRequested;

	/* 골드가 부족해 선택 가능한 선택지가 하나도 없을 때만 추가되는 "떠나기" 버튼 클릭 시 브로드캐스트 */
	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnEventLeaveRequested OnEventLeaveRequested;

protected:
	UPROPERTY(meta = (BindWidget))
	UImage* EventBackgroundImage;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* EventNameTextBlock;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* EventDescriptionTextBlock;

	// 없으면 InitializeEvent 가 조기 리턴해 선택지 버튼이 하나도 안 뜨고,
	// 이벤트를 선택할 방법이 없어 진행이 영원히 멈추므로 필수 바인딩으로 지정.
	UPROPERTY(meta = (BindWidget))
	UVerticalBox* ButtonBox;

	UPROPERTY(EditDefaultsOnly, Category = "Event")
	TSubclassOf<UCNF_EventChoiceButton> ChoiceButtonClass;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UCNF_DungeonStatusBar> WBP_DungeonStatusBar;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Event")
	TSubclassOf<UCNF_DungeonStatusBar> DungeonStatusBarClass;

private:
	UFUNCTION()
	void HandleChoiceButtonClicked(int32 ChoiceIndex);
};
