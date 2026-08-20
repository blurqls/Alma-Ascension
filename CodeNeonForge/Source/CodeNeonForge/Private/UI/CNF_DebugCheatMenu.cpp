// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/CNF_DebugCheatMenu.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_NodeManager.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
#include "Character/CNF_AIController.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Component/CNF_PotionComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Data/CNF_CardDataRow.h"
#include "Data/CNF_MonsterDataRow.h"
#include "Data/CNF_RelicDataRow.h"
#include "Data/CNF_EventDataRow.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/ComboBoxString.h"
#include "Components/SpinBox.h"
#include "Components/CheckBox.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DataTable.h"
#include "CodeNeonForge.h"

void UCNF_DebugCheatMenu::NativeConstruct()
{
	Super::NativeConstruct();

	// ─── 탭 1: 전투 조작 바인딩 ───
	if (Btn_KillAllEnemies) Btn_KillAllEnemies->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::Cheat_KillAllEnemies);
	if (Btn_FullHeal) Btn_FullHeal->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::Cheat_FullHeal);
	if (Btn_SetHP1) Btn_SetHP1->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::Cheat_SetHP1);
	if (Btn_AddMana3) Btn_AddMana3->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnAddMana3Clicked);
	if (Btn_DrawCards5) Btn_DrawCards5->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnDrawCards5Clicked);
	if (Btn_DiscardHand) Btn_DiscardHand->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::Cheat_DiscardHand);

	// 상태이상
	if (Btn_ApplyVulnerable) Btn_ApplyVulnerable->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnApplyVulnerableClicked);
	if (Btn_ApplyWeak) Btn_ApplyWeak->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnApplyWeakClicked);
	if (Btn_AddStrength10) Btn_AddStrength10->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnAddStrength10Clicked);
	if (Btn_AddDexterity10) Btn_AddDexterity10->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnAddDexterity10Clicked);
	if (Btn_AddBlock50) Btn_AddBlock50->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnAddBlock50Clicked);
	if (Btn_CleanseAll) Btn_CleanseAll->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::Cheat_CleanseAll);

	// ─── 탭 2: 몬스터 스폰 바인딩 ───
	if (Btn_SpawnMonster) Btn_SpawnMonster->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnSpawnMonsterClicked);
	if (Btn_SpawnDummy) Btn_SpawnDummy->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::Cheat_SpawnTrainingDummy);
	if (Btn_ClearAllMonsters) Btn_ClearAllMonsters->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::Cheat_ClearAllMonsters);

	// ─── 탭 3: 카드 & 덱 조작 바인딩 ───
	if (Btn_AddCardToHand) Btn_AddCardToHand->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnAddCardToHandClicked);
	if (Btn_AddCardToDeck) Btn_AddCardToDeck->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnAddCardToDeckClicked);
	if (Btn_ExhaustHand) Btn_ExhaustHand->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnExhaustHandClicked);
	if (Btn_RecycleExhaust) Btn_RecycleExhaust->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnRecycleExhaustClicked);
	if (Btn_ShuffleDiscard) Btn_ShuffleDiscard->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnShuffleDiscardClicked);
	if (Btn_LoadStarterDeck) Btn_LoadStarterDeck->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::Cheat_LoadStarterDeck);
	if (Btn_LoadMarkBurstDeck) Btn_LoadMarkBurstDeck->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::Cheat_LoadMarkBurstDeck);

	// ─── 탭 4: 성유물, 물약, 재화 바인딩 ───
	if (Btn_AddRelic) Btn_AddRelic->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnAddRelicClicked);
	if (Btn_ClearAllRelics) Btn_ClearAllRelics->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnClearAllRelicsClicked);
	if (Btn_FillPotions) Btn_FillPotions->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnFillPotionsClicked);
	if (Btn_AddGold1000) Btn_AddGold1000->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnAddGold1000Clicked);
	if (Btn_ResetGold) Btn_ResetGold->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnResetGoldClicked);

	// ─── 탭 5: 노드 텔레포트 & 세이브 바인딩 ───
	if (Btn_ForceCombatNode) Btn_ForceCombatNode->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnForceCombatNodeClicked);
	if (Btn_ForceBossNode) Btn_ForceBossNode->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnForceBossNodeClicked);
	if (Btn_ForceRewardNode) Btn_ForceRewardNode->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnForceRewardNodeClicked);
	if (Btn_ForceEventNode) Btn_ForceEventNode->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnForceEventNodeClicked);
	if (Btn_ClearCurrentStage) Btn_ClearCurrentStage->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnClearCurrentStageClicked);
	if (Btn_SaveGame) Btn_SaveGame->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnSaveGameClicked);
	if (Btn_LoadGame) Btn_LoadGame->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnLoadGameClicked);
	if (Btn_ApplySessionData) Btn_ApplySessionData->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnApplySessionDataClicked);

	// ─── 탭 6: 배속 바인딩 ───
	if (Btn_Speed05x) Btn_Speed05x->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnSpeed05xClicked);
	if (Btn_Speed10x) Btn_Speed10x->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnSpeed10xClicked);
	if (Btn_Speed20x) Btn_Speed20x->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnSpeed20xClicked);
	if (Btn_Speed30x) Btn_Speed30x->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::OnSpeed30xClicked);

	if (Btn_Close) Btn_Close->OnClicked.AddDynamic(this, &UCNF_DebugCheatMenu::ClosePopup);

	PopulateComboBoxes();

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		if (Spin_CurrentFloor) Spin_CurrentFloor->SetValue(GI->CurrentBabelFloor);
		if (Spin_AscensionLevel) Spin_AscensionLevel->SetValue(GI->AscensionLevel);
	}
}

