#include "UI/Hall/CNF_CharacterSelectUI.h"
#include "UI/Hall/CNF_CharacterSelectButton.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Core/CNF_GameInstance.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Data/CNF_CharacterDataRow.h"
#include "Data/CNF_RelicDataRow.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

UCNF_CharacterSelectUI::UCNF_CharacterSelectUI(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UDataTable> CharDTFinder(TEXT("/Game/Data/DT_CharacterData"));
	if (CharDTFinder.Succeeded())
	{
		CharacterDataTable = CharDTFinder.Object;
	}

	static ConstructorHelpers::FClassFinder<UCNF_CharacterSelectButton> CharButtonFinder(TEXT("/Game/UI/Hall/WBP_CharacterSelectButton"));
	if (CharButtonFinder.Succeeded())
	{
		CharacterSelectButtonClass = CharButtonFinder.Class;
	}
}

void UCNF_CharacterSelectUI::NativeConstruct()
{
	Super::NativeConstruct();

	bIsEmbarking = false;
	if (Btn_Embark)
	{
		Btn_Embark->SetIsEnabled(true);
	}

	if (!CharacterDataTable)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			CharacterDataTable = GI->GetCharacterDataTable();
		}
	}

	if (UWorld* World = GetWorld())
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
		{
			CurrentlySelectedCharID = GI->SelectedCharacterID;
			CurrentAscensionLevel = GI->AscensionLevel;
		}
	}

	// ─── 2. 승천 난이도 버튼 바인딩 ───────────────────────────────────────────
	if (Btn_AscensionPrev)
	{
		Btn_AscensionPrev->OnClicked.RemoveAll(this);
		Btn_AscensionPrev->OnClicked.AddDynamic(this, &UCNF_CharacterSelectUI::OnAscensionPrevClicked);
	}
	if (Btn_AscensionNext)
	{
		Btn_AscensionNext->OnClicked.RemoveAll(this);
		Btn_AscensionNext->OnClicked.AddDynamic(this, &UCNF_CharacterSelectUI::OnAscensionNextClicked);
	}

	// ─── 3. 하단 뒤로가기 & 출전 버튼 바인딩 ───────────────────────────────────
	if (Btn_Back)
	{
		Btn_Back->OnClicked.RemoveAll(this);
		Btn_Back->OnClicked.AddDynamic(this, &UCNF_CharacterSelectUI::OnBackClicked);
	}
	if (Btn_Embark)
	{
		Btn_Embark->OnClicked.RemoveAll(this);
		Btn_Embark->OnClicked.AddDynamic(this, &UCNF_CharacterSelectUI::OnEmbarkClicked);
	}
	if (Btn_ResetSave)
	{
		Btn_ResetSave->OnClicked.RemoveAll(this);
		Btn_ResetSave->OnClicked.AddDynamic(this, &UCNF_CharacterSelectUI::OnResetSaveClicked);
	}

	// 하단 선택 썸네일 버튼 동적 생성 (DT_CharacterData 행마다 하나씩)
	PopulateCharacterButtons();

	// 초기 UI 갱신
	UpdateSelectedCharacterUI(CurrentlySelectedCharID);
	UpdateAscensionUI();
}

