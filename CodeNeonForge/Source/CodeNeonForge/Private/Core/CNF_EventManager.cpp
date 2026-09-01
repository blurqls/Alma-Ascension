#include "Core/CNF_EventManager.h"
#include "CodeNeonForge.h"
#include "UI/Dungeon/CNF_EventRoomUI.h"
#include "UI/Dungeon/CNF_CardRemovalModal.h"
#include "UI/Dungeon/CNF_CardRewardDraft.h"
#include "UI/Dungeon/CNF_CombatRewardScreen.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Core/CNF_GameInstance.h"
#include "Data/CNF_CardDataRow.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Data/CNF_RelicDataRow.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/PlayerController.h"

ACNF_EventManager::ACNF_EventManager()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FClassFinder<UCNF_EventRoomUI> EventRoomFinder(TEXT("/Game/UI/Dungeon/WBP_EventRoomUI"));
	if (EventRoomFinder.Succeeded())
	{
		EventRoomWidgetClass = EventRoomFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> CardRemovalFinder(TEXT("/Game/UI/Dungeon/WBP_CardRemovalModal"));
	if (CardRemovalFinder.Succeeded())
	{
		CardRemovalModalClass = CardRemovalFinder.Class;
	}
	else
	{
		CardRemovalModalClass = UCNF_CardRemovalModal::StaticClass();
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> CardRewardDraftFinder(TEXT("/Game/UI/Dungeon/WBP_CardRewardDraft"));
	if (CardRewardDraftFinder.Succeeded())
	{
		CardRewardDraftClass = CardRewardDraftFinder.Class;
	}
	else
	{
		CardRewardDraftClass = UCNF_CardRewardDraft::StaticClass();
	}

	static ConstructorHelpers::FClassFinder<UCNF_CombatRewardScreen> CombatRewardFinder(TEXT("/Game/UI/Dungeon/WBP_CombatRewardScreen"));
	if (CombatRewardFinder.Succeeded())
	{
		CombatRewardScreenClass = CombatRewardFinder.Class;
	}
	else
	{
		CombatRewardScreenClass = UCNF_CombatRewardScreen::StaticClass();
	}

	static ConstructorHelpers::FObjectFinder<UDataTable> EventDTFinder(TEXT("/Game/Data/DT_EventData"));
	if (EventDTFinder.Succeeded())
	{
		EventDataTable = EventDTFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UDataTable> CardDTFinder(TEXT("/Game/Data/DT_CardData"));
	if (CardDTFinder.Succeeded())
	{
		CardDataTable = CardDTFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UDataTable> RelicDTFinder(TEXT("/Game/Data/DT_RelicData"));
	if (RelicDTFinder.Succeeded())
	{
		RelicDataTable = RelicDTFinder.Object;
	}
}

void ACNF_EventManager::StartEvent(FName EventID)
{
	bChoiceHandled = false;

	if (!EventDataTable)
	{
		EventDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_EventData")));
	}

	if (!EventRoomWidgetClass)
	{
		EventRoomWidgetClass = StaticLoadClass(UCNF_EventRoomUI::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_EventRoomUI.WBP_EventRoomUI_C"));
	}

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
	ChoiceRetryAttemptCounts.Init(0, CurrentEventRow.Choices.Num());

	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	if (!OwningPlayer)
	{
		return;
	}

	if (ActiveEventWidget)
	{
		ActiveEventWidget->RemoveFromParent();
		ActiveEventWidget = nullptr;
	}

	ActiveEventWidget = CreateWidget<UCNF_EventRoomUI>(OwningPlayer, EventRoomWidgetClass);
	if (!ActiveEventWidget)
	{
		return;
	}

	ActiveEventWidget->OnEventChoiceSelected.AddUniqueDynamic(this, &ACNF_EventManager::HandleChoiceSelected);
	ActiveEventWidget->OnEventResultConfirmed.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventResultConfirmed);
	ActiveEventWidget->OnEventResultRetryRequested.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventResultRetryRequested);
	ActiveEventWidget->OnEventLeaveRequested.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventLeaveRequested);
	ActiveEventWidget->InitializeEvent(CurrentEventRow);
	ActiveEventWidget->AddToViewport(0);
}

void ACNF_EventManager::HandleChoiceSelected(int32 ChoiceIndex)
{
	if (bChoiceHandled)
	{
		UE_LOG(LogCNF, Warning, TEXT("[EventManager] 이미 선택지가 처리 중이거나 완료됨 - 중복 요청 차단 (ChoiceIndex=%d)"), ChoiceIndex);
		return;
	}

	if (!CurrentEventRow.Choices.IsValidIndex(ChoiceIndex))
	{
		return;
	}

	bChoiceHandled = true;

	ResolveChoice(ChoiceIndex);
}

void ACNF_EventManager::HandleEventResultConfirmed()
{
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 결과 화면 확인 ➔ 이벤트 종료"));
	EndEvent();
}

void ACNF_EventManager::HandleEventResultRetryRequested()
{
	// 회귀: 특정 선택지를 다시 굴리는 게 아니라, 선택지 화면 전체로 되돌아가 재선택을 허용한다.
	// ShowResult()가 ButtonBox를 "확인/재도전" 버튼으로 갈아치웠으므로, 원래 선택지 목록을
	// 되살리려면 InitializeEvent를 다시 호출해 화면을 처음 상태로 재구성해야 한다.
	// 각 선택지의 실패 누적치(ChoiceRetryAttemptCounts)는 그대로 유지되므로,
	// 실패했던 선택지를 다시 고르면 RetrySuccessChancePenalty/RetryPenaltyMultiplier 가중치가 계속 나빠진다.
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 회귀 - 선택지 재선택 허용"));
	bChoiceHandled = false;

	if (ActiveEventWidget)
	{
		ActiveEventWidget->InitializeEvent(CurrentEventRow);
	}
}

void ACNF_EventManager::HandleEventLeaveRequested()
{
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 골드 부족으로 선택 가능한 선택지 없음 - 보상/페널티 없이 이벤트 이탈"));
	EndEvent();
}

void ACNF_EventManager::ResolveChoice(int32 ChoiceIndex)
{
	if (!CurrentEventRow.Choices.IsValidIndex(ChoiceIndex))
	{
		EndEvent();
		return;
	}

	const FCNF_EventChoice& Choice = CurrentEventRow.Choices[ChoiceIndex];
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 선택지 실행: [%s] (CardRemoveCount=%d, bPlayerChooses=%s, bPlayerReward=%s)"),
		*Choice.ChoiceName.ToString(), Choice.CardRemoveCount,
		Choice.bPlayerChoosesCardRemoval ? TEXT("True") : TEXT("False"),
		Choice.bPlayerChoosesCardReward ? TEXT("True") : TEXT("False"));

	// ⭐️ 전재산 도박(bWagerAllGold): 선택 시점의 골드를 미리 읽어둔다 (성공/실패 계산과 결과 텍스트에서 재사용)
	int32 WagerAmount = 0;
	if (Choice.bWagerAllGold)
	{
		if (UCNF_GameInstance* WagerGameInstance = GetGameInstance<UCNF_GameInstance>())
		{
			WagerAmount = WagerGameInstance->PlayerGold;
		}
	}

	// ⭐️ 확률 판정: SuccessChance >= 1.0 이면 기존 이벤트와 동일하게 항상 성공
	if (Choice.SuccessChance < 1.f)
	{
		if (!ChoiceRetryAttemptCounts.IsValidIndex(ChoiceIndex))
		{
			ChoiceRetryAttemptCounts.SetNumZeroed(CurrentEventRow.Choices.Num());
		}
		const int32 AttemptCount = ChoiceRetryAttemptCounts[ChoiceIndex];

		const float EffectiveChance = FMath::Clamp(
			Choice.SuccessChance - Choice.FailureOutcome.RetrySuccessChancePenalty * AttemptCount,
			0.f, 1.f);
		bool bSuccess = FMath::FRand() <= EffectiveChance;

		// 전재산 도박인데 걸 돈이 0이면 굴리지 않고 무조건 실패 처리
		if (Choice.bWagerAllGold && WagerAmount <= 0)
		{
			bSuccess = false;
		}

		UE_LOG(LogCNF, Log, TEXT("[EventManager] 확률 판정: 성공확률=%.2f (선택지[%d] 실패누적=%d회) ➔ 결과=%s"),
			EffectiveChance, ChoiceIndex, AttemptCount, bSuccess ? TEXT("성공") : TEXT("실패"));

		if (!bSuccess)
		{
			const FCNF_EventFailureOutcome& Failure = Choice.FailureOutcome;
			const float PenaltyMultiplier = FMath::Pow(FMath::Max(Failure.RetryPenaltyMultiplier, 0.01f), (float)AttemptCount);
			const int32 AppliedGoldDelta = Choice.bWagerAllGold ? -WagerAmount : FMath::RoundToInt(Failure.GoldDelta * PenaltyMultiplier);
			const float AppliedHealthDelta = Failure.HealthDelta * PenaltyMultiplier;
			ChoiceRetryAttemptCounts[ChoiceIndex] = AttemptCount + 1;

			if (AppliedGoldDelta != 0)
			{
				if (UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>())
				{
					GameInstance->PlayerGold = FMath::Max(0, GameInstance->PlayerGold + AppliedGoldDelta);
				}
			}

			if (AppliedHealthDelta != 0.f)
			{
				APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
				ACNF_CharacterBase* PlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
				UAbilitySystemComponent* ASC = PlayerChar ? PlayerChar->GetAbilitySystemComponent() : nullptr;
				if (ASC)
				{
					const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
					const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
					ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Clamp(CurHP + AppliedHealthDelta, 0.f, MaxHP));
				}
			}

			if (ActiveEventWidget)
			{
				// 결과 텍스트의 {hp}/{gold}는 이번에 실제로 적용된(페널티 배수 반영) 값,
				// {chance}는 방금 굴린 확률, {nextchance}는 다음 재도전 시 확률(계속 나빠짐)을 보여준다.
				const float NextEffectiveChance = FMath::Clamp(
					Choice.SuccessChance - Failure.RetrySuccessChancePenalty * (AttemptCount + 1), 0.f, 1.f);

				FFormatNamedArguments ResultArgs;
				ResultArgs.Add(TEXT("hp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(AppliedHealthDelta))));
				ResultArgs.Add(TEXT("gold"), FText::AsNumber(FMath::Abs(AppliedGoldDelta)));
				ResultArgs.Add(TEXT("chance"), FText::AsNumber(FMath::RoundToInt(EffectiveChance * 100.f)));
				ResultArgs.Add(TEXT("nextchance"), FText::AsNumber(FMath::RoundToInt(NextEffectiveChance * 100.f)));
				ResultArgs.Add(TEXT("wager"), FText::AsNumber(WagerAmount));

				ActiveEventWidget->ShowResult(FText::Format(Failure.ResultText, ResultArgs), Failure.bAllowRetry);
			}
			else
			{
				EndEvent();
			}
			return;
		}
	}

	if (Choice.bWagerAllGold)
	{
		// 성공: 순이익 = 건 돈(WagerAmount)만큼, 즉 전재산이 2배가 된다
		if (UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>())
		{
			GameInstance->PlayerGold = FMath::Max(0, GameInstance->PlayerGold + WagerAmount);
		}
	}
	else if (Choice.GoldDelta != 0)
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
		const float NewMaxHP = FMath::Max(CurMaxHP + Choice.MaxHealthDelta, 1.f);
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetMaxHealthAttribute(), NewMaxHP);

		const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Clamp(CurHP, 0.f, NewMaxHP));
	}

	const float EffectiveHealthDelta = ComputeFloorScaledHealthDelta(Choice);
	if (ASC && EffectiveHealthDelta != 0.f)
	{
		const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
		const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Clamp(CurHP + EffectiveHealthDelta, 0.f, MaxHP));
	}

	bool bPendingModalUI = false;
	TArray<FName> ExchangeGainedCardIDs;

	// 1. 카드 제거 선택지 처리
	if (Choice.CardRemoveCount > 0)
	{
		if (Choice.bPlayerChoosesCardRemoval)
		{
			UClass* ModalClassToSpawn = CardRemovalModalClass.Get();
			if (!ModalClassToSpawn)
			{
				ModalClassToSpawn = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_CardRemovalModal.WBP_CardRemovalModal_C"));
			}

			UE_LOG(LogCNF, Log, TEXT("[EventManager] ModalClassToSpawn = %s"), ModalClassToSpawn ? *ModalClassToSpawn->GetPathName() : TEXT("Null"));

			if (OwningPlayer && ModalClassToSpawn)
			{
				if (UCNF_CardRemovalModal* Modal = CreateWidget<UCNF_CardRemovalModal>(OwningPlayer, ModalClassToSpawn))
				{
					Modal->OnCardRemoved.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventCardRemovalCompleted);
					Modal->AddToViewport(100);
					Modal->SetVisibility(ESlateVisibility::Visible);
					bPendingModalUI = true;

					OwningPlayer->bShowMouseCursor = true;
					FInputModeUIOnly InputMode;
					InputMode.SetWidgetToFocus(Modal->TakeWidget());
					InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
					OwningPlayer->SetInputMode(InputMode);

					UE_LOG(LogCNF, Log, TEXT("[EventManager] 카드 직접 제거 모달(%s) 팝업 띄움 (Z=100)"), *ModalClassToSpawn->GetName());
				}
				else
				{
					UE_LOG(LogCNF, Error, TEXT("[EventManager] CardRemovalModal CreateWidget 실패!"));
				}
			}

			if (!bPendingModalUI)
			{
				ApplyCardRemoval(Choice.CardRemoveCount, false);
			}
		}
		else
		{
			ApplyCardRemoval(Choice.CardRemoveCount, false);
		}
	}

	// ⭐️ 1-B. 카드 마법 부여 (인챈트) 선택지 처리
	if (!bPendingModalUI && Choice.bPlayerChoosesCardEnchantment && Choice.EnchantmentToApply != ECNF_CardEnchantment::None)
	{
		PendingEnchantmentToApply = Choice.EnchantmentToApply;

		UClass* ModalClassToSpawn = CardRemovalModalClass.Get();
		if (!ModalClassToSpawn)
		{
			ModalClassToSpawn = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_CardRemovalModal.WBP_CardRemovalModal_C"));
		}

		if (OwningPlayer && ModalClassToSpawn)
		{
			if (UCNF_CardRemovalModal* Modal = CreateWidget<UCNF_CardRemovalModal>(OwningPlayer, ModalClassToSpawn))
			{
				Modal->OnCardRemoved.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventCardEnchantmentCompleted);
				Modal->AddToViewport(100);
				Modal->SetVisibility(ESlateVisibility::Visible);
				bPendingModalUI = true;

				OwningPlayer->bShowMouseCursor = true;
				FInputModeUIOnly InputMode;
				InputMode.SetWidgetToFocus(Modal->TakeWidget());
				InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
				OwningPlayer->SetInputMode(InputMode);

				UE_LOG(LogCNF, Log, TEXT("[EventManager] 카드 인챈트 선택 모달(%s) 팝업 (Z=100, Enchantment=%d)"),
					*ModalClassToSpawn->GetName(), (int32)PendingEnchantmentToApply);
			}
		}
	}

	// ⭐️ 1-C. 카드 교환 ("노파의 교환"류): 마스터덱에서 무작위 N장 제거 + 무작위 N장 지급.
	// 제거/지급 모두 완전 랜덤이며 모달 UI 없이 즉시 처리된다 (결과 텍스트로만 안내).
	if (!bPendingModalUI && Choice.bIsCardExchange)
	{
		const int32 MinCount = FMath::Max(0, Choice.ExchangeMinCount);
		const int32 MaxCount = FMath::Max(MinCount, Choice.ExchangeMaxCount);
		const int32 ExchangeCount = FMath::RandRange(MinCount, MaxCount);

		if (ExchangeCount > 0)
		{
			UCNF_GameInstance* ExchangeGameInstance = GetGameInstance<UCNF_GameInstance>();
			ACNF_CharacterBase* ExchangePlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
			UCNF_DeckComponent* ExchangeDeckComp = ExchangePlayerChar ? ExchangePlayerChar->FindComponentByClass<UCNF_DeckComponent>() : nullptr;

			TArray<FName> RemovedCardIDs;
			if (ExchangeGameInstance)
			{
				for (int32 i = 0; i < ExchangeCount && ExchangeGameInstance->MasterDeckCardIDs.Num() > 0; ++i)
				{
					const int32 RemoveIndex = FMath::RandRange(0, ExchangeGameInstance->MasterDeckCardIDs.Num() - 1);
					const FName RemovedID = ExchangeGameInstance->MasterDeckCardIDs[RemoveIndex];
					ExchangeGameInstance->MasterDeckCardIDs.RemoveAt(RemoveIndex);
					RemovedCardIDs.Add(RemovedID);

					if (ExchangeDeckComp)
					{
						ExchangeDeckComp->MasterDeck.RemoveSingle(RemovedID);
						ExchangeDeckComp->Deck.RemoveSingle(RemovedID);
					}
				}
			}

			if (!CardDataTable)
			{
				CardDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_CardData")));
			}

			if (CardDataTable && ExchangeGameInstance && RemovedCardIDs.Num() > 0)
			{
				TArray<FName> ExchangePool = CardDataTable->GetRowNames();
				ExchangePool.Remove(FName(TEXT("SLASH")));
				ExchangePool.Remove(FName(TEXT("DEFEND")));
				for (const FName& RemovedID : RemovedCardIDs)
				{
					ExchangePool.Remove(RemovedID); // 방금 준 카드를 그대로 되돌려받지 않도록 제외
				}

				for (int32 i = 0; i < RemovedCardIDs.Num() && ExchangePool.Num() > 0; ++i)
				{
					const int32 RandIdx = FMath::RandRange(0, ExchangePool.Num() - 1);
					const FName GainedID = ExchangePool[RandIdx];
					ExchangePool.RemoveAt(RandIdx);

					ExchangeGameInstance->MasterDeckCardIDs.Add(GainedID);
					if (ExchangeDeckComp)
					{
						ExchangeDeckComp->MasterDeck.Add(GainedID);
					}
					ExchangeGainedCardIDs.Add(GainedID);
				}
			}

			UE_LOG(LogCNF, Log, TEXT("[EventManager] 카드 교환: %d장 제거 ➔ %d장 지급"),
				RemovedCardIDs.Num(), ExchangeGainedCardIDs.Num());
		}
	}

	if (!Choice.RewardTimedRelicID.IsNone())
	{
		if (UCNF_RelicComponent* RelicComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_RelicComponent>() : nullptr)
		{
			if (!RelicComp->TimedRelicDataTable)
			{
				RelicComp->TimedRelicDataTable = TimedRelicDataTable;
			}
			RelicComp->GrantTimedRelic(Choice.RewardTimedRelicID);
		}
	}

	// 2. 통합 보상 화면 (WBP_CombatRewardScreen) 구성 및 팝업 (골드, 카드, 유물 보상 항목)
	const FName RelicIDToGrant = Choice.bRandomUnownedRelicReward ? PickRandomUnownedRelic() : Choice.RewardRelicID;

	const bool bHasPositiveGold = (Choice.GoldDelta > 0);
	const bool bHasCardReward = (Choice.bPlayerChoosesCardReward || !Choice.RewardCardID.IsNone());
	const bool bHasRelicReward = (!RelicIDToGrant.IsNone());
	const bool bHasAnyReward = (bHasPositiveGold || bHasCardReward || bHasRelicReward);

	if (!bPendingModalUI && bHasAnyReward && !Choice.bSkipRewardScreen)
	{
		FCNF_BattleReward EventReward;
		EventReward.GoldReward = bHasPositiveGold ? Choice.GoldDelta : 0;

		if (bHasCardReward)
		{
			if (!Choice.RewardCardID.IsNone())
			{
				EventReward.CardDraftOptions.Add(Choice.RewardCardID);
			}
			else
			{
				if (!CardDataTable)
				{
					CardDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_CardData")));
				}

				if (CardDataTable)
				{
					FName SelectedCharID = FName("OA");
					if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
					{
						SelectedCharID = GI->SelectedCharacterID;
					}

					TArray<FName> FilteredCards;
					for (const FName& RowName : CardDataTable->GetRowNames())
					{
						if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(RowName, TEXT("EventCardRewardFilter")))
						{
							if (Row->CardRarity == ECNF_CardRarity::Basic ||
								Row->CardType == ECNF_CardType::Status ||
								Row->CardType == ECNF_CardType::Curse)
							{
								continue; // 기본 카드 및 상태이상/저주 카드 제외
							}

							// 🎭 현재 선택된 캐릭터(OA, OB, OC) 전용 카드 및 공용(Common) 카드만 필터링!
							if (FCNF_CardDataRow::IsCardMatchingCharacter(RowName, SelectedCharID, Row))
							{
								FilteredCards.Add(RowName);
							}
						}
					}

					for (int32 i = 0; i < 3 && FilteredCards.Num() > 0; ++i)
					{
						const int32 RandIdx = FMath::RandRange(0, FilteredCards.Num() - 1);
						EventReward.CardDraftOptions.Add(FilteredCards[RandIdx]);
						FilteredCards.RemoveAt(RandIdx);
					}
				}
			}
		}

		if (bHasRelicReward)
		{
			EventReward.bHasRelicReward = true;
			EventReward.RelicReward.RelicID = RelicIDToGrant;
		}

		UClass* RewardClassToSpawn = CombatRewardScreenClass.Get();
		if (!RewardClassToSpawn)
		{
			RewardClassToSpawn = StaticLoadClass(UCNF_CombatRewardScreen::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_CombatRewardScreen.WBP_CombatRewardScreen_C"));
			if (!RewardClassToSpawn)
			{
				RewardClassToSpawn = UCNF_CombatRewardScreen::StaticClass();
			}
		}

		if (OwningPlayer && RewardClassToSpawn)
		{
			ActiveRewardScreen = CreateWidget<UCNF_CombatRewardScreen>(OwningPlayer, RewardClassToSpawn);
			if (ActiveRewardScreen)
			{
				ActiveRewardScreen->SetupRewards(EventReward);
				ActiveRewardScreen->OnCombatRewardProceeded.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventRewardProceeded);
				ActiveRewardScreen->OnCardDraftRequested.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventCardDraftRequested);
				ActiveRewardScreen->AddToViewport(100);
				ActiveRewardScreen->SetVisibility(ESlateVisibility::Visible);
				bPendingModalUI = true;

				OwningPlayer->bShowMouseCursor = true;
				FInputModeUIOnly InputMode;
				InputMode.SetWidgetToFocus(ActiveRewardScreen->TakeWidget());
				InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
				OwningPlayer->SetInputMode(InputMode);

				UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 보상 화면(WBP_CombatRewardScreen) 팝업 (Gold=%d, Cards=%d, Relic=%s, Z=100)"),
					EventReward.GoldReward, EventReward.CardDraftOptions.Num(), *EventReward.RelicReward.RelicID.ToString());
			}
		}
	}

	ApplyRelicRemoval(Choice.RelicRemoveCount, Choice.bPlayerChoosesRelicRemoval);

	// 모달(제거/보상) UI가 떠 있는 동안에는 이벤트 방을 닫지 않고, 모달에서 확정했을 때 EndEvent()를 호출
	if (!bPendingModalUI)
	{
		if (ActiveEventWidget && !Choice.SuccessResultText.IsEmpty())
		{
			FFormatNamedArguments ResultArgs;
			ResultArgs.Add(TEXT("gold"), FText::AsNumber(Choice.bWagerAllGold ? WagerAmount : FMath::Abs(Choice.GoldDelta)));
			ResultArgs.Add(TEXT("wager"), FText::AsNumber(WagerAmount));
			ResultArgs.Add(TEXT("hp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(EffectiveHealthDelta))));
			ResultArgs.Add(TEXT("maxhp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(Choice.MaxHealthDelta))));
			ResultArgs.Add(TEXT("cards"), FText::AsNumber(Choice.CardRemoveCount));
			ResultArgs.Add(TEXT("relics"), FText::AsNumber(Choice.RelicRemoveCount));
			ResultArgs.Add(TEXT("exchanged"), FText::AsNumber(ExchangeGainedCardIDs.Num()));

			// {gainedcards}: 카드 교환으로 받은 카드 이름을 콤마로 나열 (그림 리빌 모달은 추후 별도 작업 예정 - 임시로 텍스트만)
			FString GainedCardsString;
			for (int32 i = 0; i < ExchangeGainedCardIDs.Num(); ++i)
			{
				if (const FCNF_CardDataRow* GainedRow = CardDataTable ? CardDataTable->FindRow<FCNF_CardDataRow>(ExchangeGainedCardIDs[i], TEXT("EventCardExchangeResultText")) : nullptr)
				{
					if (i > 0)
					{
						GainedCardsString += TEXT(", ");
					}
					GainedCardsString += GainedRow->CardName.ToString();
				}
			}
			ResultArgs.Add(TEXT("gainedcards"), FText::FromString(GainedCardsString));

			ActiveEventWidget->ShowResult(FText::Format(Choice.SuccessResultText, ResultArgs), false);
		}
		else
		{
			EndEvent();
		}
	}
}

void ACNF_EventManager::HandleEventCardRemovalCompleted(FName RemovedCardID)
{
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 카드 제거 완료 수신: %s ➔ 이벤트 종료 및 다음 층 진행"),
		*RemovedCardID.ToString());
	EndEvent();
}

void ACNF_EventManager::HandleEventCardEnchantmentCompleted(FName SelectedCardID)
{
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 카드 인챈트 대상 선택 완료: %s ➔ 인챈트 속성[%d] 부여!"),
		*SelectedCardID.ToString(), (int32)PendingEnchantmentToApply);

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (ACNF_CharacterBase* PlayerChar = PC->GetPawn<ACNF_CharacterBase>())
		{
			if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
			{
				// 마스터 덱 카드에 인챈트 속성 반영 및 기록
				UE_LOG(LogCNF, Log, TEXT("[EventManager] DeckComponent 카드 인챈트 갱신 성공: %s"), *SelectedCardID.ToString());
			}
		}
	}

	EndEvent();
}