FReply UCNF_DebugCheatMenu::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::F12)
	{
		ClosePopup();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCNF_DebugCheatMenu::PopulateComboBoxes()
{
	if (Combo_MonsterList && MonsterDataTable)
	{
		Combo_MonsterList->ClearOptions();
		for (const FName& RowName : MonsterDataTable->GetRowNames())
		{
			Combo_MonsterList->AddOption(RowName.ToString());
		}
		if (Combo_MonsterList->GetOptionCount() > 0) Combo_MonsterList->SetSelectedIndex(0);
	}

	if (Combo_CardList && CardDataTable)
	{
		Combo_CardList->ClearOptions();
		for (const FName& RowName : CardDataTable->GetRowNames())
		{
			Combo_CardList->AddOption(RowName.ToString());
		}
		if (Combo_CardList->GetOptionCount() > 0) Combo_CardList->SetSelectedIndex(0);
	}

	if (Combo_RelicList && RelicDataTable)
	{
		Combo_RelicList->ClearOptions();
		for (const FName& RowName : RelicDataTable->GetRowNames())
		{
			Combo_RelicList->AddOption(RowName.ToString());
		}
		if (Combo_RelicList->GetOptionCount() > 0) Combo_RelicList->SetSelectedIndex(0);
	}
}

void UCNF_DebugCheatMenu::Cheat_KillAllEnemies()
{
	TArray<AActor*> FoundCharacters;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACNF_CharacterBase::StaticClass(), FoundCharacters);

	for (AActor* Actor : FoundCharacters)
	{
		if (ACNF_CharacterBase* Char = Cast<ACNF_CharacterBase>(Actor))
		{
			if (Char->GetTeamID() == 1) // 적 팀
			{
				if (UAbilitySystemComponent* ASC = Char->GetAbilitySystemComponent())
				{
					ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), 0.0f);
				}
			}
		}
	}
	UE_LOG(LogCNF, Log, TEXT("[Debug] 적 전체 즉사 실행"));
}

