// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_EventManager.h"
#include "UI/Dungeon/CNF_EventRoomUI.h"
#include "Engine/DataTable.h"
#include "Kismet/GameplayStatics.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/PlayerController.h"

ACNF_EventManager::ACNF_EventManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ACNF_EventManager::StartEvent(FName EventID)
{
	if (!EventDataTable || !EventRoomWidgetClass)
	{
		return;
	}

	const FCNF_EventDataRow* Row = EventDataTable->FindRow<FCNF_EventDataRow>(EventID, TEXT("StartEvent"));
	if (!Row)
	{
		return;
	}

	CurrentEventRow = *Row;

	// TODO:: Widget 적용을 위한 임시 코드 -> 올바른 PlayerController로 교체하기
	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	if (!OwningPlayer)
	{
		return;
	}

	ActiveEventWidget = CreateWidget<UCNF_EventRoomUI>(OwningPlayer, EventRoomWidgetClass);
	if (!ActiveEventWidget)
	{
		return;
	}

	ActiveEventWidget->OnEventChoiceSelected.AddDynamic(this, &ACNF_EventManager::HandleChoiceSelected);
	ActiveEventWidget->InitializeEvent(CurrentEventRow);
	ActiveEventWidget->AddToViewport(0);
}

void ACNF_EventManager::HandleChoiceSelected(int32 ChoiceIndex)
{
	if (!CurrentEventRow.Choices.IsValidIndex(ChoiceIndex))
	{
		return;
	}

	const FCNF_EventChoice& Choice = CurrentEventRow.Choices[ChoiceIndex];

	if (Choice.GoldDelta != 0)
	{
		if (UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>())
		{
			GameInstance->PlayerGold = FMath::Max(0, GameInstance->PlayerGold + Choice.GoldDelta);
		}
	}

	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	ACNF_CharacterBase* PlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
	UAbilitySystemComponent* ASC = PlayerChar ? PlayerChar->GetAbilitySystemComponent() : nullptr;

	// MaxHealth를 먼저 적용
	if (ASC && Choice.MaxHealthDelta != 0.f)
	{
		const float CurMaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetMaxHealthAttribute(), FMath::Max(CurMaxHP + Choice.MaxHealthDelta, 1.f));
	}

	if (ASC && Choice.HealthDelta != 0.f)
	{
		const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
		const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Clamp(CurHP + Choice.HealthDelta, 0.f, MaxHP));
	}

	if (!Choice.RewardCardID.IsNone())
	{
		// TODO:: 카드를 획득합니다.
	}

	if (Choice.CardRemoveCount > 0)
	{
		// TODO:: 카드를 제거합니다 (bPlayerChoosesCardRemoval에 따라 직접 선택/랜덤 제거).
	}

	if (!Choice.RewardRelicID.IsNone())
	{
		// TODO:: 유물을 획득합니다.
	}

	if (Choice.RelicRemoveCount > 0)
	{
		// TODO:: 유물을 제거합니다 (bPlayerChoosesRelicRemoval에 따라 직접 선택/랜덤 제거).
	}

	// TODO:: 결과화면이 있는 경우 결과화면 UI처리
	EndEvent();
}

void ACNF_EventManager::EndEvent()
{
	if (ActiveEventWidget)
	{
		ActiveEventWidget->RemoveFromParent();
		ActiveEventWidget = nullptr;
	}

	CurrentEventRow = FCNF_EventDataRow();
}
