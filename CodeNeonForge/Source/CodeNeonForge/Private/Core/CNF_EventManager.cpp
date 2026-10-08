#include "Core/CNF_EventManager.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "CodeNeonForge.h"
#include "UI/Dungeon/CNF_EventRoomUI.h"
#include "UI/Dungeon/CNF_CardRemovalModal.h"
#include "UI/Dungeon/CNF_CardEnchantmentModal.h"
#include "UI/Dungeon/CNF_CardRewardDraft.h"
#include "UI/Dungeon/CNF_CombatRewardScreen.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_GameMode.h"
#include "Data/CNF_CardDataRow.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Data/CNF_RelicDataRow.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
	// MaxHealthDelta가 있으면 로컬라이즈된 한 줄을 새 줄로 덧붙인다. 기존에 작성된 BaseText 내용은 건드리지 않는다.
	FText AppendMaxHealthDeltaLine(const FText& BaseText, float MaxHealthDelta)
	{
		if (MaxHealthDelta == 0.f)
		{
			return BaseText;
		}

		FFormatNamedArguments Args;
		Args.Add(TEXT("maxhp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(MaxHealthDelta))));

		const FText LineFormat = MaxHealthDelta > 0.f
			? CNFLOC("UI.Event.MaxHealthIncrease", "최대 체력 {maxhp} 증가")
			: CNFLOC("UI.Event.MaxHealthDecrease", "최대 체력 {maxhp} 감소");

		return FText::FromString(BaseText.ToString() + TEXT("\n") + FText::Format(LineFormat, Args).ToString());
	}

	float ApplyMaxHealthDelta(UAbilitySystemComponent* ASC, float MaxHealthDelta)
	{
		const float CurMaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
		const float NewMaxHP = FMath::Max(CurMaxHP + MaxHealthDelta, 1.f);
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetMaxHealthAttribute(), NewMaxHP);

		const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FMath::Clamp(CurHP, 0.f, NewMaxHP));
		return NewMaxHP;
	}
}