void UCNF_DebugCheatMenu::Cheat_FullHeal()
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent())
		{
			const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), MaxHP);
			UE_LOG(LogCNF, Log, TEXT("[Debug] 플레이어 완충 체력 적용: %0.f"), MaxHP);
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_SetHP1()
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent())
		{
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), 1.0f);
			UE_LOG(LogCNF, Log, TEXT("[Debug] 플레이어 빈사(HP 1) 설정 완료"));
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_AddMana(float Amount)
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent())
		{
			const float Cur = ASC->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetManaAttribute(), Cur + Amount);
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_DrawCards(int32 Count)
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UCNF_DeckComponent* Deck = PC->FindComponentByClass<UCNF_DeckComponent>())
		{
			Deck->DrawCards(Count);
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_DiscardHand()
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UCNF_DeckComponent* Deck = PC->FindComponentByClass<UCNF_DeckComponent>())
		{
			Deck->DiscardHand();
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_ApplyVulnerable(float Stacks)
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent())
		{
			const float Cur = ASC->GetNumericAttribute(UCNF_AttributeSet::GetVulnerableAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetVulnerableAttribute(), Cur + Stacks);
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_ApplyWeak(float Stacks)
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent())
		{
			const float Cur = ASC->GetNumericAttribute(UCNF_AttributeSet::GetWeakAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetWeakAttribute(), Cur + Stacks);
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_AddStrength(float Amount)
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent())
		{
			const float Cur = ASC->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), Cur + Amount);
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_AddDexterity(float Amount)
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent())
		{
			const float Cur = ASC->GetNumericAttribute(UCNF_AttributeSet::GetDexterityAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetDexterityAttribute(), Cur + Amount);
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_AddBlock(float Amount)
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent())
		{
			const float Cur = ASC->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), Cur + Amount);
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_CleanseAll()
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent())
		{
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetVulnerableAttribute(), 0.0f);
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetWeakAttribute(), 0.0f);
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), 0.0f);
			ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetDexterityAttribute(), 0.0f);
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_SpawnMonster(FName MonsterID)
{
	if (!MonsterDataTable || !MonsterBaseClass || MonsterID.IsNone()) return;

	const FCNF_MonsterDataRow* Row = MonsterDataTable->FindRow<FCNF_MonsterDataRow>(MonsterID, TEXT("Cheat_SpawnMonster"));
	if (!Row) return;

	const FVector SpawnLocation(300.0f, 0.0f, 100.0f);
	ACNF_CharacterBase* Monster = GetWorld()->SpawnActor<ACNF_CharacterBase>(MonsterBaseClass, SpawnLocation, FRotator::ZeroRotator);
	if (Monster)
	{
		ACNF_AIController* AIC = Cast<ACNF_AIController>(Monster->GetController());
		if (!AIC)
		{
			AIC = GetWorld()->SpawnActor<ACNF_AIController>();
			AIC->Possess(Monster);
		}
		Monster->InitializeFromMonsterData(*Row);
		if (ACNF_BattleManager* BM = GetBattleManager())
		{
			BM->RegisterCombatant(Monster);
		}
		UE_LOG(LogCNF, Log, TEXT("[Debug] 몬스터 소환 완료: %s"), *MonsterID.ToString());
	}
}

void UCNF_DebugCheatMenu::Cheat_SpawnTrainingDummy()
{
	Cheat_SpawnMonster(FName(TEXT("Dummy_Target")));
}

void UCNF_DebugCheatMenu::Cheat_ClearAllMonsters()
{
	Cheat_KillAllEnemies();
}

void UCNF_DebugCheatMenu::Cheat_AddCardToHand(FName CardID)
{
	if (CardID.IsNone()) return;

	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UCNF_DeckComponent* Deck = PC->FindComponentByClass<UCNF_DeckComponent>())
		{
			// 새 카드의 GAS 어빌리티 동적 등록 검증
			if (UAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent())
			{
				if (Deck->CardDataTable)
				{
					FName BaseCardID;
					bool bIsUpgraded = false;
					int32 UpgradeLevel = 0;
					FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded, UpgradeLevel);

					if (const FCNF_CardDataRow* Row = Deck->CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("CheatAddHand")))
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
							if (!bHasAbility)
							{
								FGameplayAbilitySpec AbilitySpec(Row->AbilityClass, 1, -1, PC);
								ASC->GiveAbility(AbilitySpec);
							}
						}
					}
				}
			}

			// 정확히 1장만 손패에 추가
			Deck->Hand.Add(CardID);
			Deck->OnCardDrawn.Broadcast(NAME_None);
			UE_LOG(LogCNF, Log, TEXT("[Debug] 손패에 카드 1장 지급 완료: %s (현재 손패: %d장)"),
				*CardID.ToString(), Deck->Hand.Num());
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_AddCardToDeck(FName CardID)
{
	if (CardID.IsNone()) return;

	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UCNF_DeckComponent* Deck = PC->FindComponentByClass<UCNF_DeckComponent>())
		{
			// DeckComponent->AddCardToDeck이 덱, 마스터덱, GameInstance 동기화 및 GAS 어빌리티 등록을 1장 단위로 일괄 처리
			Deck->AddCardToDeck(CardID);
			UE_LOG(LogCNF, Log, TEXT("[Debug] 덱에 카드 1장 추가 완료: %s (전체 덱: %d장)"),
				*CardID.ToString(), Deck->MasterDeck.Num());
			return;
		}
	}

	// 전투 밖(비전투 상태)일 경우 GameInstance에만 1장 추가
	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->AddCardToDeck(CardID);
		UE_LOG(LogCNF, Log, TEXT("[Debug] GameInstance 마스터덱에 카드 1장 추가 완료: %s"), *CardID.ToString());
	}
}

