// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_GameInstance.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Subsystem/CNF_UISFXSubsystem.h"
#include "Data/CNF_MonsterDataRow.h"
#include "Data/CNF_CharacterDataRow.h"
#include "AnimSequences/PaperZDAnimSequence.h"
#include "PaperFlipbook.h"
#include "Sound/SoundBase.h"
#include "Blueprint/UserWidget.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "GameFramework/PlayerController.h"
#include "CodeNeonForge.h"

// ─────────────────────────────────────────────────────────────────────────────
// Init
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::Init()
{
	Super::Init();

	const UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>();
	const UCNF_SaveGame* SaveData = SaveSub ? SaveSub->CurrentSaveData : nullptr;
	const bool bResumeSavedRun = SaveData && SaveData->bHasSavedRun && (SaveData->SavedPlayerHealth > 0.0f);
	if (SaveData && SaveData->bHasSavedRun && SaveData->SavedPlayerHealth <= 0.0f)
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameInstance] Init: 저장된 런의 체력이 0 이하(사망 상태)이므로 런 체크포인트를 초기화합니다."));
		if (UCNF_SaveGameSubsystem* MutableSaveSub = const_cast<UCNF_SaveGameSubsystem*>(SaveSub))
		{
			MutableSaveSub->ClearRunProgress();
		}
	}

	if (bResumeSavedRun)
	{
		// 이전에 "저장 후 Hall 복귀"로 남겨둔 진행 중인 런을 그대로 이어서 시작
		CurrentBabelFloor  = SaveData->SavedBabelFloor;
		AscensionLevel     = SaveData->SavedAscensionLevel;
		PlayerGold         = SaveData->SavedGold;
		MasterDeckCardIDs  = SaveData->SavedMasterDeckCardIDs;
		AcquiredRelicIDs   = SaveData->SavedAcquiredRelicIDs;
		AcquiredPotionIDs  = SaveData->SavedAcquiredPotionIDs;
		SelectedDeckIndex  = SaveData->SavedSelectedDeckIndex;
		SelectedCharacterID = !SaveData->SavedSelectedCharacterID.IsNone() ? SaveData->SavedSelectedCharacterID : FName("OA");
		bHasExplicitCharacterSelection = !SaveData->SavedSelectedCharacterID.IsNone();
		ActiveTimedRelics  = SaveData->SavedActiveTimedRelics;

		if (SaveData->SavedPlayerMaxHealth > 0.0f)
		{
			PlayerMaxHP = SaveData->SavedPlayerMaxHealth;
			PlayerCurrentHP = FMath::Clamp(SaveData->SavedPlayerHealth, 0.0f, PlayerMaxHP);
		}

		UE_LOG(LogCNF, Log, TEXT("[GameInstance] Init: 저장된 런 이어서 시작 (BabelFloor=%d, Char=%s, Gold=%d, Potions=%d, HP=%.0f/%.0f)"),
			CurrentBabelFloor, *SelectedCharacterID.ToString(), PlayerGold, AcquiredPotionIDs.Num(), PlayerCurrentHP, PlayerMaxHP);
	}
	else
	{
		// 게임 론칭 시 기본 회차 세션 초기화
		CurrentBabelFloor = 1;
		AscensionLevel    = 0;
		PlayerGold        = 100;
		MasterDeckCardIDs.Empty();
		AcquiredRelicIDs.Empty();
		AcquiredPotionIDs.Empty();
		ActiveTimedRelics.Empty();
	}

	UE_LOG(LogCNF, Log, TEXT("[GameInstance] Init: DeckList=%d개"), DeckList.Num());

	if (DeckList.IsEmpty())
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameInstance] Init: DeckList가 비어있음 - BP_GameInstance에서 덱을 설정했는지 확인"));
	}
	else if (!bResumeSavedRun)
	{
		// 새 회차인 경우에만 기본 0번 스타팅 덱 선택 주입 (저장된 런은 MasterDeckCardIDs 를 그대로 유지)
		SelectDeck(0);
	}

	// 씬 전환/전투 돌입 시 프레임 드랍(Hitch)을 방지하기 위해 공용 핵심 에셋을 백그라운드 사전 워밍업
	PreloadCommonGameAssets();

	// 저장된 언어(en/ja)를 최초 적용. DataTable 캐시가 채워진 뒤 호출되어야 in-place 교체가 유효.
	if (UCNF_LocSubsystem* LocSub = GetSubsystem<UCNF_LocSubsystem>())
	{
		LocSub->ApplyStartupLanguage();
	}
}