ACNF_EventManager::ACNF_EventManager()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FClassFinder<UCNF_EventRoomUI> EventRoomUIFinder(TEXT("/Game/UI/Dungeon/WBP_EventRoomUI"));
	if (EventRoomUIFinder.Succeeded())
	{
		EventRoomWidgetClass = EventRoomUIFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_CardRemovalModal> CardRemovalFinder(TEXT("/Game/UI/Dungeon/WBP_CardRemovalModal"));
	if (CardRemovalFinder.Succeeded())
	{
		CardRemovalModalClass = CardRemovalFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_CardEnchantmentModal> CardEnchantFinder(TEXT("/Game/UI/Dungeon/WBP_CardEnchantmentModal"));
	if (CardEnchantFinder.Succeeded())
	{
		CardEnchantmentModalClass = CardEnchantFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_CardRewardDraft> CardDraftFinder(TEXT("/Game/UI/Dungeon/WBP_CardRewardDraft"));
	if (CardDraftFinder.Succeeded())
	{
		CardRewardDraftClass = CardDraftFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_CombatRewardScreen> CombatRewardFinder(TEXT("/Game/UI/Dungeon/WBP_CombatRewardScreen"));
	if (CombatRewardFinder.Succeeded())
	{
		CombatRewardScreenClass = CombatRewardFinder.Class;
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

	static ConstructorHelpers::FObjectFinder<UDataTable> TimedRelicDTFinder(TEXT("/Game/Data/DT_TimedRelicData"));
	if (TimedRelicDTFinder.Succeeded())
	{
		TimedRelicDataTable = TimedRelicDTFinder.Object;
	}
}

void ACNF_EventManager::StartEvent(FName EventID)
{
	bChoiceHandled = false;
	bEventPlayerDied = false;

	if (!EventDataTable)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			EventDataTable = GI->GetEventDataTable();
		}
	}

	if (!EventDataTable || !EventRoomWidgetClass)
	{
		UE_LOG(LogCNF, Error, TEXT("[EventManager] StartEvent: EventDataTable/EventRoomWidgetClass 미설정 - BP_EventManager Class Defaults 확인 필요"));
		return;
	}

	const FCNF_EventDataRow* Row = EventDataTable->FindRow<FCNF_EventDataRow>(EventID, TEXT("StartEvent"));
	if (!Row)
	{
		return;
	}

	CurrentEventRow = *Row;
	CurrentEventID = EventID;
	ChoiceRetryAttemptCounts.Init(0, CurrentEventRow.Choices.Num());

	// 언어 전환 시 선택지 화면을 즉시 재번역하기 위해 구독한다 (EndEvent 에서 해제).
	if (UCNF_LocSubsystem* LocSub = UCNF_LocSubsystem::Get(this))
	{
		LocSub->OnLanguageChanged.AddUniqueDynamic(this, &ACNF_EventManager::HandleLanguageChanged);
	}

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
	ActiveEventWidget->AddToViewport(ZOrder_EventRoomUI);

	OwningPlayer->bShowMouseCursor = true;
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ActiveEventWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	OwningPlayer->SetInputMode(InputMode);
}

void ACNF_EventManager::HandleLanguageChanged(const FString& NewCulture)
{
	if (!ActiveEventWidget || !EventDataTable || CurrentEventID.IsNone())
	{
		return;
	}

	if (const FCNF_EventDataRow* Row = EventDataTable->FindRow<FCNF_EventDataRow>(CurrentEventID, TEXT("HandleLanguageChanged")))
	{
		CurrentEventRow = *Row;

		
		if (!bChoiceHandled && !ActiveEventWidget->IsShowingResult())
		{
			ActiveEventWidget->InitializeEvent(CurrentEventRow);
		}
	}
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
	EndEvent();
}

void ACNF_EventManager::HandleEventResultRetryRequested()
{
	// 회귀: 선택지 화면 전체로 되돌아가 재선택을 허용한다.
	// ShowResult()가 ButtonBox를 "확인/재도전" 버튼으로 갈아치웠으므로, 원래 선택지 목록을
	// 되살리려면 InitializeEvent를 다시 호출해 화면을 처음 상태로 재구성해야 한다.
	// 각 선택지의 실패 누적치(ChoiceRetryAttemptCounts)는 그대로 유지되므로,
	// 실패했던 선택지를 다시 고르면 RetrySuccessChancePenalty/RetryPenaltyMultiplier 가중치가 계속 나빠진다.
	bChoiceHandled = false;

	if (ActiveEventWidget)
	{
		ActiveEventWidget->InitializeEvent(CurrentEventRow);
	}
}

void ACNF_EventManager::HandleEventLeaveRequested()
{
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

	// ⭐️ 전투 발생 선택지: 바로 전투를 시작한다.
	// bPlayerChoosesCardEnchantment/EnchantmentPool이 같이 지정되어 있으면 "전투 승리 시 인챈트 지급"
	// 의미로 취급 - CurrentEventRow가 StartChoiceBattle에서 초기화되기 전에 미리 캡처해둔다.
	if (!Choice.TriggerBattleID.IsNone())
	{
		if (Choice.bPlayerChoosesCardEnchantment && Choice.EnchantmentPool.Num() > 0)
		{
			PendingBattleEnchantment = ResolveEnchantmentChoice(Choice);
		}
		StartChoiceBattle(Choice.TriggerBattleID);
		return;
	}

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
			const float AppliedMaxHealthDelta = Failure.MaxHealthDelta * PenaltyMultiplier;
			ChoiceRetryAttemptCounts[ChoiceIndex] = AttemptCount + 1;

			if (AppliedGoldDelta != 0)
			{
				if (UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>())
				{
					GameInstance->AddGold(AppliedGoldDelta);
				}
			}

			float FailureNewMaxHealth = 0.f;
			if (AppliedMaxHealthDelta != 0.f)
			{
				APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
				ACNF_CharacterBase* PlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
				if (UAbilitySystemComponent* ASC = PlayerChar ? PlayerChar->GetAbilitySystemComponent() : nullptr)
				{
					FailureNewMaxHealth = ApplyMaxHealthDelta(ASC, AppliedMaxHealthDelta);

					if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
					{
						GI->PlayerCurrentHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
						GI->PlayerMaxHP = FailureNewMaxHealth;
					}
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
					const float NewHP = FMath::Clamp(CurHP + AppliedHealthDelta, 0.f, MaxHP);
					ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewHP);

					if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
					{
						GI->PlayerCurrentHP = NewHP;
						GI->PlayerMaxHP = MaxHP;
					}

					if (NewHP <= 0.f)
					{
						bEventPlayerDied = true;
						UE_LOG(LogCNF, Warning, TEXT("[EventManager] 이벤트 실패 페널티로 플레이어 사망 (HP: %.1f -> 0)"), CurHP);
					}
				}
			}

			if (bEventPlayerDied)
			{
				if (ActiveEventWidget)
				{
					ActiveEventWidget->ShowResult(
						CNFLOC("UI.Event.FatalWound", "치명적인 부상을 입고 쓰러졌습니다...\n원정을 계속할 수 없습니다."),
						false /* bAllowRetry = false */);
				}
				else
				{
					EndEvent();
				}
				return;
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
				ResultArgs.Add(TEXT("maxhp"), FText::AsNumber(FMath::Abs(FMath::RoundToInt(AppliedMaxHealthDelta))));
				ResultArgs.Add(TEXT("newmaxhp"), FText::AsNumber(FMath::RoundToInt(FailureNewMaxHealth)));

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
			GameInstance->AddGold(WagerAmount);
		}
	}
	else if (Choice.GoldDelta != 0)
	{
		if (UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>())
		{
			GameInstance->AddGold(Choice.GoldDelta);
		}
	}

	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	ACNF_CharacterBase* PlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
	UAbilitySystemComponent* ASC = PlayerChar ? PlayerChar->GetAbilitySystemComponent() : nullptr;

	// MaxHealth를 먼저 적용
	if (ASC && Choice.MaxHealthDelta != 0.f)
	{
		ApplyMaxHealthDelta(ASC, Choice.MaxHealthDelta);
	}

	const float EffectiveHealthDelta = ComputeFloorScaledHealthDelta(Choice);
	if (ASC && EffectiveHealthDelta != 0.f)
	{
		const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
		const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
		const float NewHP = FMath::Clamp(CurHP + EffectiveHealthDelta, 0.f, MaxHP);
		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewHP);

		if (NewHP <= 0.f)
		{
			bEventPlayerDied = true;
			UE_LOG(LogCNF, Warning, TEXT("[EventManager] 이벤트 체력 소모로 플레이어 사망 (HP: %.1f -> 0)"), CurHP);
		}
	}

	if (ASC && (Choice.MaxHealthDelta != 0.f || EffectiveHealthDelta != 0.f))
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
		{
			GI->PlayerCurrentHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			GI->PlayerMaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
			UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 체력 변동 후 GI 동기화: HP %.0f / %.0f"), GI->PlayerCurrentHP, GI->PlayerMaxHP);
		}
	}

	if (bEventPlayerDied)
	{
		if (ActiveEventWidget)
		{
			ActiveEventWidget->ShowResult(
				CNFLOC("UI.Event.FatalWound", "치명적인 부상을 입고 쓰러졌습니다...\n원정을 계속할 수 없습니다."),
				false /* bAllowRetry = false */);
		}
		else
		{
			EndEvent();
		}
		return;
	}

	bool bPendingModalUI = false;
	TArray<FName> ExchangeGainedCardIDs;

	// 1. 카드 제거 선택지 처리
	if (Choice.CardRemoveCount > 0)
	{
		if (Choice.bPlayerChoosesCardRemoval)
		{
			TSubclassOf<UCNF_CardRemovalModal> ModalClassToSpawn = CardRemovalModalClass;
			if (!ModalClassToSpawn)
			{
				UE_LOG(LogCNF, Warning, TEXT("[EventManager] CardRemovalModalClass is null! Check BP_EventManager."));
			}

			if (OwningPlayer && ModalClassToSpawn)
			{
				if (UCNF_CardRemovalModal* Modal = CreateWidget<UCNF_CardRemovalModal>(OwningPlayer, ModalClassToSpawn))
				{
					Modal->bAllowCancel = false; // 이벤트방 카드 제거/희생: 취소로 인한 이벤트 동결(소프트락) 방어
					Modal->OnCardRemoved.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventCardRemovalCompleted);
					Modal->AddToViewport(ZOrder_EventModal);
					Modal->SetVisibility(ESlateVisibility::Visible);
					bPendingModalUI = true;

					OwningPlayer->bShowMouseCursor = true;
					FInputModeUIOnly InputMode;
					InputMode.SetWidgetToFocus(Modal->TakeWidget());
					InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
					OwningPlayer->SetInputMode(InputMode);

					UE_LOG(LogCNF, Log, TEXT("[EventManager] 카드 직접 제거 모달(%s) 팝업 띄움 (Z=%d)"), *ModalClassToSpawn->GetName(), ZOrder_EventModal);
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
	if (!bPendingModalUI && Choice.bPlayerChoosesCardEnchantment)
	{
		bPendingModalUI = SpawnCardEnchantmentModal(ResolveEnchantmentChoice(Choice));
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
				if (ExchangeGameInstance)
				{
					CardDataTable = ExchangeGameInstance->GetCardDataTable();
				}
				else if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
				{
					CardDataTable = GI->GetCardDataTable();
				}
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
						ExchangeDeckComp->Deck.Add(GainedID);
					}
					ExchangeGainedCardIDs.Add(GainedID);
				}

				ExchangeGameInstance->SaveSession();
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

	if (bPendingModalUI)
	{
		// 🛡️ 모달 UI(카드 제거/인챈트)가 먼저 팝업되는 경우, 보상 화면이 스킵되므로
		// 선택지에 포함된 유물/고정 카드 보상이 누락되지 않도록 즉시 안전 지급
		if (!RelicIDToGrant.IsNone())
		{
			if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
			{
				GI->AcquiredRelicIDs.Add(RelicIDToGrant);
				if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
				{
					SaveSub->UnlockCodexItem(RelicIDToGrant, FName(TEXT("Relic")));
				}
				GI->SaveSession();
			}
			if (UCNF_RelicComponent* RelicComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_RelicComponent>() : nullptr)
			{
				FCNF_RelicItem NewRelic;
				NewRelic.RelicID = RelicIDToGrant;
				RelicComp->Relics.Add(NewRelic);
				RelicComp->ProcessOnAcquireEffects(NewRelic);
				RelicComp->OnRelicObtained.Broadcast(NewRelic);
				RelicComp->OnRelicsChanged.Broadcast();
			}
			UE_LOG(LogCNF, Log, TEXT("[EventManager] 모달 선행 이벤트 선택지에서 성유물 즉시 지급 완료: %s"), *RelicIDToGrant.ToString());
		}

		if (!Choice.RewardCardID.IsNone())
		{
			if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
			{
				GI->AddCardToDeck(Choice.RewardCardID);
			}
			if (UCNF_DeckComponent* DeckComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_DeckComponent>() : nullptr)
			{
				DeckComp->MasterDeck.Add(Choice.RewardCardID);
				DeckComp->Deck.Add(Choice.RewardCardID);
			}
			UE_LOG(LogCNF, Log, TEXT("[EventManager] 모달 선행 이벤트 선택지에서 고정 보상 카드 즉시 지급 완료: %s"), *Choice.RewardCardID.ToString());
		}
	}
	else if (bHasAnyReward && !Choice.bSkipRewardScreen)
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
				UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>();
				if (!CardDataTable)
				{
					if (GI)
					{
						CardDataTable = GI->GetCardDataTable();
					}
				}

				if (CardDataTable)
				{
					FName SelectedCharID = GI ? GI->SelectedCharacterID : FName("OA");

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

		TSubclassOf<UCNF_CombatRewardScreen> RewardClassToSpawn = CombatRewardScreenClass;
		if (!RewardClassToSpawn)
		{
			UE_LOG(LogCNF, Warning, TEXT("[EventManager] CombatRewardScreenClass is null! Check BP_EventManager."));
		}

		if (OwningPlayer && RewardClassToSpawn)
		{
			ActiveRewardScreen = CreateWidget<UCNF_CombatRewardScreen>(OwningPlayer, RewardClassToSpawn);
			if (ActiveRewardScreen)
			{
				ActiveRewardScreen->SetupRewards(EventReward);
				ActiveRewardScreen->OnCombatRewardProceeded.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventRewardProceeded);
				ActiveRewardScreen->OnCardDraftRequested.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventCardDraftRequested);
				ActiveRewardScreen->AddToViewport(ZOrder_EventModal);
				ActiveRewardScreen->SetVisibility(ESlateVisibility::Visible);
				bPendingModalUI = true;

				OwningPlayer->bShowMouseCursor = true;
				FInputModeUIOnly InputMode;
				InputMode.SetWidgetToFocus(ActiveRewardScreen->TakeWidget());
				InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
				OwningPlayer->SetInputMode(InputMode);

				UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 보상 화면(WBP_CombatRewardScreen) 팝업 (Gold=%d, Cards=%d, Relic=%s, Z=%d)"),
					EventReward.GoldReward, EventReward.CardDraftOptions.Num(), *EventReward.RelicReward.RelicID.ToString(), ZOrder_EventModal);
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
			ResultArgs.Add(TEXT("newmaxhp"), FText::AsNumber(FMath::RoundToInt(ASC ? ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute()) : 0.f)));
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

			const FText FormattedResultText = AppendMaxHealthDeltaLine(FText::Format(Choice.SuccessResultText, ResultArgs),
				Choice.HasRandomMaxHealthOutcome() ? 0.f : Choice.MaxHealthDelta);
			ActiveEventWidget->ShowResult(FormattedResultText, false);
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

ECNF_CardEnchantment ACNF_EventManager::ResolveEnchantmentChoice(const FCNF_EventChoice& Choice)
{
	const int32 PoolNum = Choice.EnchantmentPool.Num();
	if (PoolNum == 0)
	{
		UE_LOG(LogCNF, Warning, TEXT("[EventManager] ResolveEnchantmentChoice: EnchantmentPool이 비어있음 - None 반환"));
		return ECNF_CardEnchantment::None;
	}

	const int32 PickedIndex = FMath::RandRange(0, PoolNum - 1);
	const ECNF_CardEnchantment Picked = Choice.EnchantmentPool[PickedIndex];
	UE_LOG(LogCNF, Log, TEXT("[EventManager] ResolveEnchantmentChoice: PoolNum=%d, PickedIndex=%d, Picked=%d"),
		PoolNum, PickedIndex, (int32)Picked);
	return Picked;
}

bool ACNF_EventManager::SpawnCardEnchantmentModal(ECNF_CardEnchantment EnchantmentToApply)
{
	PendingEnchantmentToApply = EnchantmentToApply;

	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);

	TSubclassOf<UCNF_CardEnchantmentModal> ModalClassToSpawn = CardEnchantmentModalClass;
	if (!ModalClassToSpawn)
	{
		UE_LOG(LogCNF, Warning, TEXT("[EventManager] CardEnchantmentModalClass is null! Check BP_EventManager."));
		return false;
	}

	if (!OwningPlayer)
	{
		return false;
	}

	UCNF_CardEnchantmentModal* Modal = CreateWidget<UCNF_CardEnchantmentModal>(OwningPlayer, ModalClassToSpawn);
	if (!Modal)
	{
		return false;
	}

	if (EnchantmentToApply != ECNF_CardEnchantment::None)
	{
		Modal->SetFixedEnchantment(EnchantmentToApply);
	}
	Modal->OnCardEnchanted.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventCardEnchanted);
	Modal->AddToViewport(ZOrder_EventModal);
	Modal->SetVisibility(ESlateVisibility::Visible);

	OwningPlayer->bShowMouseCursor = true;
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Modal->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	OwningPlayer->SetInputMode(InputMode);

	UE_LOG(LogCNF, Log, TEXT("[EventManager] 카드 마법 부여(인챈트) 모달(%s) 팝업 (Z=%d, Enchantment=%d)"),
		*ModalClassToSpawn->GetName(), ZOrder_EventModal, (int32)EnchantmentToApply);

	return true;
}