void UCNF_DebugCheatMenu::Cheat_ExhaustHand()
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UCNF_DeckComponent* Deck = PC->FindComponentByClass<UCNF_DeckComponent>())
		{
			while (Deck->Hand.Num() > 0)
			{
				Deck->ExhaustCard(0);
			}
			UE_LOG(LogCNF, Log, TEXT("[Debug] 손패 전체 소멸 완료"));
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_RecycleExhaust()
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UCNF_DeckComponent* Deck = PC->FindComponentByClass<UCNF_DeckComponent>())
		{
			for (const FName& CardID : Deck->ExhaustPile)
			{
				Deck->Deck.Add(CardID);
			}
			Deck->ExhaustPile.Empty();
			Deck->OnDeckReshuffled.Broadcast();
			UE_LOG(LogCNF, Log, TEXT("[Debug] 소멸 더미 ➔ 드로우 더미로 복원 완료"));
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_ShuffleDiscard()
{
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UCNF_DeckComponent* Deck = PC->FindComponentByClass<UCNF_DeckComponent>())
		{
			Deck->ShuffleDiscardPileIntoDeck();
			UE_LOG(LogCNF, Log, TEXT("[Debug] 버린 더미 ➔ 드로우 더미로 셔플 완료"));
		}
	}
}

void UCNF_DebugCheatMenu::Cheat_LoadStarterDeck()
{
	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->ResetSession();
		UE_LOG(LogCNF, Log, TEXT("[Debug] 기본 스타팅 덱 프리셋 로드 완료"));
	}
}

void UCNF_DebugCheatMenu::Cheat_LoadMarkBurstDeck()
{
	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->MasterDeckCardIDs.Empty();
		GI->MasterDeckCardIDs.Add(FName(TEXT("C_SLASH_01")));
		GI->MasterDeckCardIDs.Add(FName(TEXT("C_SLASH_01")));
		GI->MasterDeckCardIDs.Add(FName(TEXT("C_DEFEND_01")));
		GI->MasterDeckCardIDs.Add(FName(TEXT("C_BURST_01")));
		UE_LOG(LogCNF, Log, TEXT("[Debug] 표식 폭발 덱 프리셋 로드 완료"));
	}
}

void UCNF_DebugCheatMenu::Cheat_AddRelic(FName RelicID)
{
	if (RelicID.IsNone()) return;

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->AcquiredRelicIDs.AddUnique(RelicID);
	}

	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UCNF_RelicComponent* RelicComp = PC->FindComponentByClass<UCNF_RelicComponent>())
		{
			FCNF_RelicItem NewItem;
			NewItem.RelicID = RelicID;
			RelicComp->Relics.Add(NewItem);
			RelicComp->OnRelicObtained.Broadcast(NewItem);
		}
	}
	UE_LOG(LogCNF, Log, TEXT("[Debug] 성유물 즉시 획득: %s"), *RelicID.ToString());
}

void UCNF_DebugCheatMenu::Cheat_ClearAllRelics()
{
	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->AcquiredRelicIDs.Empty();
	}
	if (ACNF_CharacterBase* PC = GetPlayerCharacter())
	{
		if (UCNF_RelicComponent* RelicComp = PC->FindComponentByClass<UCNF_RelicComponent>())
		{
			RelicComp->Relics.Empty();
		}
	}
	UE_LOG(LogCNF, Log, TEXT("[Debug] 성유물 전체 비우기 완료"));
}