void UCNF_GameInstance::CNFLang(const FString& Culture)
{
	if (UCNF_LocSubsystem* LocSub = GetSubsystem<UCNF_LocSubsystem>())
	{
		LocSub->SetLanguage(Culture);
		UE_LOG(LogCNF, Log, TEXT("[GameInstance] CNFLang -> %s"), *Culture);
	}
}

void UCNF_GameInstance::CNFLocExport()
{
	if (UCNF_LocSubsystem* LocSub = GetSubsystem<UCNF_LocSubsystem>())
	{
		LocSub->ExportTemplate();
	}
}

UCNF_GameInstance* UCNF_GameInstance::Get(const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? Cast<UCNF_GameInstance>(World->GetGameInstance()) : nullptr;
}

void UCNF_GameInstance::SelectCharacterID(FName InCharID)
{
	SelectedCharacterID = InCharID.IsNone() ? FName("OA") : InCharID;

	// 1. 데이터테이블(DT_CharacterData)에서 체력 정보 로드 시도 (캐시 우선 참조)
	UDataTable* CharDT = CharacterDataTable ? CharacterDataTable.Get() : Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_CharacterData")));
	if (CharDT)
	{
		if (const FCNF_CharacterDataRow* Row = CharDT->FindRow<FCNF_CharacterDataRow>(SelectedCharacterID, TEXT("SelectCharHP")))
		{
			PlayerMaxHP = (float)Row->BaseMaxHP;
			PlayerCurrentHP = PlayerMaxHP;
			UE_LOG(LogCNF, Log, TEXT("[GameInstance] 캐릭터 데이터테이블에서 HP 설정: %s -> %.0f HP"), *SelectedCharacterID.ToString(), PlayerMaxHP);
			return;
		}
	}

	// 2. 데이터테이블 미배치 시 캐릭터별 기본 HP 폴백 설정
	FString CharStr = SelectedCharacterID.ToString().ToUpper();
	if (CharStr.Contains(TEXT("OB")))
	{
		PlayerMaxHP = 70.0f; // 요원 B (사일런트)
	}
	else if (CharStr.Contains(TEXT("OC")))
	{
		PlayerMaxHP = 75.0f; // 요원 C (디펙트)
	}
	else
	{
		PlayerMaxHP = 80.0f; // 요원 A (아이언클래드)
	}
	PlayerCurrentHP = PlayerMaxHP;

	UE_LOG(LogCNF, Log, TEXT("[GameInstance] 캐릭터 선택 변경 완료: %s (MaxHP=%.0f)"), *SelectedCharacterID.ToString(), PlayerMaxHP);
}

