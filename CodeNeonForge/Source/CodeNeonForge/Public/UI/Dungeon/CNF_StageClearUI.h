// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_StageClearUI.generated.h"

class UVerticalBox;
class UCNF_EventChoiceButton;

/**
 * 스테이지(10층) 클리어 후 "다음 스테이지 진행 / 진행 저장 후 Hall 복귀" 2택 UI.
 * ACNF_NodeManager::OnStageCleared 에 HandleStageCleared 를 바인딩해서 사용한다.
 * 전체 던전 클리어(bIsFinalStage=true)는 선택지 없이 자동으로 Hall 로 이동하므로 UI를 띄우지 않는다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_StageClearUI : public UCNF_WidgetBase, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Node")
	void HandleStageCleared(int32 ClearedStageIndex, bool bIsFinalStage);

	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

protected:
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> ButtonBox;

	/* 버튼 위젯 클래스. UCNF_EventChoiceButton(또는 그 자식 WBP)을 지정. */
	UPROPERTY(EditDefaultsOnly, Category = "Node")
	TSubclassOf<UCNF_EventChoiceButton> ChoiceButtonClass;

	UPROPERTY(EditDefaultsOnly, Category = "Node|Label")
	FText NextStageLabel = CNFLOC("UI.StageClear.NextStage", "다음 스테이지로 진행");

	UPROPERTY(EditDefaultsOnly, Category = "Node|Label")
	FText ReturnToHallLabel = CNFLOC("UI.StageClear.ReturnHall", "진행 저장 후 Hall로 복귀");

private:
	UFUNCTION()
	void HandleButtonPicked(int32 ChoiceIndex);

	void AddChoiceButton(int32 Index, const FText& Label);
};