void ACNF_EventManager::GrantPendingBattleEnchantment(FSimpleDelegate OnComplete)
{
	if (!HasPendingBattleEnchantment())
	{
		OnComplete.ExecuteIfBound();
		return;
	}

	const ECNF_CardEnchantment EnchantmentToApply = PendingBattleEnchantment;
	PendingBattleEnchantment = ECNF_CardEnchantment::None;

	if (!SpawnCardEnchantmentModal(EnchantmentToApply))
	{
		UE_LOG(LogCNF, Error, TEXT("[EventManager] GrantPendingBattleEnchantment: 모달 스폰 실패 - 인챈트 지급을 건너뛰고 보상 화면으로 진행"));
		OnComplete.ExecuteIfBound();
		return;
	}

	bResolvingPostBattleEnchant = true;
	PendingBattleEnchantCompleteCallback = OnComplete;
}

void ACNF_EventManager::HandleEventCardEnchanted(int32 SelectedDeckIndex, FName SelectedCardID, ECNF_CardEnchantment Enchantment)
{
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 카드 마법 부여(인챈트) 완료 수신: DeckIndex=%d, CardID=%s, Enchantment=%d"),
		SelectedDeckIndex, *SelectedCardID.ToString(), (int32)Enchantment);

	if (SelectedCardID.IsNone() || Enchantment == ECNF_CardEnchantment::None)
	{
		UE_LOG(LogCNF, Log, TEXT("[EventManager] 카드 마법 부여 취소됨 - 인챈트 미적용으로 진행"));
	}
	else
	{
		bool bEnchanted = false;
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (ACNF_CharacterBase* PlayerChar = PC->GetPawn<ACNF_CharacterBase>())
			{
				if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
				{
					if (SelectedDeckIndex != INDEX_NONE && DeckComp->MasterDeck.IsValidIndex(SelectedDeckIndex) &&
						DeckComp->MasterDeck[SelectedDeckIndex] == SelectedCardID)
					{
						DeckComp->EnchantCardInDeck(SelectedDeckIndex, Enchantment);
						bEnchanted = true;
						UE_LOG(LogCNF, Log, TEXT("[EventManager] DeckComponent 지정 인덱스 카드 인챈트 적용 성공: %s (Index=%d, Enchantment=%d)"),
							*SelectedCardID.ToString(), SelectedDeckIndex, (int32)Enchantment);
					}
					else
					{
						const int32 TargetIdx = DeckComp->MasterDeck.IndexOfByKey(SelectedCardID);
						if (TargetIdx != INDEX_NONE)
						{
							DeckComp->EnchantCardInDeck(TargetIdx, Enchantment);
							bEnchanted = true;
							UE_LOG(LogCNF, Log, TEXT("[EventManager] DeckComponent 카드 인챈트 적용 성공: %s (Index=%d, Enchantment=%d)"),
								*SelectedCardID.ToString(), TargetIdx, (int32)Enchantment);
						}
						else
						{
							// 인덱스 직접 매칭 실패 시 파싱 폴백 매칭
							for (int32 i = 0; i < DeckComp->MasterDeck.Num(); ++i)
							{
								FName BaseID;
								bool bUpgraded = false;
								int32 UpLvl = 0;
								ECNF_CardEnchantment DummyEnc = ECNF_CardEnchantment::None;
								FCNF_CardDataRow::ParseCardID(DeckComp->MasterDeck[i], BaseID, bUpgraded, UpLvl, DummyEnc);
								if (BaseID == SelectedCardID || DeckComp->MasterDeck[i] == SelectedCardID)
								{
									DeckComp->EnchantCardInDeck(i, Enchantment);
									bEnchanted = true;
									UE_LOG(LogCNF, Log, TEXT("[EventManager] DeckComponent 카드 인챈트 폴백 적용 성공: %s (Index=%d, Enchantment=%d)"),
										*SelectedCardID.ToString(), i, (int32)Enchantment);
									break;
								}
							}
						}
					}
				}
			}
		}

		// 비전투 맵/이벤트 폰에 DeckComponent가 없거나 DeckComponent 적용 실패 시
		// GameInstance->MasterDeckCardIDs를 직접 갱신하여 인챈트 정보 소실 방지
		if (!bEnchanted)
		{
			if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(UGameplayStatics::GetGameInstance(this)))
			{
				const FName EnchantedCardID = FCNF_CardDataRow::MakeEnchantedCardID(SelectedCardID, Enchantment);
				int32 GIIdx = INDEX_NONE;
				if (SelectedDeckIndex != INDEX_NONE && GI->MasterDeckCardIDs.IsValidIndex(SelectedDeckIndex) &&
					GI->MasterDeckCardIDs[SelectedDeckIndex] == SelectedCardID)
				{
					GIIdx = SelectedDeckIndex;
				}
				else
				{
					GIIdx = GI->MasterDeckCardIDs.IndexOfByKey(SelectedCardID);
				}

				if (GIIdx != INDEX_NONE)
				{
					GI->MasterDeckCardIDs[GIIdx] = EnchantedCardID;
					GI->SaveSession();
					UE_LOG(LogCNF, Log, TEXT("[EventManager] GameInstance 폴백으로 카드 인챈트 직접 적용 성공: %s -> %s (Index=%d)"),
						*SelectedCardID.ToString(), *EnchantedCardID.ToString(), GIIdx);
				}
				else
				{
					for (int32 i = 0; i < GI->MasterDeckCardIDs.Num(); ++i)
					{
						FName BaseID;
						bool bUpgraded = false;
						int32 UpLvl = 0;
						ECNF_CardEnchantment DummyEnc = ECNF_CardEnchantment::None;
						FCNF_CardDataRow::ParseCardID(GI->MasterDeckCardIDs[i], BaseID, bUpgraded, UpLvl, DummyEnc);
						if (BaseID == SelectedCardID || GI->MasterDeckCardIDs[i] == SelectedCardID)
						{
							GI->MasterDeckCardIDs[i] = EnchantedCardID;
							GI->SaveSession();
							UE_LOG(LogCNF, Log, TEXT("[EventManager] GameInstance 폴백 파싱 매칭으로 카드 인챈트 적용 성공: %s -> %s (Index=%d)"),
								*SelectedCardID.ToString(), *EnchantedCardID.ToString(), i);
							break;
						}
					}
				}
			}
		}
	}

	if (bResolvingPostBattleEnchant)
	{
		// 이벤트 전투 승리 후 지급 경로: 이벤트 종료 처리(EndEvent)는 이미 StartChoiceBattle에서 스킵되었고
		// 노드 완료는 전투 보상 화면 쪽에서 이어지므로, 여기서는 보상 화면 표시를 재개할 콜백만 실행한다.
		bResolvingPostBattleEnchant = false;
		PendingBattleEnchantCompleteCallback.ExecuteIfBound();
		PendingBattleEnchantCompleteCallback.Unbind();
		return;
	}

	EndEvent();
}