// ─────────────────────────────────────────────────────────────────────────────
// ResetSession
// ─────────────────────────────────────────────────────────────────────────────
bool UCNF_GameInstance::SelectDeck(int32 DeckIndex)
{
	if (!DeckList.IsValidIndex(DeckIndex))
	{
		UE_LOG(LogCNF, Warning, TEXT("[GameInstance] SelectDeck(%d) 실패: 유효하지 않은 인덱스 (DeckList=%d개)"), DeckIndex, DeckList.Num());
		return false;
	}

	SelectedDeckIndex = DeckIndex;

	MasterDeckCardIDs.Empty();
	for (const FDataTableRowHandle& Handle : DeckList[DeckIndex].CardHandles)
	{
		if (!Handle.RowName.IsNone())
		{
			MasterDeckCardIDs.Add(Handle.RowName);
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[GameInstance] SelectDeck(%d) 성공: 덱명=%s, 카드=%d장"),
		DeckIndex, *DeckList[DeckIndex].DeckName.ToString(), MasterDeckCardIDs.Num());
	return true;
}

void UCNF_GameInstance::SaveCurrentDeckAsNewPreset(FName NewDeckName)
{
	if (MasterDeckCardIDs.IsEmpty())
	{
		return;
	}

	// 원본 덱의 첫 핸들에서 DataTable 참조 복사 (TObjectPtr 간 직접 대입으로 const 변환 없음)
	const FDataTableRowHandle* SourceHandle = nullptr;
	if (DeckList.IsValidIndex(SelectedDeckIndex) && !DeckList[SelectedDeckIndex].CardHandles.IsEmpty())
	{
		SourceHandle = &DeckList[SelectedDeckIndex].CardHandles[0];
	}

	FCNF_DeckSaveData NewPreset;
	NewPreset.DeckName = NewDeckName;

	for (const FName& CardID : MasterDeckCardIDs)
	{
		FDataTableRowHandle Handle;
		Handle.RowName = CardID;
		if (SourceHandle)
		{
			Handle.DataTable = SourceHandle->DataTable;
		}
		NewPreset.CardHandles.Add(Handle);
	}

	DeckList.Add(NewPreset);
}

void UCNF_GameInstance::AddCardToDeck(FName CardID)
{
	if (!CardID.IsNone())
	{
		MasterDeckCardIDs.Add(CardID);

		// 아카식 도감(Codex) 자동 해금 연동
		if (UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>())
		{
			SaveSub->UnlockCodexItem(CardID, FName(TEXT("Card")));
		}

		SaveSession();
	}
}

bool UCNF_GameInstance::TrySpendGold(int32 Amount, bool bPlaySound)
{
	if (Amount <= 0)
	{
		return true;
	}

	if (PlayerGold < Amount)
	{
		return false;
	}

	PlayerGold = FMath::Max(0, PlayerGold - Amount);
	UE_LOG(LogCNF, Log, TEXT("[GameInstance] 골드 차감: -%dG (잔액: %dG)"), Amount, PlayerGold);

	if (bPlaySound)
	{
		if (UCNF_UISFXSubsystem* SFXSubsystem = GetSubsystem<UCNF_UISFXSubsystem>())
		{
			SFXSubsystem->PlayUISFX(ECNF_UISFXType::GoldChanged);
		}
	}
	return true;
}

void UCNF_GameInstance::AddGold(int32 Delta, bool bPlaySound)
{
	if (Delta == 0)
	{
		return;
	}

	PlayerGold = FMath::Max(0, PlayerGold + Delta);
	UE_LOG(LogCNF, Log, TEXT("[GameInstance] 골드 %s: %+dG (잔액: %dG)"), Delta > 0 ? TEXT("증가") : TEXT("감소"), Delta, PlayerGold);

	if (bPlaySound)
	{
		if (UCNF_UISFXSubsystem* SFXSubsystem = GetSubsystem<UCNF_UISFXSubsystem>())
		{
			SFXSubsystem->PlayUISFX(ECNF_UISFXType::GoldChanged);
		}
	}
}

void UCNF_GameInstance::ResetSession()
{
	UE_LOG(LogCNF, Log, TEXT("[GameInstance] ResetSession: 세션 초기화 (BabelFloor=%d, Gold=%d)"), CurrentBabelFloor, PlayerGold);

	// 플레이어 사망 시 회차 초기화. AscensionLevel 은 해금 상태이므로 유지.
	CurrentBabelFloor = 1;
	PlayerGold        = 100;
	CardRemovalCount  = 0;
	MasterDeckCardIDs.Empty();
	AcquiredRelicIDs.Empty();
	AcquiredPotionIDs.Empty();
	ActiveTimedRelics.Empty();
	CachedShopStock = FCNF_CachedShopStock();

	// 사망 후 스타팅 덱(0번) 재선택 주입
	if (!DeckList.IsEmpty())
	{
		SelectDeck(0);
	}

	// 💖 런 초기화 시 플레이어 최대 체력을 캐릭터 기본 최대 체력으로 완전 복원 (시한부 성유물 제물 감소분 누적 영구 결함 방어)
	float BaseHP = 80.0f;
	if (CharacterDataTable)
	{
		if (const FCNF_CharacterDataRow* Row = CharacterDataTable->FindRow<FCNF_CharacterDataRow>(SelectedCharacterID, TEXT("ResetSession")))
		{
			BaseHP = Row->BaseMaxHP > 0 ? static_cast<float>(Row->BaseMaxHP) : 80.0f;
		}
	}
	PlayerMaxHP = BaseHP;
	PlayerCurrentHP = PlayerMaxHP;

	// 사망은 진행 중이던 런 체크포인트를 무효화한다 (ClearRunProgress 내부에서 세이브 파일 플러시 완료)
	if (UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>())
	{
		SaveSub->ClearRunProgress();
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// SaveSession
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::SaveSession()
{
	if (UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>())
	{
		SaveSub->UpdateHighestRecord(CurrentBabelFloor, 0, AscensionLevel);
		if (CurrentBabelFloor > 0 || SaveSub->HasSavedRun())
		{
			SaveRunProgress();
		}
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// SaveRunProgress
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::SaveRunProgress()
{
	if (UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>())
	{
		if (const UWorld* World = GetWorld())
		{
			if (const APlayerController* PC = World->GetFirstPlayerController())
			{
				if (const APawn* Pawn = PC->GetPawn())
				{
					if (const UAbilitySystemComponent* ASC = Pawn->FindComponentByClass<UAbilitySystemComponent>())
					{
						const float CurHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
						const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
						if (MaxHP > 0.0f)
						{
							PlayerCurrentHP = FMath::Clamp(CurHP, 0.0f, MaxHP);
							PlayerMaxHP = MaxHP;
						}
					}
				}
			}
		}

		SaveSub->UpdateHighestRecord(CurrentBabelFloor, 0, AscensionLevel);
		SaveSub->SaveRunProgress(CurrentBabelFloor, AscensionLevel, PlayerGold, MasterDeckCardIDs, AcquiredRelicIDs, AcquiredPotionIDs, SelectedDeckIndex, PlayerCurrentHP, PlayerMaxHP, SelectedCharacterID, ActiveTimedRelics);

		UE_LOG(LogCNF, Log, TEXT("[GameInstance] SaveRunProgress: BabelFloor=%d, Character=%s 저장 완료 (Potions=%d, HP=%.0f/%.0f)"), CurrentBabelFloor, *SelectedCharacterID.ToString(), AcquiredPotionIDs.Num(), PlayerCurrentHP, PlayerMaxHP);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// LoadSession
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::LoadSession()
{
	UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>();
	if (!SaveSub)
	{
		return;
	}

	if (!SaveSub->CurrentSaveData)
	{
		SaveSub->LoadGameFromSlot();
	}

	const UCNF_SaveGame* SaveData = SaveSub->CurrentSaveData;
	if (SaveData && SaveData->bHasSavedRun && (SaveData->SavedPlayerHealth > 0.0f))
	{
		CurrentBabelFloor   = SaveData->SavedBabelFloor;
		AscensionLevel      = SaveData->SavedAscensionLevel;
		PlayerGold          = SaveData->SavedGold;
		MasterDeckCardIDs   = SaveData->SavedMasterDeckCardIDs;
		AcquiredRelicIDs    = SaveData->SavedAcquiredRelicIDs;
		AcquiredPotionIDs   = SaveData->SavedAcquiredPotionIDs;
		SelectedDeckIndex   = SaveData->SavedSelectedDeckIndex;
		SelectedCharacterID = !SaveData->SavedSelectedCharacterID.IsNone() ? SaveData->SavedSelectedCharacterID : FName("OA");
		bHasExplicitCharacterSelection = !SaveData->SavedSelectedCharacterID.IsNone();
		ActiveTimedRelics   = SaveData->SavedActiveTimedRelics;

		if (SaveData->SavedPlayerMaxHealth > 0.0f)
		{
			PlayerMaxHP = SaveData->SavedPlayerMaxHealth;
			PlayerCurrentHP = FMath::Clamp(SaveData->SavedPlayerHealth, 0.0f, PlayerMaxHP);
		}

		UE_LOG(LogCNF, Log, TEXT("[GameInstance] LoadSession 완료: 런 체크포인트 복원 (Floor=%d, Gold=%d, HP=%.0f/%.0f)"),
			CurrentBabelFloor, PlayerGold, PlayerCurrentHP, PlayerMaxHP);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// ResetAllProgress
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::ResetAllProgress()
{
	UE_LOG(LogCNF, Log, TEXT("[GameInstance] ResetAllProgress: 세이브 파일 및 현재 세션 전체 초기화"));

	if (UCNF_SaveGameSubsystem* SaveSub = GetSubsystem<UCNF_SaveGameSubsystem>())
	{
		SaveSub->ResetSaveData();
	}

	CurrentBabelFloor = 1;
	AscensionLevel    = 0;
	PlayerGold        = 100;
	CardRemovalCount  = 0;
	// 세이브 전체 초기화 시, 캐릭터 선택도 "아직 아무도 고르지 않은" 상태로 되돌려서 캐릭터 선택
	// 화면이 DT_CharacterData의 실제 첫 번째 행을 다시 기본 선택으로 보여주도록 한다.
	bHasExplicitCharacterSelection = false;
	MasterDeckCardIDs.Empty();
	AcquiredRelicIDs.Empty();
	AcquiredPotionIDs.Empty();
	ActiveTimedRelics.Empty();
	CachedShopStock = FCNF_CachedShopStock();

	if (!DeckList.IsEmpty())
	{
		SelectDeck(0);
	}

	// 💖 전체 진행도 초기화 시 플레이어 체력을 기본 캐릭터 테이블 최대 체력으로 완전 복구
	float BaseHP = 80.0f;
	if (CharacterDataTable)
	{
		if (const FCNF_CharacterDataRow* Row = CharacterDataTable->FindRow<FCNF_CharacterDataRow>(SelectedCharacterID, TEXT("ResetAllProgress")))
		{
			BaseHP = Row->BaseMaxHP > 0 ? static_cast<float>(Row->BaseMaxHP) : 80.0f;
		}
	}
	PlayerMaxHP = BaseHP;
	PlayerCurrentHP = PlayerMaxHP;
}

// ─────────────────────────────────────────────────────────────────────────────
// PreloadCommonGameAssets
// ─────────────────────────────────────────────────────────────────────────────
void UCNF_GameInstance::PreloadCommonGameAssets()
{
	PreloadedPermanentAssets.Empty();

	// 1. 핵심 데이터테이블 사전 로드 및 멤버 변수 캐싱 (StaticLoadObject 중복 호출 방지)
	auto PreloadAndCacheDT = [this](TObjectPtr<UDataTable>& OutDT, const TCHAR* Path)
	{
		if (!OutDT)
		{
			OutDT = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, Path));
		}
		if (OutDT)
		{
			PreloadedPermanentAssets.Add(OutDT);
		}
	};

	PreloadAndCacheDT(CardDataTable, TEXT("/Game/Data/DT_CardData"));
	PreloadAndCacheDT(RelicDataTable, TEXT("/Game/Data/DT_RelicData"));
	PreloadAndCacheDT(MonsterDataTable, TEXT("/Game/Data/DT_MonsterData"));
	PreloadAndCacheDT(PotionDataTable, TEXT("/Game/Data/DT_PotionData"));
	PreloadAndCacheDT(BattleDataTable, TEXT("/Game/Data/DT_BattleData"));
	PreloadAndCacheDT(EventDataTable, TEXT("/Game/Data/DT_EventData"));
	PreloadAndCacheDT(DialogueDataTable, TEXT("/Game/Data/DT_DialogueData"));
	PreloadAndCacheDT(EnchantmentDataTable, TEXT("/Game/Data/DT_EnchantmentData"));
	PreloadAndCacheDT(CharacterDataTable, TEXT("/Game/Data/DT_CharacterData"));

	// 2. 던전/상점 UI 클래스 사전 로드 (팝업 시 프레임 드랍 100% 차단)
	const TCHAR* UIClassPaths[] = {
		TEXT("/Game/UI/WBP_CardWidget.WBP_CardWidget_C"),
		TEXT("/Game/UI/Dungeon/WBP_CardListPopupUI.WBP_CardListPopupUI_C"),
		TEXT("/Game/UI/Dungeon/WBP_CardRemovalModal.WBP_CardRemovalModal_C")
	};

	for (const TCHAR* UIPath : UIClassPaths)
	{
		if (UObject* LoadedUIClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, UIPath))
		{
			PreloadedPermanentAssets.Add(LoadedUIClass);
		}
	}

	// 3. 몬스터 PaperZD 스프라이트(Idle/Attack/Hit/Death) 사전 워밍업 (런 중 스폰/모션 전환 히치 방지)
	if (MonsterDataTable)
	{
		for (const FName& RowName : MonsterDataTable->GetRowNames())
		{
			if (const FCNF_MonsterDataRow* Row = MonsterDataTable->FindRow<FCNF_MonsterDataRow>(RowName, TEXT("Preload")))
			{
				auto PreloadSoftAsset = [this](const auto& SoftPtr)
				{
					if (!SoftPtr.IsNull())
					{
						if (UObject* LoadedAsset = SoftPtr.LoadSynchronous())
						{
							PreloadedPermanentAssets.Add(LoadedAsset);
						}
					}
				};

				PreloadSoftAsset(Row->IdleSequence);
				PreloadSoftAsset(Row->AttackSequence);
				PreloadSoftAsset(Row->BuffSequence);
				PreloadSoftAsset(Row->HitSequence);
				PreloadSoftAsset(Row->DeathFlipbook);
				PreloadSoftAsset(Row->DeathSFX);
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[GameInstance] 공용 핵심 에셋 %d개 사전 워밍업(Preload) 완료 - 레벨 전환/전투 렉 방지"),
		PreloadedPermanentAssets.Num());
}
