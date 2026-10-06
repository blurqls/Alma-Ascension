#include "Component/CNF_DeckComponent.h"
#include "Data/CNF_CardDataRow.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_BattleManager.h"
#include "Character/CNF_CharacterBase.h"
#include "Kismet/GameplayStatics.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Math/UnrealMathUtility.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Animation/AnimMontage.h"
#include "Sound/SoundBase.h"
#include "NiagaraSystem.h"
#include "Tags/CNFGameplayTags.h"
#include "UObject/ConstructorHelpers.h"
#include "Algo/Reverse.h"
#include "CodeNeonForge.h"

UCNF_DeckComponent::UCNF_DeckComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UDataTable> CardDTFinder(TEXT("/Game/Data/DT_CardData"));
	if (CardDTFinder.Succeeded())
	{
		CardDataTable = CardDTFinder.Object;
	}
}

void UCNF_DeckComponent::BeginPlay()
{
	Super::BeginPlay();
	InitDeck();
}

void UCNF_DeckComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearPreloadedAssets();
	Super::EndPlay(EndPlayReason);
}

void UCNF_DeckComponent::InitDeck()
{
	// 플레이어 캐릭터인 경우 항상 GameInstance의 최신 MasterDeckCardIDs와 동기화
	if (AActor* OwnerActor = GetOwner())
	{
		UCNF_GameInstance* CNFGI = Cast<UCNF_GameInstance>(OwnerActor->GetGameInstance());
		if (CNFGI)
		{
			if (CNFGI->MasterDeckCardIDs.Num() > 0)
			{
				MasterDeck = CNFGI->MasterDeckCardIDs;
			}
		}

		// 마스터 덱에 포함된 모든 카드의 GameplayAbility가 ASC에 등록되어 있는지 검증 및 누락분 등록
		if (ACNF_CharacterBase* Char = Cast<ACNF_CharacterBase>(OwnerActor))
		{
			if (UAbilitySystemComponent* ASC = Char->GetAbilitySystemComponent())
			{
				if (!CardDataTable)
				{
					if (CNFGI)
					{
						CardDataTable = CNFGI->GetCardDataTable();
					}
					else if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
					{
						CardDataTable = GI->GetCardDataTable();
					}
				}

				if (CardDataTable)
				{
					TSet<FName> UniqueCardIDs(MasterDeck);
					for (const FName& CardID : UniqueCardIDs)
					{
						FName BaseCardID;
						bool bIsUpgraded = false;
						FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded);

						if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("InitDeckAbilities")))
						{
							if (Row->AbilityClass)
							{
								bool bHasAbility = false;
								for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
								{
									if (Spec.Ability && Spec.Ability->GetClass() == Row->AbilityClass)
									{
										bHasAbility = true;
										break;
									}
								}

								if (!bHasAbility && Char->HasAuthority())
								{
									FGameplayAbilitySpec AbilitySpec(Row->AbilityClass, 1, -1, Char);
									ASC->GiveAbility(AbilitySpec);
									UE_LOG(LogCNF, Log, TEXT("[DeckComponent] InitDeck: 새 카드 어빌리티 자동 등록: %s"), *CardID.ToString());
								}
							}
						}
					}
				}
			}
		}
	}

	// 마스터 덱에서 혹시 모를 빈(None) ID 사전 필터링
	MasterDeck.RemoveAll([](const FName& Id) { return Id.IsNone(); });

	if (MasterDeck.IsEmpty())
	{
		Deck.Empty();
		DiscardPile.Empty();
		ExhaustPile.Empty();
		Hand.Empty();
		UE_LOG(LogCNF, Verbose, TEXT("[DeckComponent] InitDeck 스킵: MasterDeck이 비어있음 (%s)"),
			GetOwner() ? *GetOwner()->GetName() : TEXT("Owner없음"));
		return;
	}

	// 전투 진입 시 마스터 덱의 모든 VFX, SFX, 애니메이션, 텍스처를 사전 메모리 로드하여 런타임 끊김(Hitch) 원천 차단
	PreloadDeckAssets();

	Deck = MasterDeck;
	DiscardPile.Empty();
	ExhaustPile.Empty();
	Hand.Empty();

	// 피셔-예이트 셔플
	for (int32 i = Deck.Num() - 1; i > 0; --i)
	{
		const int32 j = FMath::RandRange(0, i);
		Deck.Swap(i, j);
	}

	// ⚡ 전지(Omniscience/Innate) 카드는 1턴 손패 드로우 시 무조건 상단 드로우 되도록 배치 (Pop() 순서 고려)
	TArray<FName> InnateCards;
	TArray<FName> NormalCards;
	for (const FName& CardID : Deck)
	{
		if (FCNF_CardDataRow::ParseEnchantmentFromCardID(CardID) == ECNF_CardEnchantment::Omniscience)
		{
			InnateCards.Add(CardID);
		}
		else
		{
			NormalCards.Add(CardID);
		}
	}
	Deck = NormalCards;
	Deck.Append(InnateCards);

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] InitDeck 완료 (%s): 총 %d장 (고유 카드 어빌리티 검증 완료, 사전 캐싱 에셋 %d개)"),
		GetOwner() ? *GetOwner()->GetName() : TEXT("Owner없음"), Deck.Num(), PreloadedCardAssets.Num());
}

