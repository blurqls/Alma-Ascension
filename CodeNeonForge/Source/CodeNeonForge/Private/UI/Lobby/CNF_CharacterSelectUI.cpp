#include "UI/Lobby/CNF_CharacterSelectUI.h"
#include "Core/CNF_GameInstance.h"
#include "Data/CNF_CharacterDataRow.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DataTable.h"
#include "CodeNeonForge.h"

void UCNF_CharacterSelectUI::NativeConstruct()
{
	Super::NativeConstruct();

	if (!CharacterDataTable)
	{
		CharacterDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_CharacterData")));
	}

	if (UWorld* World = GetWorld())
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
		{
			CurrentlySelectedCharID = GI->SelectedCharacterID;
			CurrentAscensionLevel = GI->AscensionLevel;
		}
	}

	// ─── 1. 캐릭터 선택 썸네일 버튼 이벤트 바인딩 ──────────────────────────────────
	if (Btn_Char_OA)
	{
		Btn_Char_OA->OnClicked.RemoveAll(this);
		Btn_Char_OA->OnClicked.AddDynamic(this, &UCNF_CharacterSelectUI::OnCharOAClicked);
	}
	if (Btn_Char_OB)
	{
		Btn_Char_OB->OnClicked.RemoveAll(this);
		Btn_Char_OB->OnClicked.AddDynamic(this, &UCNF_CharacterSelectUI::OnCharOBClicked);
	}
	if (Btn_Char_OC)
	{
		Btn_Char_OC->OnClicked.RemoveAll(this);
		Btn_Char_OC->OnClicked.AddDynamic(this, &UCNF_CharacterSelectUI::OnCharOCClicked);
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

	// 초기 UI 갱신
	UpdateSelectedCharacterUI(CurrentlySelectedCharID);
	UpdateAscensionUI();
}

void UCNF_CharacterSelectUI::OnCharOAClicked()
{
	UpdateSelectedCharacterUI(FName("OA"));
}

void UCNF_CharacterSelectUI::OnCharOBClicked()
{
	UpdateSelectedCharacterUI(FName("OB"));
}

void UCNF_CharacterSelectUI::OnCharOCClicked()
{
	UpdateSelectedCharacterUI(FName("OC"));
}

void UCNF_CharacterSelectUI::OnAscensionPrevClicked()
{
	CurrentAscensionLevel = FMath::Max(0, CurrentAscensionLevel - 1);
	UpdateAscensionUI();
}

void UCNF_CharacterSelectUI::OnAscensionNextClicked()
{
	CurrentAscensionLevel = FMath::Min(20, CurrentAscensionLevel + 1);
	UpdateAscensionUI();
}

void UCNF_CharacterSelectUI::OnBackClicked()
{
	SetVisibility(ESlateVisibility::Collapsed);
}

void UCNF_CharacterSelectUI::OnEmbarkClicked()
{
	if (UWorld* World = GetWorld())
	{
		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
		{
			GI->SelectCharacterID(CurrentlySelectedCharID);
			GI->AscensionLevel = CurrentAscensionLevel;
			GI->CurrentBabelFloor = 1;

			// 데이터테이블에서 스타팅 골드 & 마스터 덱 로드
			if (CharacterDataTable)
			{
				if (const FCNF_CharacterDataRow* Row = CharacterDataTable->FindRow<FCNF_CharacterDataRow>(CurrentlySelectedCharID, TEXT("Embark")))
				{
					GI->PlayerGold = Row->StartingGold;
					if (!Row->StartingDeckCardIDs.IsEmpty())
					{
						GI->MasterDeckCardIDs = Row->StartingDeckCardIDs;
					}
				}
			}

			GI->SaveSession();

			UE_LOG(LogCNF, Log, TEXT("[CharacterSelectUI] 오르마 탑 등반 시작! 캐릭터=%s, 승천레벨=%d, 골드=%d"),
				*CurrentlySelectedCharID.ToString(), CurrentAscensionLevel, GI->PlayerGold);

			// 던전 레벨 로드 (Dungeon Map/Battle Level)
			UGameplayStatics::OpenLevel(World, FName("L_DungeonMap"));
		}
	}
}