void ACNF_EventManager::HandleEventCardDraftRequested(const TArray<FName>& CardOptions)
{
	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	TSubclassOf<UCNF_CardRewardDraft> DraftClassToSpawn = CardRewardDraftClass;
	if (!DraftClassToSpawn)
	{
		UE_LOG(LogCNF, Warning, TEXT("[EventManager] CardRewardDraftClass is null! Check BP_EventManager."));
	}

	if (OwningPlayer && DraftClassToSpawn)
	{
		if (UCNF_CardRewardDraft* DraftModal = CreateWidget<UCNF_CardRewardDraft>(OwningPlayer, DraftClassToSpawn))
		{
			DraftModal->OnCardRewardSelected.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventCardRewardSelected);
			DraftModal->OnCardRewardSkipped.AddUniqueDynamic(this, &ACNF_EventManager::HandleEventCardRewardSkipped);
			DraftModal->AddToViewport(ZOrder_EventCardDraft); // 보상 목록 화면보다 위에 배치
			DraftModal->SetVisibility(ESlateVisibility::Visible);
			DraftModal->SetupRewardCards(CardOptions);

			OwningPlayer->bShowMouseCursor = true;
			FInputModeUIOnly InputMode;
			InputMode.SetWidgetToFocus(DraftModal->TakeWidget());
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			OwningPlayer->SetInputMode(InputMode);

			UE_LOG(LogCNF, Log, TEXT("[EventManager] 카드 드래프트 창 팝업 (후보=%d장, Z=%d)"), CardOptions.Num(), ZOrder_EventCardDraft);
		}
	}
}