void UCNF_DeckComponent::PreloadDeckAssets()
{
	if (!CardDataTable)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			CardDataTable = GI->GetCardDataTable();
		}
	}

	if (!CardDataTable)
	{
		return;
	}

	PreloadedCardAssets.Empty();
	TSet<FName> UniqueCardIDs(MasterDeck);

	for (const FName& CardID : UniqueCardIDs)
	{
		if (CardID.IsNone())
		{
			continue;
		}

		FName BaseCardID;
		bool bIsUpgraded = false;
		FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded);

		static const FString ContextStr(TEXT("DeckAssetPreload"));
		if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, ContextStr))
		{
			// 1. 나이아가라 VFX 사전 로드 (첫 시전 시 셰이더/파이프라인 컴파일 끊김의 주원인)
			if (!Row->CardVFX.IsNull())
			{
				if (UObject* LoadedVFX = Row->CardVFX.LoadSynchronous())
				{
					PreloadedCardAssets.Add(LoadedVFX);
				}
			}

			// 2. 시전 SFX 사운드 사전 로드
			if (!Row->CardSFX.IsNull())
			{
				if (UObject* LoadedSFX = Row->CardSFX.LoadSynchronous())
				{
					PreloadedCardAssets.Add(LoadedSFX);
				}
			}

			// 3. 시전 몽타주 애니메이션 사전 로드
			if (!Row->CastAnimation.IsNull())
			{
				if (UObject* LoadedMontage = Row->CastAnimation.LoadSynchronous())
				{
					PreloadedCardAssets.Add(LoadedMontage);
				}
			}

			// 4. 카드 아이콘 텍스처 사전 로드
			if (!Row->CardIcon.IsNull())
			{
				if (UObject* LoadedIcon = Row->CardIcon.LoadSynchronous())
				{
					PreloadedCardAssets.Add(LoadedIcon);
				}
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 덱 카드 %d종의 이펙트/사운드/애니메이션 에셋 %d개 사전 워밍업(Preload) 완료"),
		UniqueCardIDs.Num(), PreloadedCardAssets.Num());
}

void UCNF_DeckComponent::ClearPreloadedAssets()
{
	const int32 ClearedCount = PreloadedCardAssets.Num();
	PreloadedCardAssets.Empty();
	if (ClearedCount > 0)
	{
		UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 사전 로드된 카드 에셋 캐시 %d개 해제 완료 (메모리 반환)"), ClearedCount);
	}
}