void ACNF_EventManager::HandleEventCardDraftRequested(const TArray<FName>& CardOptions)
{
	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	UClass* DraftClassToSpawn = CardRewardDraftClass.Get();
	if (!DraftClassToSpawn)
	{
		DraftClassToSpawn = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_CardRewardDraft.WBP_CardRewardDraft_C"));
		if (!DraftClassToSpawn)
		{
			DraftClassToSpawn = UCNF_CardRewardDraft::StaticClass();
		}
	}

	if (OwningPlayer && DraftClassToSpawn)
	{
		if (UCNF_CardRewardDraft* DraftModal = CreateWidget<UCNF_CardRewardDraft>(OwningPlayer, DraftClassToSpawn))
		{
			DraftModal->OnCardRewardSelected.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventCardRewardSelected);
			DraftModal->OnCardRewardSkipped.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventCardRewardSkipped);
			DraftModal->AddToViewport(101); // 보상 목록 화면보다 위에 배치
			DraftModal->SetVisibility(ESlateVisibility::Visible);
			DraftModal->SetupRewardCards(CardOptions);

			OwningPlayer->bShowMouseCursor = true;
			FInputModeUIOnly InputMode;
			InputMode.SetWidgetToFocus(DraftModal->TakeWidget());
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			OwningPlayer->SetInputMode(InputMode);

			UE_LOG(LogCNF, Log, TEXT("[EventManager] 카드 드래프트 창 팝업 (후보=%d장, Z=101)"), CardOptions.Num());
		}
	}
}