void UCNF_CharacterSelectUI::NativeDestruct()
{
	for (UCNF_CharacterSelectButton* Button : SpawnedCharacterButtons)
	{
		if (Button)
		{
			Button->OnCharacterSelectButtonClicked.RemoveAll(this);
		}
	}
	SpawnedCharacterButtons.Empty();

	if (Btn_AscensionPrev)
	{
		Btn_AscensionPrev->OnClicked.RemoveAll(this);
	}
	if (Btn_AscensionNext)
	{
		Btn_AscensionNext->OnClicked.RemoveAll(this);
	}
	if (Btn_Back)
	{
		Btn_Back->OnClicked.RemoveAll(this);
	}
	if (Btn_Embark)
	{
		Btn_Embark->OnClicked.RemoveAll(this);
	}
	if (Btn_ResetSave)
	{
		Btn_ResetSave->OnClicked.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UCNF_CharacterSelectUI::PopulateCharacterButtons()
{
	if (!CharacterButtonContainer)
	{
		return;
	}

	for (UCNF_CharacterSelectButton* Button : SpawnedCharacterButtons)
	{
		if (Button)
		{
			Button->OnCharacterSelectButtonClicked.RemoveAll(this);
		}
	}
	CharacterButtonContainer->ClearChildren();
	SpawnedCharacterButtons.Empty();

	if (!CharacterDataTable)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			CharacterDataTable = GI->GetCharacterDataTable();
		}
	}

	if (!CharacterDataTable || !CharacterSelectButtonClass)
	{
		return;
	}

	static const FString ContextString(TEXT("CharacterSelectUI_PopulateButtons"));
	for (const FName& RowName : CharacterDataTable->GetRowNames())
	{
		const FCNF_CharacterDataRow* Row = CharacterDataTable->FindRow<FCNF_CharacterDataRow>(RowName, ContextString);
		if (!Row)
		{
			continue;
		}

		UCNF_CharacterSelectButton* Button = CreateWidget<UCNF_CharacterSelectButton>(this, CharacterSelectButtonClass);
		if (!Button)
		{
			continue;
		}

		Button->InitializeButton(RowName, *Row);
		Button->OnCharacterSelectButtonClicked.AddUniqueDynamic(this, &UCNF_CharacterSelectUI::OnCharacterButtonClicked);
		Button->SetSelected(RowName == CurrentlySelectedCharID);

		CharacterButtonContainer->AddChild(Button);
		SpawnedCharacterButtons.Add(Button);
	}
}

void UCNF_CharacterSelectUI::OnCharacterButtonClicked(FName CharacterID)
{
	// 🛡️ 출전 또는 로비 이동 중 캐릭터 재선택 방지 (하이브리드 덱/유물 오염 원천 차단)
	if (bIsEmbarking)
	{
		return;
	}
	UpdateSelectedCharacterUI(CharacterID);
}

void UCNF_CharacterSelectUI::OnAscensionPrevClicked()
{
	if (bIsEmbarking)
	{
		return;
	}
	CurrentAscensionLevel = FMath::Max(0, CurrentAscensionLevel - 1);
	UpdateAscensionUI();
}

void UCNF_CharacterSelectUI::OnAscensionNextClicked()
{
	if (bIsEmbarking)
	{
		return;
	}
	int32 MaxUnlocked = 0;
	if (UWorld* World = GetWorld())
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
		{
			if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
			{
				MaxUnlocked = SaveSub->GetHighestUnlockedAscensionForCharacter(CurrentlySelectedCharID);
			}
		}
	}

	if (CurrentAscensionLevel < MaxUnlocked)
	{
		CurrentAscensionLevel++;
		UpdateAscensionUI();
	}
	else
	{
		UE_LOG(LogCNF, Log, TEXT("[CharacterSelectUI] 캐릭터(%s) 현재 해금된 최고 승천(%d단계) 도달 - 추가 조절 불가"),
			*CurrentlySelectedCharID.ToString(), MaxUnlocked);
	}
}

void UCNF_CharacterSelectUI::OnBackClicked()
{
	if (bIsEmbarking)
	{
		return;
	}
	// 🛡️ 로비 레벨 전환 시작 즉시 플래그 잠금 및 조작 차단 (레벨 전환 경합 방지)
	bIsEmbarking = true;
	if (Btn_Back) Btn_Back->SetIsEnabled(false);
	if (Btn_Embark) Btn_Embark->SetIsEnabled(false);

	if (UWorld* World = GetWorld())
	{
		const FName LevelToLoad = LobbyLevelName.IsNone() ? FName("Lobby") : LobbyLevelName;
		UGameplayStatics::OpenLevel(World, LevelToLoad);
	}
}