// 카드 드로우
void UCNF_DeckComponent::DrawCards(int32 Count)
{
	if (Count <= 0)
	{
		return;
	}

	// 🏆 전투 승리/패배로 이미 전투가 종료된 시점이면 추가 카드 드로우 즉시 차단!
	if (UWorld* World = GetWorld())
	{
		if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(World))
		{
			if (BM->CurrentBattleState == ECNF_BattleState::Victory ||
				BM->CurrentBattleState == ECNF_BattleState::Defeat ||
				BM->CurrentBattleState == ECNF_BattleState::Finished)
			{
				UE_LOG(LogCNF, Log, TEXT("[DeckComponent] DrawCards 차단: 이미 전투가 종료됨 (State=%d)"), (int32)BM->CurrentBattleState);
				return;
			}
		}
	}

	const int32 HandBefore = Hand.Num();
	bool bAnyDrawn = false;

	for (int32 i = 0; i < Count; ++i)
	{
		if (Hand.Num() >= MaxHandSize)
		{
			break;
		}

		// Deck 고갈 시 DiscardPile 셔플하여 재생성
		if (Deck.IsEmpty())
		{
			if (DiscardPile.IsEmpty())
			{
				break;
			}
			ShuffleDiscardPileIntoDeck();
			if (Deck.IsEmpty())
			{
				break;
			}
		}

		const FName DrawnCardID = Deck.Pop();
		if (DrawnCardID.IsNone())
		{
			continue;
		}

		Hand.Add(DrawnCardID);
		bAnyDrawn = true;
	}

	// 카드마다 매번 UI 전체를 다시 그리게 하지 않도록, 실제로 뽑힌 게 있을 때 한 번만 알립니다.
	if (bAnyDrawn)
	{
		OnCardDrawn.Broadcast(NAME_None);
	}

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] DrawCards(%d): 손패 %d→%d장, DrawPile=%d장 남음"),
		Count, HandBefore, Hand.Num(), Deck.Num());
}

void UCNF_DeckComponent::OnCardPlayed(int32 HandIndex)
{
	if (!Hand.IsValidIndex(HandIndex))
	{
		return;
	}

	const FName PlayedCardID = Hand[HandIndex];
	Hand.RemoveAt(HandIndex);

	if (PlayedCardID.IsNone())
	{
		UE_LOG(LogCNF, Warning, TEXT("[DeckComponent] OnCardPlayed: 유효하지 않은(None) 카드가 사용되어 처리 중단 (HandIndex=%d)"), HandIndex);
		return;
	}

	bool bShouldExhaust = false;
	if (CardDataTable && !PlayedCardID.IsNone())
	{
		FName BasePlayedID;
		bool bPlayedUpgraded = false;
		FCNF_CardDataRow::ParseCardID(PlayedCardID, BasePlayedID, bPlayedUpgraded);
		if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(
			BasePlayedID, TEXT("CNF_DeckComponent::OnCardPlayed")))
		{
			bShouldExhaust = Row->bExhaust || (Row->CardType == ECNF_CardType::Power);
			if (!bShouldExhaust && Row->AbilityClass)
			{
				if (const UCNF_Ability_CardBase* CDO = Row->AbilityClass->GetDefaultObject<UCNF_Ability_CardBase>())
				{
					bShouldExhaust = CDO->CurrentCardData.bExhaust;
				}
			}
		}
	}

	if (bShouldExhaust)
	{
		ExhaustPile.Add(PlayedCardID);
		HandleCardExhaustedEffects(PlayedCardID);
		UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 카드 소멸: %s → ExhaustPile"), *PlayedCardID.ToString());
	}
	else
	{
		DiscardPile.Add(PlayedCardID);
		OnCardDiscarded.Broadcast(PlayedCardID);
		UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 카드 사용: %s → DiscardPile"), *PlayedCardID.ToString());
	}
}