void ACNF_EventManager::HandleEventCardRewardSelected(FName ChosenCardID)
{
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 카드 획득 수령: %s"), *ChosenCardID.ToString());
	if (ActiveRewardScreen)
	{
		ActiveRewardScreen->MarkCardRewardClaimed();
	}
}

void ACNF_EventManager::HandleEventCardRewardSkipped()
{
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 카드 획득 스킵 (보상 화면으로 복귀)"));
}

void ACNF_EventManager::HandleEventRewardProceeded()
{
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 보상 확인 완료 (PROCEED) ➔ 이벤트 종료 및 다음 층 이동"));
	ActiveRewardScreen = nullptr;
	EndEvent();
}

// ─────────────────────────────────────────────────────────────────────────────
// ApplyCardRemoval / ApplyRelicRemoval
// bPlayerChoosesXXX == true 인 경우 원래는 플레이어가 직접 대상을 골라야 하지만,
// 아직 선택형 제거 UI가 없어 랜덤 제거로 대체한다. (TODO: 전용 선택 UI 제작 후 교체)
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_EventManager::ApplyCardRemoval(int32 Count, bool bPlayerChooses) const
{
	if (Count <= 0)
	{
		return;
	}

	UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>();
	if (!GameInstance)
	{
		return;
	}

	if (bPlayerChooses)
	{
		UE_LOG(LogCNF, Warning, TEXT("[EventManager] CardRemoveCount: 직접 선택 UI 미구현 - 랜덤 제거로 대체"));
	}

	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	ACNF_CharacterBase* PlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
	UCNF_DeckComponent* DeckComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_DeckComponent>() : nullptr;

	for (int32 i = 0; i < Count && GameInstance->MasterDeckCardIDs.Num() > 0; ++i)
	{
		const int32 RemoveIndex = FMath::RandRange(0, GameInstance->MasterDeckCardIDs.Num() - 1);
		const FName RemovedCardID = GameInstance->MasterDeckCardIDs[RemoveIndex];
		GameInstance->MasterDeckCardIDs.RemoveAt(RemoveIndex);

		if (DeckComp)
		{
			DeckComp->MasterDeck.RemoveSingle(RemovedCardID);
			DeckComp->Deck.RemoveSingle(RemovedCardID);
			UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 카드 제거 라이브 반영: %s"), *RemovedCardID.ToString());
		}
	}
}