void UCNF_DebugCheatMenu::Cheat_FillPotions()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (ACNF_PlayerController* CNFPC = Cast<ACNF_PlayerController>(PC))
	{
		CNFPC->PotionSlots[0] = ECNFPotionType::HealthPotion;
		CNFPC->PotionSlots[1] = ECNFPotionType::ManaPotion;
		CNFPC->PotionSlots[2] = ECNFPotionType::BombPotion;
	}

	if (ACNF_CharacterBase* PlayerChar = GetPlayerCharacter())
	{
		if (UCNF_PotionComponent* PotionComp = PlayerChar->FindComponentByClass<UCNF_PotionComponent>())
		{
			PotionComp->PotionSlots[0].PotionID = FName(TEXT("Potion_Heal"));
			PotionComp->PotionSlots[1].PotionID = FName(TEXT("Potion_Energy"));
			PotionComp->PotionSlots[2].PotionID = FName(TEXT("Potion_Bomb"));
			PotionComp->OnPotionEquipped.Broadcast(0, FName(TEXT("Potion_Heal")));
			PotionComp->OnPotionEquipped.Broadcast(1, FName(TEXT("Potion_Energy")));
			PotionComp->OnPotionEquipped.Broadcast(2, FName(TEXT("Potion_Bomb")));
		}
	}
	UE_LOG(LogCNF, Log, TEXT("[Debug] 물약 3슬롯 완충 완료 (Health, Energy, Bomb)"));
}

void UCNF_DebugCheatMenu::Cheat_AddGold(int32 Amount)
{
	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->PlayerGold = FMath::Max(0, GI->PlayerGold + Amount);
		UE_LOG(LogCNF, Log, TEXT("[Debug] 소지 골드 변경: %d G"), GI->PlayerGold);
	}
}

void UCNF_DebugCheatMenu::Cheat_SetFloor(int32 NewFloor)
{
	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->CurrentBabelFloor = FMath::Max(1, NewFloor);
		UE_LOG(LogCNF, Log, TEXT("[Debug] 층수 변경: %d층"), GI->CurrentBabelFloor);
	}
}

void UCNF_DebugCheatMenu::Cheat_SetAscension(int32 NewAscension)
{
	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->AscensionLevel = FMath::Clamp(NewAscension, 0, 20);
		UE_LOG(LogCNF, Log, TEXT("[Debug] 승천 난이도 변경: %d단계"), GI->AscensionLevel);
	}
}

void UCNF_DebugCheatMenu::Cheat_ForceNodeType(ECNF_NodeType TargetNodeType)
{
	if (ACNF_NodeManager* NM = GetNodeManager())
	{
		NM->ResolveNode(TargetNodeType);
		UE_LOG(LogCNF, Log, TEXT("[Debug] 노드 강제 진입: %d"), (int32)TargetNodeType);
	}
}

void UCNF_DebugCheatMenu::Cheat_ClearStage()
{
	if (ACNF_NodeManager* NM = GetNodeManager())
	{
		NM->HandleStageCleared();
		UE_LOG(LogCNF, Log, TEXT("[Debug] 현재 스테이지 클리어 강제 실행"));
	}
}

void UCNF_DebugCheatMenu::Cheat_SaveGame()
{
	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->SaveSession();
		UE_LOG(LogCNF, Log, TEXT("[Debug] SaveSession() 강제 실행 완료"));
	}
}

void UCNF_DebugCheatMenu::Cheat_LoadGame()
{
	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->LoadSession();
		UE_LOG(LogCNF, Log, TEXT("[Debug] LoadSession() 강제 실행 완료"));
	}
}

void UCNF_DebugCheatMenu::Cheat_SetGameSpeed(float Speed)
{
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), FMath::Clamp(Speed, 0.1f, 5.0f));
	UE_LOG(LogCNF, Log, TEXT("[Debug] 게임 배속 설정: %0.1fx"), Speed);
}

// ─── 버튼 클릭 이벤트 핸들러 ───
void UCNF_DebugCheatMenu::OnAddMana3Clicked() { Cheat_AddMana(3.0f); }
void UCNF_DebugCheatMenu::OnDrawCards5Clicked() { Cheat_DrawCards(1); } // 1장 드로우
void UCNF_DebugCheatMenu::OnApplyVulnerableClicked() { Cheat_ApplyVulnerable(3.0f); }
void UCNF_DebugCheatMenu::OnApplyWeakClicked() { Cheat_ApplyWeak(3.0f); }
void UCNF_DebugCheatMenu::OnAddStrength10Clicked() { Cheat_AddStrength(10.0f); }
void UCNF_DebugCheatMenu::OnAddDexterity10Clicked() { Cheat_AddDexterity(10.0f); }
void UCNF_DebugCheatMenu::OnAddBlock50Clicked() { Cheat_AddBlock(50.0f); }