// 패 버리기
void UCNF_DeckComponent::DiscardHand()
{
	const int32 HandSizeBefore = Hand.Num();
	bool bAnyDiscarded = false;

	// 각인(Engraved/Retain)된 카드를 보존하기 위한 임시 배열
	TArray<FName> RetainedCards;

	// 🛡️ 소멸/버리기 연계로 인해 중간에 추가 카드가 드로우되더라도 누락 없이 정리하되,
	// 무한 루프(Soft-lock) 방지를 위해 안전 반복 상한(최대 50회)을 적용
	int32 SafetyCounter = 0;
	constexpr int32 MaxDiscardIterations = 50;

	while (!Hand.IsEmpty() && ++SafetyCounter <= MaxDiscardIterations)
	{
		const FName CardID = Hand.Pop();
		if (CardID.IsNone())
		{
			continue;
		}

		bool bEthereal = false;
		bool bIsEngraved = (FCNF_CardDataRow::ParseEnchantmentFromCardID(CardID) == ECNF_CardEnchantment::Engraved);

		if (CardDataTable)
		{
			FName BaseDiscardID;
			bool bDiscardUpgraded = false;
			FCNF_CardDataRow::ParseCardID(CardID, BaseDiscardID, bDiscardUpgraded);
			if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(
				BaseDiscardID, TEXT("CNF_DeckComponent::DiscardHand")))
			{
				if (!bIsEngraved)
				{
					bIsEngraved = (Row->Enchantment == ECNF_CardEnchantment::Engraved) ||
						Row->EnchantmentTags.HasTagExact(CNFTags::CNFEnchantment::Enchantment_Engraved);
				}

				bEthereal = Row->bEthereal;
				if (!bEthereal && Row->AbilityClass)
				{
					if (const UCNF_Ability_CardBase* CDO = Row->AbilityClass->GetDefaultObject<UCNF_Ability_CardBase>())
					{
						bEthereal = CDO->CurrentCardData.bEthereal;
					}
				}
			}
		}

		// 📌 각인(Engraved/Retain) 카드는 턴 종료 시 버리지 않고 손패에 보존
		if (bIsEngraved)
		{
			UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 각인(Engraved/Retain) 카드 턴 종료 손패 유지: %s"), *CardID.ToString());
			RetainedCards.Add(CardID);
			continue;
		}

		// bEthereal(휘발성) 카드는 턴 종료 시 미사용 시 소멸(Exhaust) 덱으로 이동
		if (bEthereal)
		{
			ExhaustPile.Add(CardID);
			HandleCardExhaustedEffects(CardID);
			bAnyDiscarded = true;
			UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 휘발성(Ethereal) 카드 턴 종료 소멸: %s → ExhaustPile"), *CardID.ToString());
			continue;
		}

		DiscardPile.Add(CardID);
		bAnyDiscarded = true;
	}

	// 보존된 각인 카드를 원래 손패 순서대로 복원
	Algo::Reverse(RetainedCards);
	Hand = MoveTemp(RetainedCards);

	// 카드마다 매번 UI 전체를 다시 그리게 하지 않도록, 실제로 버려지거나 소멸된 게 있을 때 한 번만 알립니다.
	if (bAnyDiscarded)
	{
		OnCardDiscarded.Broadcast(NAME_None);
	}

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] DiscardHand: %d장 정리 완료 (남은 손패=%d장, 소멸덱=%d장)"),
		HandSizeBefore - Hand.Num(), Hand.Num(), ExhaustPile.Num());
}

// Exhaust 카드 추가
void UCNF_DeckComponent::ExhaustCard(int32 HandIndex)
{
	if (!Hand.IsValidIndex(HandIndex))
	{
		return;
	}

	const FName CardID = Hand[HandIndex];
	Hand.RemoveAt(HandIndex);
	if (!CardID.IsNone())
	{
		ExhaustPile.Add(CardID);
		HandleCardExhaustedEffects(CardID);
	}
}