void UCNF_CharacterSelectUI::OnResetSaveClicked()
{
	if (bIsEmbarking)
	{
		return;
	}

	if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
	{
		GI->ResetAllProgress();
		UE_LOG(LogCNF, Log, TEXT("[CharacterSelectUI] 세이브 데이터 초기화 버튼 클릭 - 전체 초기화 완료"));

		// 🛡️ UI 내부 캐시 및 렌더링 상태도 즉시 기본값(OA, 승천 0)으로 강제 동기화하여 고승천 덮어쓰기 방어
		CurrentlySelectedCharID = FName("OA");
		CurrentAscensionLevel = 0;
		PopulateCharacterButtons();
		UpdateSelectedCharacterUI(CurrentlySelectedCharID);
		UpdateAscensionUI();
	}
}

void UCNF_CharacterSelectUI::OnEmbarkClicked()
{
	if (bIsEmbarking)
	{
		return;
	}
	bIsEmbarking = true;

	if (Btn_Embark)
	{
		Btn_Embark->SetIsEnabled(false);
	}

	if (UWorld* World = GetWorld())
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
		{
			GI->SelectCharacterID(CurrentlySelectedCharID);
			GI->AscensionLevel = CurrentAscensionLevel;
			GI->CurrentBabelFloor = 1;
			GI->CardRemovalCount = 0;
			GI->CachedShopStock = FCNF_CachedShopStock();
			GI->AcquiredRelicIDs.Empty();
			GI->AcquiredPotionIDs.Empty();
			GI->ActiveTimedRelics.Empty();

			// 데이터테이블에서 스타팅 골드 & 마스터 덱 & 시작 유물 로드
			bool bLoadedFromDT = false;
			if (CharacterDataTable)
			{
				if (const FCNF_CharacterDataRow* Row = CharacterDataTable->FindRow<FCNF_CharacterDataRow>(CurrentlySelectedCharID, TEXT("Embark")))
				{
					GI->PlayerGold = Row->StartingGold;
					GI->PlayerMaxHP = Row->BaseMaxHP > 0 ? (float)Row->BaseMaxHP : 80.0f;
					GI->PlayerCurrentHP = GI->PlayerMaxHP;

					// ⭐️ 캐릭터 데이터테이블에 등록된 StartingRelicID 주입!
					if (!Row->StartingRelicID.IsNone())
					{
						GI->AcquiredRelicIDs.Add(Row->StartingRelicID);
						UE_LOG(LogCNF, Log, TEXT("[CharacterSelectUI] 캐릭터 데이터테이블 시작 유물(%s) 주입 완료!"), *Row->StartingRelicID.ToString());
					}

					if (!Row->StartingDeckCardIDs.IsEmpty())
					{
						GI->MasterDeckCardIDs = Row->StartingDeckCardIDs;
						bLoadedFromDT = true;
					}
				}
			}

			// 폴백 시작 유물 안전장치
			if (GI->AcquiredRelicIDs.IsEmpty())
			{
				FString CharStr = CurrentlySelectedCharID.ToString().ToUpper();
				if (CharStr.Contains(TEXT("OB"))) GI->AcquiredRelicIDs.Add(FName("Relic_RingOfSnake"));
				else if (CharStr.Contains(TEXT("OC"))) GI->AcquiredRelicIDs.Add(FName("Relic_CrackedCore"));
				else GI->AcquiredRelicIDs.Add(FName("Relic_BurningBlood"));
			}

			// 2. 데이터테이블 미배치 또는 덱 비어있을 시 기본 스타팅 덱(SelectDeck(0)) 주입으로 안전 보장!
			if (!bLoadedFromDT || GI->MasterDeckCardIDs.IsEmpty())
			{
				GI->SelectDeck(0);
			}

			// HP 안전장치 (최소 1 이상 보장 및 체력 완충)
			if (GI->PlayerMaxHP <= 0.0f)
			{
				GI->PlayerMaxHP = 80.0f;
			}
			GI->PlayerCurrentHP = GI->PlayerMaxHP;

			GI->SaveSession();

			UE_LOG(LogCNF, Log, TEXT("[CharacterSelectUI] 오르마 탑 등반 시작! 캐릭터=%s, 승천레벨=%d, 골드=%d, 마스터덱=%d장, 시작유물=%d개"),
				*CurrentlySelectedCharID.ToString(), CurrentAscensionLevel, GI->PlayerGold, GI->MasterDeckCardIDs.Num(), GI->AcquiredRelicIDs.Num());

			// 3. 던전 레벨 로드 (DungeonLevelName 에디터 조절 가능, 기본값: "Dungeon")
			const FName LevelToLoad = DungeonLevelName.IsNone() ? FName("Dungeon") : DungeonLevelName;
			UGameplayStatics::OpenLevel(World, LevelToLoad);
		}
	}
}