void UCNF_CharacterSelectUI::UpdateSelectedCharacterUI(FName CharacterID)
{
	CurrentlySelectedCharID = CharacterID;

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
		CharacterDataTable = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_CharacterData")));
	}

	if (CharacterDataTable)
	{
		if (const FCNF_CharacterDataRow* Row = CharacterDataTable->FindRow<FCNF_CharacterDataRow>(CharacterID, TEXT("UpdateCharUI")))
		{
			if (Text_CharacterName) Text_CharacterName->SetText(Row->CharacterName);
			if (Text_CharacterDescription) Text_CharacterDescription->SetText(Row->Description);
			if (Text_MaxHP) Text_MaxHP->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), Row->BaseMaxHP, Row->BaseMaxHP)));
			if (Text_StartingGold) Text_StartingGold->SetText(FText::FromString(FString::Printf(TEXT("%d"), Row->StartingGold)));
			if (Text_StartingRelicName) Text_StartingRelicName->SetText(Row->StartingRelicName);
			if (Text_StartingRelicDescription) Text_StartingRelicDescription->SetText(Row->StartingRelicDescription);

			if (Image_CharacterArtwork && !Row->FullArtworkTexture.IsNull())
			{
				if (UTexture2D* ArtTex = Row->FullArtworkTexture.LoadSynchronous())
				{
					Image_CharacterArtwork->SetBrushFromTexture(ArtTex);
				}
			}
			return;
		}
	}

	// 2. 데이터테이블 미배치 시 C++ 하드코딩 폴백
	FString CharStr = CharacterID.ToString().ToUpper();
	if (CharStr.Contains(TEXT("OA")))
	{
		if (Text_CharacterName) Text_CharacterName->SetText(FText::FromString(TEXT("아이언클래드 (요원 A)")));
		if (Text_CharacterDescription) Text_CharacterDescription->SetText(FText::FromString(TEXT("아이언클래드의 마지막 전사입니다.\n자신의 의지와는 관계없이 검과 불꽃으로 적들을 짓밟습니다.")));
		if (Text_MaxHP) Text_MaxHP->SetText(FText::FromString(TEXT("80 / 80")));
		if (Text_StartingGold) Text_StartingGold->SetText(FText::FromString(TEXT("99")));
		if (Text_StartingRelicName) Text_StartingRelicName->SetText(FText::FromString(TEXT("🔥 불타는 혈액")));
		if (Text_StartingRelicDescription) Text_StartingRelicDescription->SetText(FText::FromString(TEXT("매 전투 종료 시, 체력을 6 회복합니다.")));
	}
	else if (CharStr.Contains(TEXT("OB")))
	{
		if (Text_CharacterName) Text_CharacterName->SetText(FText::FromString(TEXT("사일런트 (요원 B)")));
		if (Text_CharacterDescription) Text_CharacterDescription->SetText(FText::FromString(TEXT("안개 속에서 암습하는 헌터입니다.\n독소와 신속한 단검 연타로 적을 서서히 잠식시킵니다.")));
		if (Text_MaxHP) Text_MaxHP->SetText(FText::FromString(TEXT("70 / 70")));
		if (Text_StartingGold) Text_StartingGold->SetText(FText::FromString(TEXT("99")));
		if (Text_StartingRelicName) Text_StartingRelicName->SetText(FText::FromString(TEXT("🐍 뱀의 반지")));
		if (Text_StartingRelicDescription) Text_StartingRelicDescription->SetText(FText::FromString(TEXT("첫 턴 시작 시, 카드를 2장 추가로 드로우합니다.")));
	}
	else if (CharStr.Contains(TEXT("OC")))
	{
		if (Text_CharacterName) Text_CharacterName->SetText(FText::FromString(TEXT("디펙트 (요원 C)")));
		if (Text_CharacterDescription) Text_CharacterDescription->SetText(FText::FromString(TEXT("자아를 얻은 고대 전투 메카닉입니다.\n전기 및 서리 슬롯 오브를 생성하고 방출하여 전장을 지배합니다.")));
		if (Text_MaxHP) Text_MaxHP->SetText(FText::FromString(TEXT("75 / 75")));
		if (Text_StartingGold) Text_StartingGold->SetText(FText::FromString(TEXT("99")));
		if (Text_StartingRelicName) Text_StartingRelicName->SetText(FText::FromString(TEXT("🔮 크랙드 코어")));
		if (Text_StartingRelicDescription) Text_StartingRelicDescription->SetText(FText::FromString(TEXT("전투 시작 시, 전기 구체 오브 1개를 즉시 생합성합니다.")));
	}
}

void UCNF_CharacterSelectUI::UpdateAscensionUI()
{
	if (Text_AscensionLevel)
	{
		Text_AscensionLevel->SetText(FText::AsNumber(CurrentAscensionLevel));
	}
	if (Text_AscensionDescription)
	{
		if (CurrentAscensionLevel == 0)
		{
			Text_AscensionDescription->SetText(FText::FromString(TEXT("일반 난이도: 바벨탑의 표준 시련이 진행됩니다.")));
		}
		else
		{
			Text_AscensionDescription->SetText(FText::FromString(FString::Printf(TEXT("승천 %d단계: 몬스터 공격력 및 강화 시련이 부여됩니다."), CurrentAscensionLevel)));
		}
	}
}