// 🌟 소멸 연계 처리 중앙 제어 메서드 (무감각 버프 방어도 획득 및 델리게이트 알림)
void UCNF_DeckComponent::HandleCardExhaustedEffects(FName ExhaustedCardID)
{
	if (ExhaustedCardID.IsNone())
	{
		return;
	}

	OnCardExhausted.Broadcast(ExhaustedCardID);

	if (ACNF_CharacterBase* OwnerChar = Cast<ACNF_CharacterBase>(GetOwner()))
	{
		for (const FCNF_TurnTriggerBuff& Buff : OwnerChar->ActiveTurnBuffs)
		{
			if (Buff.EffectType == ECNF_TurnBuffEffect::FeelNoPain && Buff.Value > 0.0f)
			{
				if (UAbilitySystemComponent* ASC = OwnerChar->GetAbilitySystemComponent())
				{
					if (OwnerChar->HasAuthority())
					{
						const float Dexterity = ASC->GetNumericAttribute(UCNF_AttributeSet::GetDexterityAttribute());
						const float CurBlock = ASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
						const float GainedBlock = FMath::Max(0.0f, Buff.Value + Dexterity);
						ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), CurBlock + GainedBlock);
						UE_LOG(LogCNF, Log, TEXT("[FeelNoPain] 무감각 발동: 카드 소멸(%s) ➔ 방어도 +%.1f 획득 (현재 방어도: %.1f)"),
							*ExhaustedCardID.ToString(), GainedBlock, CurBlock + GainedBlock);
					}
				}
			}
		}
	}
}

// 덱에 카드 추가
void UCNF_DeckComponent::AddCardToDeck(FName NewCardID)
{
	if (!NewCardID.IsNone())
	{
		// 1. 마스터 덱 및 현재 덱 모두에 추가 (중복 카드도 개수만큼 정상 누적)
		MasterDeck.Add(NewCardID);
		Deck.Add(NewCardID);

		// 2. GameInstance 마스터 덱 리스트와 동기화
		if (AActor* OwnerActor = GetOwner())
		{
			UCNF_GameInstance* CNFGI = Cast<UCNF_GameInstance>(OwnerActor->GetGameInstance());
			if (CNFGI)
			{
				// GameInstance에 아직 반영 안 된 경우 추가
				// (CNFGI->AddCardToDeck에서 이미 추가했을 수 있으므로 마스터 덱 크기 일치 유지)
				if (CNFGI->MasterDeckCardIDs.Num() < MasterDeck.Num())
				{
					CNFGI->AddCardToDeck(NewCardID);
				}
			}

			// 3. 새로 획득한 카드의 어빌리티를 플레이어의 AbilitySystemComponent에 즉시 등록
			if (ACNF_CharacterBase* Char = Cast<ACNF_CharacterBase>(OwnerActor))
			{
				if (UAbilitySystemComponent* ASC = Char->GetAbilitySystemComponent())
				{
					if (!CardDataTable)
					{
						if (CNFGI)
						{
							CardDataTable = CNFGI->GetCardDataTable();
						}
						else if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
						{
							CardDataTable = GI->GetCardDataTable();
						}
					}

					if (CardDataTable)
					{
						FName BaseCardID;
						bool bIsUpgraded = false;
						FCNF_CardDataRow::ParseCardID(NewCardID, BaseCardID, bIsUpgraded);

						if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("AddCardAbilityDynamic")))
						{
							if (Row->AbilityClass)
							{
								bool bHasAbility = false;
								for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
								{
									if (Spec.Ability && Spec.Ability->GetClass() == Row->AbilityClass)
									{
										bHasAbility = true;
										break;
									}
								}

								if (!bHasAbility && Char->HasAuthority())
								{
									FGameplayAbilitySpec AbilitySpec(Row->AbilityClass, 1, -1, Char);
									ASC->GiveAbility(AbilitySpec);
									UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 새 카드 어빌리티 즉시 등록 완료: %s (%s)"),
										*NewCardID.ToString(), *Row->AbilityClass->GetName());
								}
							}
						}
					}
				}
			}
		}

		if (CardDataTable)
		{
			FName BaseCardID;
			bool bIsUpgraded = false;
			FCNF_CardDataRow::ParseCardID(NewCardID, BaseCardID, bIsUpgraded);

			static const FString ContextStr(TEXT("AddCardAssetPreload"));
			if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, ContextStr))
			{
				if (!Row->CardVFX.IsNull()) if (UObject* O = Row->CardVFX.LoadSynchronous()) PreloadedCardAssets.Add(O);
				if (!Row->CardSFX.IsNull()) if (UObject* O = Row->CardSFX.LoadSynchronous()) PreloadedCardAssets.Add(O);
				if (!Row->CastAnimation.IsNull()) if (UObject* O = Row->CastAnimation.LoadSynchronous()) PreloadedCardAssets.Add(O);
				if (!Row->CardIcon.IsNull()) if (UObject* O = Row->CardIcon.LoadSynchronous()) PreloadedCardAssets.Add(O);
			}
		}

		UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 카드 추가 완료: %s (MasterDeck 총 %d장, DrawPile %d장)"),
			*NewCardID.ToString(), MasterDeck.Num(), Deck.Num());
	}
}