void UCNF_CharacterSelectUI::UpdateSelectedCharacterUI(FName CharacterID)
{
	CurrentlySelectedCharID = CharacterID;

	for (UCNF_CharacterSelectButton* Button : SpawnedCharacterButtons)
	{
		if (Button)
		{
			Button->SetSelected(Button->GetCharacterID() == CurrentlySelectedCharID);
		}
	}

	if (UWorld* World = GetWorld())
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
		{
			GI->SelectCharacterID(CurrentlySelectedCharID);
		}
	}

	// 1. 데이터테이블(DT_CharacterData)에서 동적 정보 로드 시도
	if (!CharacterDataTable)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			CharacterDataTable = GI->GetCharacterDataTable();
		}
	}

	if (CharacterDataTable)
	{
		if (const FCNF_CharacterDataRow* Row = CharacterDataTable->FindRow<FCNF_CharacterDataRow>(CharacterID, TEXT("UpdateCharUI")))
		{
			if (Text_CharacterName) Text_CharacterName->SetText(Row->CharacterName);
			if (Text_CharacterDescription)
			{
				FString CleanDesc = Row->Description.ToString().Replace(TEXT("\\n"), TEXT("\n"));
				Text_CharacterDescription->SetText(FText::FromString(CleanDesc));
			}
			if (Text_MaxHP) Text_MaxHP->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), Row->BaseMaxHP, Row->BaseMaxHP)));
			if (Text_StartingGold) Text_StartingGold->SetText(FText::FromString(FString::Printf(TEXT("%d"), Row->StartingGold)));

			// ⭐️ 유물 데이터 테이블 (DT_RelicData) 동적 연동하여 시작 유물 명칭, 설명, 아이콘 렌더링!
			UDataTable* RelicDT = nullptr;
			if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
			{
				RelicDT = GI->GetRelicDataTable();
			}
			const FCNF_RelicDataRow* RelicRow = (RelicDT && !Row->StartingRelicID.IsNone()) ? RelicDT->FindRow<FCNF_RelicDataRow>(Row->StartingRelicID, TEXT("SelectUI")) : nullptr;

			if (Text_StartingRelicName)
			{
				FText RelicNameStr = (!Row->StartingRelicName.IsEmpty()) ? Row->StartingRelicName : (RelicRow ? RelicRow->RelicName : FText::FromName(Row->StartingRelicID));
				Text_StartingRelicName->SetText(RelicNameStr);
			}

			if (Text_StartingRelicDescription)
			{
				FText RelicDescStr = (!Row->StartingRelicDescription.IsEmpty()) ? Row->StartingRelicDescription : (RelicRow ? RelicRow->Description : FText::GetEmpty());
				FString CleanRelicDesc = RelicDescStr.ToString().Replace(TEXT("\\n"), TEXT("\n"));
				Text_StartingRelicDescription->SetText(FText::FromString(CleanRelicDesc));
			}

			if (Image_StartingRelicIcon)
			{
				if (RelicRow && !RelicRow->RelicIcon.IsNull())
				{
					if (UTexture2D* RelicTex = RelicRow->RelicIcon.LoadSynchronous())
					{
						Image_StartingRelicIcon->SetBrushFromTexture(RelicTex, false);
						Image_StartingRelicIcon->SetDesiredSizeOverride(FVector2D(64.0f, 64.0f));
						Image_StartingRelicIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
					}
					else
					{
						Image_StartingRelicIcon->SetVisibility(ESlateVisibility::Collapsed);
					}
				}
				else
				{
					Image_StartingRelicIcon->SetVisibility(ESlateVisibility::Collapsed);
				}
			}

			if (Image_CharacterArtwork && !Row->FullArtworkTexture.IsNull())
			{
				if (UTexture2D* ArtTex = Row->FullArtworkTexture.LoadSynchronous())
				{
					// 🎨 bMatchSize = true 로 지정하여 강제 늘림 없이 일러스트 원본 해상도 비율 그대로 렌더링!
					Image_CharacterArtwork->SetBrushFromTexture(ArtTex, true);
				}
			}
			return;
		}
	}

	// 2. 데이터테이블 미배치 시 C++ 하드코딩 폴백
	FString CharStr = CharacterID.ToString().ToUpper();
	if (CharStr.Contains(TEXT("OA")))
	{
		if (Text_CharacterName) Text_CharacterName->SetText(CNFLOC("Char.OA.Name", "아이언클래드 (요원 A)"));
		if (Text_CharacterDescription) Text_CharacterDescription->SetText(CNFLOC("Char.OA.Desc", "아이언클래드의 마지막 전사입니다.\n자신의 의지와는 관계없이 검과 불꽃으로 적들을 짓밟습니다."));
		if (Text_MaxHP) Text_MaxHP->SetText(FText::FromString(TEXT("80 / 80")));
		if (Text_StartingGold) Text_StartingGold->SetText(FText::FromString(TEXT("99")));
		if (Text_StartingRelicName) Text_StartingRelicName->SetText(CNFLOC("Char.OA.RelicName", "🔥 불타는 혈액"));
		if (Text_StartingRelicDescription) Text_StartingRelicDescription->SetText(CNFLOC("Char.OA.RelicDesc", "매 전투 종료 시, 체력을 6 회복합니다."));
	}
	else if (CharStr.Contains(TEXT("OB")))
	{
		if (Text_CharacterName) Text_CharacterName->SetText(CNFLOC("Char.OB.Name", "사일런트 (요원 B)"));
		if (Text_CharacterDescription) Text_CharacterDescription->SetText(CNFLOC("Char.OB.Desc", "안개 속에서 암습하는 헌터입니다.\n독소와 신속한 단검 연타로 적을 서서히 잠식시킵니다."));
		if (Text_MaxHP) Text_MaxHP->SetText(FText::FromString(TEXT("70 / 70")));
		if (Text_StartingGold) Text_StartingGold->SetText(FText::FromString(TEXT("99")));
		if (Text_StartingRelicName) Text_StartingRelicName->SetText(CNFLOC("Char.OB.RelicName", "🐍 뱀의 반지"));
		if (Text_StartingRelicDescription) Text_StartingRelicDescription->SetText(CNFLOC("Char.OB.RelicDesc", "첫 턴 시작 시, 카드를 2장 추가로 드로우합니다."));
	}
	else if (CharStr.Contains(TEXT("OC")))
	{
		if (Text_CharacterName) Text_CharacterName->SetText(CNFLOC("Char.OC.Name", "디펙트 (요원 C)"));
		if (Text_CharacterDescription) Text_CharacterDescription->SetText(CNFLOC("Char.OC.Desc", "자아를 얻은 고대 전투 메카닉입니다.\n전기 및 서리 슬롯 오브를 생성하고 방출하여 전장을 지배합니다."));
		if (Text_MaxHP) Text_MaxHP->SetText(FText::FromString(TEXT("75 / 75")));
		if (Text_StartingGold) Text_StartingGold->SetText(FText::FromString(TEXT("99")));
		if (Text_StartingRelicName) Text_StartingRelicName->SetText(CNFLOC("Char.OC.RelicName", "🔮 크랙드 코어"));
		if (Text_StartingRelicDescription) Text_StartingRelicDescription->SetText(CNFLOC("Char.OC.RelicDesc", "전투 시작 시, 전기 구체 오브 1개를 즉시 생합성합니다."));
	}
}