void ACNF_EventManager::HandleEventCardRewardSelected(FName ChosenCardID)
{
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 카드 획득 수령: %s"), *ChosenCardID.ToString());
	if (ActiveRewardScreen)
	{
		ActiveRewardScreen->MarkCardRewardClaimed(ChosenCardID);
	}

	// 🛡️ 이벤트방은 일반 보상/전투방이 아니므로 Server_ConfirmRoomReward가 스킵됨.
	// 따라서 여기서 플레이어의 GameInstance 마스터 덱 및 DeckComponent에 직접 카드를 지급하여 보상 증발 방지
	if (!ChosenCardID.IsNone())
	{
		if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
		{
			GI->AddCardToDeck(ChosenCardID);
			GI->SaveSession();
		}
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (ACNF_CharacterBase* PlayerChar = PC->GetPawn<ACNF_CharacterBase>())
			{
				if (UCNF_DeckComponent* DeckComp = PlayerChar->FindComponentByClass<UCNF_DeckComponent>())
				{
					DeckComp->AddCardToDeck(ChosenCardID);
				}
			}
		}
	}
}

void ACNF_EventManager::HandleEventCardRewardSkipped()
{
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 카드 획득 스킵 (보상 화면으로 복귀)"));
	if (ActiveRewardScreen)
	{
		ActiveRewardScreen->ReEnableCardRewardButton();
	}
}