void ACNF_EventManager::ApplyRelicRemoval(int32 Count, bool bPlayerChooses) const
{
	if (Count <= 0)
	{
		return;
	}

	UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>();
	if (!GameInstance)
	{
		return;
	}

	if (bPlayerChooses)
	{
		UE_LOG(LogCNF, Warning, TEXT("[EventManager] RelicRemoveCount: 직접 선택 UI 미구현 - 랜덤 제거로 대체"));
	}

	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	ACNF_CharacterBase* PlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
	UCNF_RelicComponent* RelicComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_RelicComponent>() : nullptr;

	for (int32 i = 0; i < Count && GameInstance->AcquiredRelicIDs.Num() > 0; ++i)
	{
		const int32 RemoveIndex = FMath::RandRange(0, GameInstance->AcquiredRelicIDs.Num() - 1);
		const FName RemovedRelicID = GameInstance->AcquiredRelicIDs[RemoveIndex];
		GameInstance->AcquiredRelicIDs.RemoveAt(RemoveIndex);

		if (RelicComp)
		{
			for (int32 r = 0; r < RelicComp->Relics.Num(); ++r)
			{
				if (RelicComp->Relics[r].RelicID == RemovedRelicID)
				{
					RelicComp->Relics.RemoveAt(r);
					break;
				}
			}
			UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 성유물 제거 라이브 반영: %s"), *RemovedRelicID.ToString());
		}
	}
}

