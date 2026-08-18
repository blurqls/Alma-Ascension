// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/CNF_NodeTypes.h"
#include "CNF_NodeSelectUI.generated.h"

class UVerticalBox;
class UCNF_EventChoiceButton;

/**
 * 던전 2~9층 진입 시 나오는 3택(Combat/Reward/Event) 선택 UI.
 * ACNF_NodeManager::OnNodeOptionsReady 에 HandleNodeOptionsReady 를 바인딩해서 사용한다.
 * 빈 배열이 들어오면(선택 확정 이후) 자동으로 숨겨진다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_NodeSelectUI : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Node")
	void HandleNodeOptionsReady(TArray<FCNF_NodeOption> Options);

protected:
	// 없으면 HandleNodeOptionsReady 가 조기 리턴해 선택지 버튼이 하나도 안 뜨고,
	// 플레이어가 2~9층에서 영원히 멈추게 되므로 필수 바인딩으로 지정.
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> ButtonBox;

	/* 버튼 위젯 클래스. UCNF_EventChoiceButton(또는 그 자식 WBP)을 지정. */
	UPROPERTY(EditDefaultsOnly, Category = "Node")
	TSubclassOf<UCNF_EventChoiceButton> ChoiceButtonClass;

	UPROPERTY(EditDefaultsOnly, Category = "Node|Label")
	FText CombatLabel = FText::FromString(TEXT("전투"));

	UPROPERTY(EditDefaultsOnly, Category = "Node|Label")
	FText EventLabel = FText::FromString(TEXT("이벤트"));

	UPROPERTY(EditDefaultsOnly, Category = "Node|Label")
	FText ShopLabel = FText::FromString(TEXT("상점"));

	UPROPERTY(EditDefaultsOnly, Category = "Node|Label")
	FText CampfireLabel = FText::FromString(TEXT("모닥불 (휴식터)"));

	UPROPERTY(EditDefaultsOnly, Category = "Node|Label")
	FText RewardLabel = FText::FromString(TEXT("보상"));

private:
	UFUNCTION()
	void HandleButtonPicked(int32 ChoiceIndex);

	FText GetLabelForNodeType(ECNF_NodeType NodeType) const;
};