void ACNF_EventManager::HandleEventRewardProceeded()
{
	UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 보상 확인 완료 (PROCEED) ➔ 이벤트 종료 및 다음 층 이동"));
	ActiveRewardScreen = nullptr;
	EndEvent();
}

// ─────────────────────────────────────────────────────────────────────────────
// ApplyCardRemoval / ApplyRelicRemoval
// bPlayerChooses == true 인 경우 전용 모달(CardRemovalModal)을 통해 플레이어가 제거할 카드를 직접 선택하고,
// false 인 경우 소지 덱에서 무작위로 카드를 제거한다.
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
		APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
		TSubclassOf<UCNF_CardRemovalModal> ModalClassToSpawn = CardRemovalModalClass;
		if (!ModalClassToSpawn)
		{
			UE_LOG(LogCNF, Warning, TEXT("[EventManager] CardRemovalModalClass is null! Check BP_EventManager."));
		}

		if (OwningPlayer && ModalClassToSpawn)
		{
			if (UCNF_CardRemovalModal* Modal = CreateWidget<UCNF_CardRemovalModal>(OwningPlayer, ModalClassToSpawn))
			{
				Modal->bAllowCancel = false; // 이벤트방 강제 카드 제거/희생: 취소 불가
				Modal->OnCardRemoved.AddUniqueDynamic(const_cast<ACNF_EventManager*>(this), &ACNF_EventManager::HandleEventCardRemovalCompleted);
				Modal->AddToViewport(ZOrder_EventModal);
				Modal->SetVisibility(ESlateVisibility::Visible);

				OwningPlayer->bShowMouseCursor = true;
				FInputModeUIOnly InputMode;
				InputMode.SetWidgetToFocus(Modal->TakeWidget());
				InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
				OwningPlayer->SetInputMode(InputMode);

				UE_LOG(LogCNF, Log, TEXT("[EventManager] 카드 직접 선택 제거 모달(%s) 팝업 띄움 (Z=%d)"), *ModalClassToSpawn->GetName(), ZOrder_EventModal);
				return;
			}
		}

		UE_LOG(LogCNF, Warning, TEXT("[EventManager] CardRemoveCount: 모달 생성 실패로 랜덤 제거 폴백 실행"));
	}

	APlayerController* OwningPlayer = UGameplayStatics::GetPlayerController(this, 0);
	ACNF_CharacterBase* PlayerChar = OwningPlayer ? OwningPlayer->GetPawn<ACNF_CharacterBase>() : nullptr;
	UCNF_DeckComponent* DeckComp = PlayerChar ? PlayerChar->FindComponentByClass<UCNF_DeckComponent>() : nullptr;

	for (int32 i = 0; i < Count && GameInstance->MasterDeckCardIDs.Num() > 0; ++i)
	{
		const int32 RemoveIndex = FMath::RandRange(0, GameInstance->MasterDeckCardIDs.Num() - 1);
		const FName RemovedCardID = GameInstance->MasterDeckCardIDs[RemoveIndex];

		if (DeckComp)
		{
			// 🛡️ ID 기반 매칭으로 순서/인덱스 불일치로 인한 오삭제 및 OOB 완벽 방어
			const bool bRemoved = DeckComp->RemoveCardFromDeckByID(RemovedCardID);
			if (!bRemoved)
			{
				GameInstance->MasterDeckCardIDs.RemoveAt(RemoveIndex);
			}
			UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 카드 제거 라이브 반영 (DeckComp By ID): %s (성공 여부: %d)"),
				*RemovedCardID.ToString(), bRemoved);
		}
		else
		{
			GameInstance->MasterDeckCardIDs.RemoveAt(RemoveIndex);
			UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 카드 제거 라이브 반영 (Fallback): %s"), *RemovedCardID.ToString());
		}
	}
	GameInstance->SaveSession();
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

	bool bAnyRemoved = false;
	for (int32 i = 0; i < Count && GameInstance->AcquiredRelicIDs.Num() > 0; ++i)
	{
		const int32 RemoveIndex = FMath::RandRange(0, GameInstance->AcquiredRelicIDs.Num() - 1);
		const FName RemovedRelicID = GameInstance->AcquiredRelicIDs[RemoveIndex];
		GameInstance->AcquiredRelicIDs.RemoveAt(RemoveIndex);

		GameInstance->ActiveTimedRelics.RemoveAll([RemovedRelicID](const FCNF_TimedRelicState& State) {
			return State.RelicID == RemovedRelicID;
		});

		if (RelicComp)
		{
			for (int32 r = 0; r < RelicComp->Relics.Num(); ++r)
			{
				if (RelicComp->Relics[r].RelicID == RemovedRelicID)
				{
					RelicComp->Relics.RemoveAt(r);
					bAnyRemoved = true;
					break;
				}
			}
			UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 성유물 제거 라이브 반영: %s"), *RemovedRelicID.ToString());
		}
	}

	if (bAnyRemoved && RelicComp)
	{
		RelicComp->OnRelicsChanged.Broadcast();
	}
	GameInstance->SaveSession();
}