// 덱에서 카드 제거
bool UCNF_DeckComponent::RemoveCardFromDeck(int32 DeckIndex)
{
	if (!MasterDeck.IsValidIndex(DeckIndex))
	{
		return false;
	}

	const FName RemovedCardID = MasterDeck[DeckIndex];
	MasterDeck.RemoveAt(DeckIndex);

	// 🛡️ 활성 인게임 더미(Deck/Hand/DiscardPile/ExhaustPile)에서 정확히 1개 인스턴스만 찾아 제거 (중복 카드 보유 시 다중 삭제 방어)
	if (Deck.RemoveSingle(RemovedCardID) == 0)
	{
		if (Hand.RemoveSingle(RemovedCardID) > 0)
		{
			// 🛡️ 손패에서 제거된 경우 손패 UI 위젯을 즉시 갱신하여 유령 카드 잔류 방지
			OnCardDrawn.Broadcast(NAME_None);
		}
		else if (DiscardPile.RemoveSingle(RemovedCardID) == 0)
		{
			ExhaustPile.RemoveSingle(RemovedCardID);
		}
	}

	// GameInstance 동기화
	if (AActor* OwnerActor = GetOwner())
	{
		if (UGameInstance* GI = OwnerActor->GetGameInstance())
		{
			if (UCNF_GameInstance* CNFGI = Cast<UCNF_GameInstance>(GI))
			{
				if (CNFGI->MasterDeckCardIDs.IsValidIndex(DeckIndex) && CNFGI->MasterDeckCardIDs[DeckIndex] == RemovedCardID)
				{
					CNFGI->MasterDeckCardIDs.RemoveAt(DeckIndex);
				}
				else
				{
					CNFGI->MasterDeckCardIDs.RemoveSingle(RemovedCardID);
				}
				CNFGI->SaveSession();
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 카드 제거 완료: %s (MasterDeck 남은 수: %d장)"),
		*RemovedCardID.ToString(), MasterDeck.Num());
	return true;
}

bool UCNF_DeckComponent::RemoveCardFromDeckByID(FName CardID)
{
	if (CardID.IsNone())
	{
		return false;
	}

	const int32 FoundIndex = MasterDeck.IndexOfByKey(CardID);
	if (FoundIndex == INDEX_NONE)
	{
		UE_LOG(LogCNF, Warning, TEXT("[DeckComponent] RemoveCardFromDeckByID: 마스터 덱에서 카드 ID(%s)를 찾을 수 없습니다."), *CardID.ToString());
		return false;
	}

	return RemoveCardFromDeck(FoundIndex);
}

// 덱에서 카드 강화(+) 업그레이드
bool UCNF_DeckComponent::UpgradeCardInDeck(int32 DeckIndex)
{
	if (!MasterDeck.IsValidIndex(DeckIndex))
	{
		return false;
	}

	const FName CurrentCardID = MasterDeck[DeckIndex];
	FName BaseCardID;
	bool bIsAlreadyUpgraded = false;
	FCNF_CardDataRow::ParseCardID(CurrentCardID, BaseCardID, bIsAlreadyUpgraded);

	bool bAllowInfinite = false;
	if (CardDataTable)
	{
		if (const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("UpgradeCheck")))
		{
			bAllowInfinite = Row->bAllowInfiniteUpgrade;
		}
	}

	if (bIsAlreadyUpgraded && !bAllowInfinite)
	{
		UE_LOG(LogCNF, Warning, TEXT("[DeckComponent] 이미 강화된 카드입니다: %s"), *CurrentCardID.ToString());
		return false;
	}

	const FName UpgradedCardID = FCNF_CardDataRow::MakeUpgradedCardID(CurrentCardID);
	MasterDeck[DeckIndex] = UpgradedCardID;

	// 🛡️ 현재 인게임 활성 더미(Hand/Deck/DiscardPile/ExhaustPile)에서 정확히 1개 인스턴스만 찾아 교체 (중복 카드 보유 시 다중 강화 방어)
	bool bReplacedInCombat = false;
	bool bReplacedInHand = false;
	for (FName& CardID : Hand)
	{
		if (CardID == CurrentCardID)
		{
			CardID = UpgradedCardID;
			bReplacedInCombat = true;
			bReplacedInHand = true;
			break;
		}
	}
	if (!bReplacedInCombat)
	{
		for (FName& CardID : Deck)
		{
			if (CardID == CurrentCardID)
			{
				CardID = UpgradedCardID;
				bReplacedInCombat = true;
				break;
			}
		}
	}
	if (!bReplacedInCombat)
	{
		for (FName& CardID : DiscardPile)
		{
			if (CardID == CurrentCardID)
			{
				CardID = UpgradedCardID;
				bReplacedInCombat = true;
				break;
			}
		}
	}
	if (!bReplacedInCombat)
	{
		for (FName& CardID : ExhaustPile)
		{
			if (CardID == CurrentCardID)
			{
				CardID = UpgradedCardID;
				bReplacedInCombat = true;
				break;
			}
		}
	}

	// 🛡️ 전투 중 손패(Hand)의 카드가 교체된 경우 UI 손패 위젯을 즉시 리프레시하여 새 카드 비주얼 반영
	if (bReplacedInHand)
	{
		OnCardDrawn.Broadcast(NAME_None);
	}

	// GameInstance 동기화
	if (AActor* OwnerActor = GetOwner())
	{
		if (UGameInstance* GI = OwnerActor->GetGameInstance())
		{
			if (UCNF_GameInstance* CNFGI = Cast<UCNF_GameInstance>(GI))
			{
				if (CNFGI->MasterDeckCardIDs.IsValidIndex(DeckIndex))
				{
					CNFGI->MasterDeckCardIDs[DeckIndex] = UpgradedCardID;
				}
				else
				{
					CNFGI->MasterDeckCardIDs.RemoveSingle(CurrentCardID);
					CNFGI->MasterDeckCardIDs.Add(UpgradedCardID);
				}
				CNFGI->SaveSession();
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 카드 강화 성공: %s ➔ %s (DeckIndex=%d)"),
		*CurrentCardID.ToString(), *UpgradedCardID.ToString(), DeckIndex);
	return true;
}

// 덱에서 카드 마법 부여(인챈트) 적용
bool UCNF_DeckComponent::EnchantCardInDeck(int32 DeckIndex, ECNF_CardEnchantment Enchantment)
{
	if (!MasterDeck.IsValidIndex(DeckIndex) || Enchantment == ECNF_CardEnchantment::None)
	{
		return false;
	}

	const FName CurrentCardID = MasterDeck[DeckIndex];
	const FName EnchantedCardID = FCNF_CardDataRow::MakeEnchantedCardID(CurrentCardID, Enchantment);

	MasterDeck[DeckIndex] = EnchantedCardID;

	// 🛡️ 현재 인게임 활성 더미(Hand/Deck/DiscardPile/ExhaustPile)에서 정확히 1개 인스턴스만 찾아 교체 (중복 카드 보유 시 다중 인챈트 방어)
	bool bEnchantedInCombat = false;
	bool bEnchantedInHand = false;
	for (FName& CardID : Hand)
	{
		if (CardID == CurrentCardID)
		{
			CardID = EnchantedCardID;
			bEnchantedInCombat = true;
			bEnchantedInHand = true;
			break;
		}
	}
	if (!bEnchantedInCombat)
	{
		for (FName& CardID : Deck)
		{
			if (CardID == CurrentCardID)
			{
				CardID = EnchantedCardID;
				bEnchantedInCombat = true;
				break;
			}
		}
	}
	if (!bEnchantedInCombat)
	{
		for (FName& CardID : DiscardPile)
		{
			if (CardID == CurrentCardID)
			{
				CardID = EnchantedCardID;
				bEnchantedInCombat = true;
				break;
			}
		}
	}
	if (!bEnchantedInCombat)
	{
		for (FName& CardID : ExhaustPile)
		{
			if (CardID == CurrentCardID)
			{
				CardID = EnchantedCardID;
				bEnchantedInCombat = true;
				break;
			}
		}
	}

	// 🛡️ 전투 중 손패(Hand)의 카드가 교체된 경우 UI 손패 위젯을 즉시 리프레시하여 새 카드 비주얼 반영
	if (bEnchantedInHand)
	{
		OnCardDrawn.Broadcast(NAME_None);
	}

	// GameInstance 동기화 (동일 카드 복제 보유 시 0번 인덱스 오염 방지를 위해 DeckIndex 우선 접근)
	if (AActor* OwnerActor = GetOwner())
	{
		if (UGameInstance* GI = OwnerActor->GetGameInstance())
		{
			if (UCNF_GameInstance* CNFGI = Cast<UCNF_GameInstance>(GI))
			{
				if (CNFGI->MasterDeckCardIDs.IsValidIndex(DeckIndex))
				{
					CNFGI->MasterDeckCardIDs[DeckIndex] = EnchantedCardID;
				}
				else
				{
					const int32 GIIdx = CNFGI->MasterDeckCardIDs.IndexOfByKey(CurrentCardID);
					if (GIIdx != INDEX_NONE)
					{
						CNFGI->MasterDeckCardIDs[GIIdx] = EnchantedCardID;
					}
					else
					{
						CNFGI->MasterDeckCardIDs.Add(EnchantedCardID);
					}
				}
				CNFGI->SaveSession();
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] 카드 마법 부여(인챈트) 적용 완료: %s -> %s"),
		*CurrentCardID.ToString(), *EnchantedCardID.ToString());
	return true;
}

// 피셔-예이트 방식
void UCNF_DeckComponent::ShuffleDiscardPileIntoDeck()
{
	// DiscardPile 내 NAME_None 제거 필터링
	DiscardPile.RemoveAll([](const FName& Id) { return Id.IsNone(); });

	if (DiscardPile.IsEmpty())
	{
		return;
	}

	const int32 RecycledCount = DiscardPile.Num();
	Deck.Append(DiscardPile);
	DiscardPile.Empty();

	const int32 N = Deck.Num();
	for (int32 i = N - 1; i > 0; --i)
	{
		const int32 j = FMath::RandRange(0, i);
		Deck.Swap(i, j);
	}

	UE_LOG(LogCNF, Log, TEXT("[DeckComponent] DiscardPile → Deck 재셔플: %d장"), RecycledCount);
	OnDeckReshuffled.Broadcast();
}