void UCNF_DebugCheatMenu::OnSpawnMonsterClicked()
{
	if (Combo_MonsterList) Cheat_SpawnMonster(FName(*Combo_MonsterList->GetSelectedOption()));
}

void UCNF_DebugCheatMenu::OnAddCardToHandClicked()
{
	if (Combo_CardList) Cheat_AddCardToHand(FName(*Combo_CardList->GetSelectedOption()));
}

void UCNF_DebugCheatMenu::OnAddCardToDeckClicked()
{
	if (Combo_CardList) Cheat_AddCardToDeck(FName(*Combo_CardList->GetSelectedOption()));
}

void UCNF_DebugCheatMenu::OnExhaustHandClicked() { Cheat_ExhaustHand(); }
void UCNF_DebugCheatMenu::OnRecycleExhaustClicked() { Cheat_RecycleExhaust(); }
void UCNF_DebugCheatMenu::OnShuffleDiscardClicked() { Cheat_ShuffleDiscard(); }

void UCNF_DebugCheatMenu::OnAddRelicClicked()
{
	if (Combo_RelicList) Cheat_AddRelic(FName(*Combo_RelicList->GetSelectedOption()));
}

void UCNF_DebugCheatMenu::OnClearAllRelicsClicked() { Cheat_ClearAllRelics(); }
void UCNF_DebugCheatMenu::OnFillPotionsClicked() { Cheat_FillPotions(); }

void UCNF_DebugCheatMenu::OnAddGold1000Clicked() { Cheat_AddGold(1000); }
void UCNF_DebugCheatMenu::OnResetGoldClicked() { Cheat_AddGold(-99999); }

void UCNF_DebugCheatMenu::OnApplySessionDataClicked()
{
	if (Spin_CurrentFloor) Cheat_SetFloor(static_cast<int32>(Spin_CurrentFloor->GetValue()));
	if (Spin_AscensionLevel) Cheat_SetAscension(static_cast<int32>(Spin_AscensionLevel->GetValue()));
}

void UCNF_DebugCheatMenu::OnForceCombatNodeClicked() { Cheat_ForceNodeType(ECNF_NodeType::Combat); }
void UCNF_DebugCheatMenu::OnForceBossNodeClicked() { Cheat_ForceNodeType(ECNF_NodeType::Boss); }
void UCNF_DebugCheatMenu::OnForceRewardNodeClicked() { Cheat_ForceNodeType(ECNF_NodeType::Reward); }
void UCNF_DebugCheatMenu::OnForceEventNodeClicked() { Cheat_ForceNodeType(ECNF_NodeType::Event); }
void UCNF_DebugCheatMenu::OnClearCurrentStageClicked() { Cheat_ClearStage(); }

void UCNF_DebugCheatMenu::OnSaveGameClicked() { Cheat_SaveGame(); }
void UCNF_DebugCheatMenu::OnLoadGameClicked() { Cheat_LoadGame(); }

void UCNF_DebugCheatMenu::OnSpeed05xClicked() { Cheat_SetGameSpeed(0.5f); }
void UCNF_DebugCheatMenu::OnSpeed10xClicked() { Cheat_SetGameSpeed(1.0f); }
void UCNF_DebugCheatMenu::OnSpeed20xClicked() { Cheat_SetGameSpeed(2.0f); }
void UCNF_DebugCheatMenu::OnSpeed30xClicked() { Cheat_SetGameSpeed(3.0f); }

UCNF_GameInstance* UCNF_DebugCheatMenu::GetCNFGameInstance() const
{
	return Cast<UCNF_GameInstance>(GetGameInstance());
}

ACNF_CharacterBase* UCNF_DebugCheatMenu::GetPlayerCharacter() const
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	return PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
}

ACNF_BattleManager* UCNF_DebugCheatMenu::GetBattleManager() const
{
	return Cast<ACNF_BattleManager>(UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_BattleManager::StaticClass()));
}

ACNF_NodeManager* UCNF_DebugCheatMenu::GetNodeManager() const
{
	return Cast<ACNF_NodeManager>(UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_NodeManager::StaticClass()));
}