FName ACNF_EventManager::PickRandomUnownedRelic()
{
	if (!RelicDataTable)
	{
		if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
		{
			RelicDataTable = GI->GetRelicDataTable();
		}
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
	int32 CurrentFloor = 1;
	if (UCNF_GameInstance* GameInstance = GetGameInstance<UCNF_GameInstance>())
	{
		CurrentFloor = GameInstance->CurrentBabelFloor;
	}

	return Choice.GetFloorScaledHealthDelta(CurrentFloor);
}

void ACNF_EventManager::EndEvent()
{
	// 이벤트 종료 시 언어 전환 구독 해제 (열려있지 않은 이벤트를 갱신하려 시도하지 않도록)
	if (UCNF_LocSubsystem* LocSub = UCNF_LocSubsystem::Get(this))
	{
		LocSub->OnLanguageChanged.RemoveDynamic(this, &ACNF_EventManager::HandleLanguageChanged);
	}

	if (ActiveEventWidget)
	{
		ActiveEventWidget->RemoveFromParent();
		ActiveEventWidget = nullptr;
	}

	// ⭐️ 이벤트 룸 종료 시 잔여 모달 정리 및 마우스 커서/InputMode 안전 복원 (Input Trap 방어)
	UCNF_PopupBaseUI::RestoreAppropriateInputMode(GetWorld());

	CurrentEventRow = FCNF_EventDataRow();

	if (bEventPlayerDied)
	{
		UE_LOG(LogCNF, Log, TEXT("[EventManager] 이벤트 중 플레이어 사망 확인 ➔ GameMode 패배 처리 루틴 호출"));
		if (ACNF_GameMode* GameMode = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(this)))
		{
			GameMode->HandlePlayerDefeat();
		}
		return;
	}

	if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
	{
		GI->SaveSession();
	}

	// 이벤트 방 종료 - NodeManager 가 이걸 구독해 다음 층으로 진행한다.
	OnEventFinished.Broadcast();
}