void UCNF_CharacterSelectUI::OnLanguageRefreshed_Implementation()
{
	// 언어 전환 시 현재 선택된 캐릭터/승천 정보를 저장된 상태 그대로 다시 그린다.
	UpdateSelectedCharacterUI(CurrentlySelectedCharID);
	UpdateAscensionUI();
}

void UCNF_CharacterSelectUI::UpdateAscensionUI()
{
	int32 MaxUnlocked = 0;
	if (UWorld* World = GetWorld())
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
		{
			if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
			{
				MaxUnlocked = SaveSub->GetHighestUnlockedAscensionForCharacter(CurrentlySelectedCharID);
			}
		}
	}

	// 1. 해당 캐릭터로 클리어한 기록이 아예 없는 경우(MaxUnlocked == 0): 승천 바 전체 숨김!
	if (MaxUnlocked == 0)
	{
		CurrentAscensionLevel = 0;
		if (Widget_AscensionContainer) Widget_AscensionContainer->SetVisibility(ESlateVisibility::Collapsed);
		if (Btn_AscensionPrev)         Btn_AscensionPrev->SetVisibility(ESlateVisibility::Collapsed);
		if (Btn_AscensionNext)         Btn_AscensionNext->SetVisibility(ESlateVisibility::Collapsed);
		if (Text_AscensionLevel)       Text_AscensionLevel->SetVisibility(ESlateVisibility::Collapsed);
		if (Text_AscensionDescription) Text_AscensionDescription->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	// 2. 클리어 기록이 있어 승천이 해금된 경우: 승천 바 및 텍스트 표출!
	if (Widget_AscensionContainer) Widget_AscensionContainer->SetVisibility(ESlateVisibility::Visible);
	if (Text_AscensionLevel)       Text_AscensionLevel->SetVisibility(ESlateVisibility::Visible);
	if (Text_AscensionDescription) Text_AscensionDescription->SetVisibility(ESlateVisibility::Visible);

	CurrentAscensionLevel = FMath::Clamp(CurrentAscensionLevel, 0, MaxUnlocked);

	// 3. 좌측 감소 화살표 (Btn_AscensionPrev): 0단계이면 숨김!
	if (Btn_AscensionPrev)
	{
		const ESlateVisibility PrevVis = (CurrentAscensionLevel > 0) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
		Btn_AscensionPrev->SetVisibility(PrevVis);
	}

	// 4. 우측 증가 화살표 (Btn_AscensionNext): 현재 최고 해금 레벨(MaxUnlocked)이면 숨김!
	if (Btn_AscensionNext)
	{
		const ESlateVisibility NextVis = (CurrentAscensionLevel < MaxUnlocked) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
		Btn_AscensionNext->SetVisibility(NextVis);
	}

	if (Text_AscensionLevel)
	{
		Text_AscensionLevel->SetText(FText::AsNumber(CurrentAscensionLevel));
	}
	if (Text_AscensionDescription)
	{
		if (CurrentAscensionLevel == 0)
		{
			Text_AscensionDescription->SetText(FText::Format(CNFLOC("UI.Char.AscNormalFmt", "일반 난이도: 바벨탑의 표준 시련 (해금된 최고 승천: {0}단계)"), FText::AsNumber(MaxUnlocked)));
		}
		else
		{
			Text_AscensionDescription->SetText(FText::Format(CNFLOC("UI.Char.AscLevelFmt", "승천 {0}단계: 몬스터 강인함 보정 부여 (최대 해금: {1}단계)"), FText::AsNumber(CurrentAscensionLevel), FText::AsNumber(MaxUnlocked)));
		}
	}
}