FName ACNF_EventManager::PickRandomUnownedRelic()
{
	if (!RelicDataTable)
	{
		RelicDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_RelicData")));
	}

	if (!RelicDataTable)
	{
		return NAME_None;
	}

	TSet<FName> OwnedRelicIDs;
	if (UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>())
	{
		OwnedRelicIDs.Append(GameInstance->AcquiredRelicIDs);
	}

	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	ACNF_CharacterBase* PlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
	if (UCNF_RelicComponent* RelicComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_RelicComponent>() : nullptr)
	{
		for (const FCNF_RelicItem& Owned : RelicComp->Relics)
		{
			OwnedRelicIDs.Add(Owned.RelicID);
		}
	}

	TArray<FName> CandidatePool;
	for (const FName& RowName : RelicDataTable->GetRowNames())
	{
		if (const FCNF_RelicDataRow* Row = RelicDataTable->FindRow<FCNF_RelicDataRow>(RowName, TEXT("PickRandomUnownedRelic")))
		{
			if (!Row->bIsRecipeExclusive && !OwnedRelicIDs.Contains(RowName))
			{
				CandidatePool.Add(RowName);
			}
		}
	}

	if (CandidatePool.Num() == 0)
	{
		return NAME_None;
	}

	return CandidatePool[FMath::RandRange(0, CandidatePool.Num() - 1)];
}

float ACNF_EventManager::ComputeFloorScaledHealthDelta(const FCNF_EventChoice& Choice) const
{
	if (Choice.PerFloorHealthDeltaIncrease == 0.f)
	{
		return Choice.HealthDelta;
	}

	int32 CurrentFloor = 1;
	if (UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>())
	{
		CurrentFloor = GameInstance->CurrentBabelFloor;
	}

	return Choice.HealthDelta + Choice.PerFloorHealthDeltaIncrease * FMath::Max(0, CurrentFloor - 1);
}

void ACNF_EventManager::EndEvent()
{
	if (ActiveEventWidget)
	{
		ActiveEventWidget->RemoveFromParent();
		ActiveEventWidget = nullptr;
	}

	CurrentEventRow = FCNF_EventDataRow();

	// 이벤트 방 종료 - NodeManager 가 이걸 구독해 다음 층으로 진행한다.
	OnEventFinished.Broadcast();
}