// ─────────────────────────────────────────────────────────────────────────────
// StartChoiceBattle
// EndEvent와 달리 OnEventFinished를 브로드캐스트하지 않는다 - 이 노드의 완료 통보는
// GameMode::HandleBattleFinished(승리) → NodeManager::PresentRoomReward → ConfirmRoomReward →
// NotifyNodeResolved 경로로 대신 이어지므로, 여기서 두 번 완료 처리를 하면 안 된다.
// ─────────────────────────────────────────────────────────────────────────────
void ACNF_EventManager::StartChoiceBattle(FName BattleID)
{
	// 🌐 이벤트 방 종료 전 언어 전환 델리게이트 안전 해제 (전투 중 이벤트 위젯 재생성 방지)
	if (UCNF_LocSubsystem* LocSub = UCNF_LocSubsystem::Get(this))
	{
		LocSub->OnLanguageChanged.RemoveDynamic(this, &ACNF_EventManager::HandleLanguageChanged);
	}

	if (ActiveEventWidget)
	{
		ActiveEventWidget->RemoveFromParent();
		ActiveEventWidget = nullptr;
	}

	// 🛡️ 이벤트 선택지로 전투 진입 시 UIOnly 입력 모드를 안전하게 해제하고 인게임 모드로 복원 (조작 불가 방어)
	UCNF_PopupBaseUI::RestoreAppropriateInputMode(GetWorld());

	CurrentEventRow = FCNF_EventDataRow();

	if (UCNF_GameInstance* GI = GetGameInstance<UCNF_GameInstance>())
	{
		GI->SaveSession();
	}

	if (ACNF_GameMode* GameMode = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GameMode->StartSpecificBattleEncounter(BattleID);
	}
	else
	{
		UE_LOG(LogCNF, Error, TEXT("[EventManager] StartChoiceBattle: GameMode 캐스트 실패 (BattleID=%s) - 이벤트 정상 종료 폴백 수행"), *BattleID.ToString());
		EndEvent();
	}
}
