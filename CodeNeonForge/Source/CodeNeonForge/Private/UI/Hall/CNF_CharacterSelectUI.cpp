#include "UI/Hall/CNF_CharacterSelectUI.h"
#include "UI/Hall/CNF_CharacterSelectButton.h"
#include "UI/Hall/CNF_CharacterSelectNavBar.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Core/CNF_GameInstance.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Subsystem/CNF_LoadingScreenSubsystem.h"
#include "Data/CNF_CharacterDataRow.h"
#include "Data/CNF_RelicDataRow.h"
#include "Materials/MaterialInterface.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/Spacer.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "UnrealClient.h"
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
	if (NavBar)
	{
		NavBar->SetEmbarkEnabled(true);
	}
	else
	{
		// 🛠️ 진단용 로그 - WBP 디자이너에서 자식 위젯 이름이 정확히 "NavBar"인지, Is Variable이
		// 켜져 있는지, WBP_CharacterSelectUI가 NavBar 추가 후 저장/컴파일됐는지 확인하세요.
		UE_LOG(LogCNF, Warning, TEXT("[CharacterSelectUI] NavBar 바인딩 실패 - 디자이너에서 이름/타입/Is Variable을 확인하세요."));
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
	if (NavBar)
	{
		NavBar->OnBackClicked.RemoveAll(this);
		NavBar->OnBackClicked.AddDynamic(this, &UCNF_CharacterSelectUI::OnBackClicked);
		NavBar->OnEmbarkClicked.RemoveAll(this);
		NavBar->OnEmbarkClicked.AddDynamic(this, &UCNF_CharacterSelectUI::OnEmbarkClicked);
	}
	if (Btn_ResetSave)
	{
		Btn_ResetSave->OnClicked.RemoveAll(this);
		Btn_ResetSave->OnClicked.AddDynamic(this, &UCNF_CharacterSelectUI::OnResetSaveClicked);
	}

	// 하단 선택 썸네일 버튼 동적 생성 (DT_CharacterData 행마다 하나씩)
	PopulateCharacterButtons();

	// 아트워크/Live2D/NavBar 이미지는 투명한 상태로 시작해, 초기 UI 갱신 시 첫 텍스처가 함께
	// 페이드인되며 나타난다.
	if (Image_CharacterArtwork) Image_CharacterArtwork->SetRenderOpacity(0.f);
	if (Image_CharacterLive2D) Image_CharacterLive2D->SetRenderOpacity(0.f);
	if (NavBar) NavBar->SetImagesRenderOpacity(0.f);

	// 초기 UI 갱신
	UpdateSelectedCharacterUI(CurrentlySelectedCharID);
	UpdateAscensionUI();

	// 던전 UI와 동일하게, 화면이 21:9보다 넓어져도 이 위젯은 그 비율 이상으로 늘어나지 않고
	// 중앙 정렬된 채 고정되도록 한다.
	ApplyLetterboxSafeArea();
	FViewport::ViewportResizedEvent.AddUObject(this, &UCNF_CharacterSelectUI::HandleViewportResized);
}

void UCNF_CharacterSelectUI::NativeDestruct()
{
	FViewport::ViewportResizedEvent.RemoveAll(this);

	for (UCNF_CharacterSelectButton* Button : SpawnedCharacterButtons)
	{
		if (Button)
		{
			Button->OnCharacterSelectButtonClicked.RemoveAll(this);
			Button->OnCharacterSelectButtonHoverStarted.RemoveAll(this);
			Button->OnCharacterSelectButtonHoverEnded.RemoveAll(this);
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
	if (NavBar)
	{
		NavBar->OnBackClicked.RemoveAll(this);
		NavBar->OnEmbarkClicked.RemoveAll(this);
	}
	if (Btn_ResetSave)
	{
		Btn_ResetSave->OnClicked.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UCNF_CharacterSelectUI::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	TickCharacterImageTransition(InDeltaTime);
}

void UCNF_CharacterSelectUI::RequestCharacterImageTransition(UObject* NewArtworkResource, UObject* NewLive2DResource)
{
	PendingArtworkResource = NewArtworkResource;
	PendingLive2DResource = NewLive2DResource;
	bCharacterImagePendingSwap = true;

	// 먼저 함께 페이드아웃시킨다 - 완전히 투명해지면 TickCharacterImageTransition이 두 이미지를
	// 동시에 교체하고 다시 페이드인한다. 하나의 공유 오파시티 값으로 둘 다 구동하므로 배경과
	// 캐릭터가 항상 같은 프레임에 전환된다.
	TargetCharacterImageOpacity = 0.f;
}

void UCNF_CharacterSelectUI::TickCharacterImageTransition(float DeltaTime)
{
	if (!FMath::IsNearlyEqual(CurrentCharacterImageOpacity, TargetCharacterImageOpacity, 0.01f))
	{
		CurrentCharacterImageOpacity = FMath::FInterpTo(CurrentCharacterImageOpacity, TargetCharacterImageOpacity, DeltaTime, ImageTransitionSpeed);

		if (Image_CharacterArtwork)
		{
			Image_CharacterArtwork->SetRenderOpacity(CurrentCharacterImageOpacity);
		}
		if (Image_CharacterLive2D)
		{
			Image_CharacterLive2D->SetRenderOpacity(CurrentCharacterImageOpacity);
		}
		// NavBar의 버튼 이미지들도 완전히 같은 오파시티 값을 공유해, 화면 전환(배경/캐릭터 크로스
		// 페이드)과 정확히 같은 타이밍으로 함께 페이드인/아웃된다.
		if (NavBar)
		{
			NavBar->SetImagesRenderOpacity(CurrentCharacterImageOpacity);
		}
	}

	// 페이드아웃이 끝나 둘 다 화면에서 완전히 사라지면, 그제서야 대기 중이던 리소스로 두 이미지를
	// 동시에 교체하고 다시 페이드인(TargetOpacity = 1)을 시작한다.
	if (bCharacterImagePendingSwap && CurrentCharacterImageOpacity <= 0.02f)
	{
		bCharacterImagePendingSwap = false;

		ApplyImageResource(Image_CharacterArtwork, PendingArtworkResource);
		ApplyImageResource(Image_CharacterLive2D, PendingLive2DResource);

		TargetCharacterImageOpacity = 1.f;
	}
}

void UCNF_CharacterSelectUI::ApplyImageResource(UImage* Image, UObject* Resource) const
{
	if (!Image)
	{
		return;
	}

	if (UTexture2D* Texture = Cast<UTexture2D>(Resource))
	{
		Image->SetBrushFromTexture(Texture, true);
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else if (UMaterialInterface* Material = Cast<UMaterialInterface>(Resource))
	{
		Image->SetBrushFromMaterial(Material);
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		Image->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UCNF_CharacterSelectUI::HandleViewportResized(FViewport* Viewport, uint32 Unused)
{
	ApplyLetterboxSafeArea();
}

// 뷰포트 크기를 기준으로, 이 위젯이 뷰포트 안에서 중앙 정렬로 차지할 영역(최대 21:9)을 계산해
// 적용한다. CNF_DungeonWidget::ApplyLetterboxSafeArea와 동일한 방식.
void UCNF_CharacterSelectUI::ApplyLetterboxSafeArea()
{
	const FVector2D RawViewportSize = UWidgetLayoutLibrary::GetViewportSize(this);
	if (RawViewportSize.Y <= 0.f)
	{
		return;
	}

	const float CurrentAspectRatio = RawViewportSize.X / RawViewportSize.Y;

	FVector2D SafeSize = RawViewportSize;
	if (CurrentAspectRatio > MaxAspectRatio)
	{
		// 화면이 MaxAspectRatio보다 넓다 - 세로는 그대로, 가로만 그 비율만큼으로 줄여서 그 이상
		// 바깥으로 늘어나지 않게 한다.
		SafeSize.X = RawViewportSize.Y * MaxAspectRatio;
	}

	// SetPositionInViewport/SetDesiredSizeInViewport가 실제로 쓰는 좌표계는 DPI 스케일을 나눈
	// "로컬" 픽셀이다. SetPositionInViewport는 bRemoveDPIScale=true로 넘기면 알아서 나눠주지만
	// SetDesiredSizeInViewport에는 그런 옵션이 없어 크기는 직접 나눠줘야 한다 - 그래서 위치도
	// 같은 방식(직접 나눔)으로 통일해 둘이 서로 어긋나지 않게 한다.
	const float DPIScale = UWidgetLayoutLibrary::GetViewportScale(this);
	const FVector2D LocalViewportSize = (DPIScale > 0.f) ? (RawViewportSize / DPIScale) : RawViewportSize;
	const FVector2D LocalSafeSize = (DPIScale > 0.f) ? (SafeSize / DPIScale) : SafeSize;

	// Anchors는 Position/Size를 설정하는 순간 내부적으로 (0,0)으로 재설정되므로 따로 지정할
	// 필요가 없다 - Alignment(0.5, 0.5) + Position(뷰포트 중앙) 조합만으로 중앙 정렬이 완성된다.
	SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
	SetPositionInViewport(LocalViewportSize * 0.5f, false);
	SetDesiredSizeInViewport(LocalSafeSize);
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
			Button->OnCharacterSelectButtonHoverStarted.RemoveAll(this);
			Button->OnCharacterSelectButtonHoverEnded.RemoveAll(this);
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
	bool bIsFirstButton = true;
	bool bFoundSelectedRow = false;
	UCNF_CharacterSelectButton* FirstButton = nullptr;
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
		Button->OnCharacterSelectButtonHoverStarted.AddUniqueDynamic(this, &UCNF_CharacterSelectUI::OnCharacterButtonHoverStarted);
		Button->OnCharacterSelectButtonHoverEnded.AddUniqueDynamic(this, &UCNF_CharacterSelectUI::OnCharacterButtonHoverEnded);
		Button->SetSelected(RowName == CurrentlySelectedCharID);
		if (RowName == CurrentlySelectedCharID)
		{
			bFoundSelectedRow = true;
		}
		if (bIsFirstButton)
		{
			FirstButton = Button;
		}

		// 버튼 자체의 크기는 건드리지 않고, 버튼 사이에만 빈 Spacer를 끼워 간격을 띄운다.
		if (!bIsFirstButton && ButtonSpacing > 0.f)
		{
			if (USpacer* Spacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass()))
			{
				Spacer->SetSize(FVector2D(ButtonSpacing, ButtonSpacing));
				CharacterButtonContainer->AddChild(Spacer);
			}
		}

		CharacterButtonContainer->AddChild(Button);
		SpawnedCharacterButtons.Add(Button);
		bIsFirstButton = false;
	}

	// 아래 두 경우에는 첫 번째 버튼을 기본 선택으로 되돌린다.
	// 1) CurrentlySelectedCharID와 일치하는 버튼이 하나도 없는 경우(데이터 테이블 변경 등)
	// 2) 플레이어가 아직 실제로 캐릭터를 선택한 적이 없는 경우(CurrentlySelectedCharID는 그냥
	//    GameInstance의 하드코딩된 기본값 "OA"일 뿐이고, 테이블 순서상 OA가 첫 번째가 아닐 수 있음)
	bool bShouldDefaultToFirst = !bFoundSelectedRow;
	if (!bShouldDefaultToFirst)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			bShouldDefaultToFirst = !GI->bHasExplicitCharacterSelection;
		}
	}

	if (bShouldDefaultToFirst && FirstButton)
	{
		CurrentlySelectedCharID = FirstButton->GetCharacterID();
		for (UCNF_CharacterSelectButton* Button : SpawnedCharacterButtons)
		{
			if (Button)
			{
				Button->SetSelected(Button == FirstButton);
			}
		}
	}
}

void UCNF_CharacterSelectUI::OnCharacterButtonHoverStarted(UCNF_CharacterSelectButton* HoveredButton)
{
	// 호버 중인 버튼만 원본 밝기를 유지하고, 나머지(특히 선택된 버튼)는 일시적으로 어둡게 해서
	// 지금 호버 중인 버튼이 도드라져 보이게 한다.
	for (UCNF_CharacterSelectButton* Button : SpawnedCharacterButtons)
	{
		if (Button)
		{
			Button->SetAnySiblingHovered(Button != HoveredButton);
		}
	}
}

void UCNF_CharacterSelectUI::OnCharacterButtonHoverEnded(UCNF_CharacterSelectButton* HoveredButton)
{
	// 호버가 끝났으니 전부 "형제가 호버 중" 상태를 해제 - 선택된 버튼은 다시 원본 밝기로 돌아간다.
	for (UCNF_CharacterSelectButton* Button : SpawnedCharacterButtons)
	{
		if (Button)
		{
			Button->SetAnySiblingHovered(false);
		}
	}
}

void UCNF_CharacterSelectUI::OnCharacterButtonClicked(FName CharacterID)
{
	// 🛡️ 출전 또는 로비 이동 중 캐릭터 재선택 방지 (하이브리드 덱/유물 오염 원천 차단)
	if (bIsEmbarking)
	{
		return;
	}

	// 플레이어가 실제로 버튼을 눌러 명시적으로 캐릭터를 선택했음을 기록 - 이후부터는
	// PopulateCharacterButtons가 이 선택을 "진짜 선택"으로 인정해 첫 번째 버튼으로 되돌리지 않는다.
	if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
	{
		GI->bHasExplicitCharacterSelection = true;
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
	if (NavBar)
	{
		NavBar->SetBackEnabled(false);
		NavBar->SetEmbarkEnabled(false);
	}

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

	if (NavBar)
	{
		NavBar->SetEmbarkEnabled(false);
		NavBar->SetBackEnabled(false);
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

			// 도감(Codex) 시작 유물 및 시작 덱 카드 자동 해금 등록
			if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
			{
				for (const FName& RelicID : GI->AcquiredRelicIDs)
				{
					if (!RelicID.IsNone())
					{
						SaveSub->UnlockCodexItem(RelicID, FName(TEXT("Relic")));
					}
				}
				for (const FName& CardID : GI->MasterDeckCardIDs)
				{
					if (!CardID.IsNone())
					{
						SaveSub->UnlockCodexItem(CardID, FName(TEXT("Card")));
					}
				}
			}

			GI->SaveSession();

			UE_LOG(LogCNF, Log, TEXT("[CharacterSelectUI] 오르마 탑 등반 시작! 캐릭터=%s, 승천레벨=%d, 골드=%d, 마스터덱=%d장, 시작유물=%d개"),
				*CurrentlySelectedCharID.ToString(), CurrentAscensionLevel, GI->PlayerGold, GI->MasterDeckCardIDs.Num(), GI->AcquiredRelicIDs.Num());

			// 3. 던전 레벨 로드 (DungeonLevelName 에디터 조절 가능, 기본값: "Dungeon")
			const FName LevelToLoad = DungeonLevelName.IsNone() ? FName("Dungeon") : DungeonLevelName;
			if (UCNF_LoadingScreenSubsystem* LoadingSub = GI->GetSubsystem<UCNF_LoadingScreenSubsystem>())
			{
				LoadingSub->OpenLevelWithLoadingScreen(LevelToLoad);
			}
			else
			{
				UGameplayStatics::OpenLevel(World, LevelToLoad);
			}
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

			if (NavBar)
			{
				NavBar->SetPersonalColor(Row->CharacterPersnalColor);
			}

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

			// 🎨 즉시 바꾸지 않고 페이드아웃 → 교체 → 페이드인으로 부드럽게 전환(실제 적용은 NativeTick).
			// BackgroundTexture는 UTexture2D/UMaterialInterface 중 하나를 담을 수 있으며, 실제
			// 타입 판별 및 브러시 적용은 ApplyImageResource가 처리한다. 두 이미지를 하나의 공유
			// 오파시티로 함께 전환시켜, 캐릭터(Live2D)와 배경(Artwork)의 전환 타이밍이 어긋나지
			// 않고 항상 완전히 같은 프레임에 페이드/교체되도록 한다.
			UObject* ArtResource = Row->BackgroundTexture.IsNull() ? nullptr : Row->BackgroundTexture.LoadSynchronous();
			UObject* Live2DResource = Row->CharacterLive2D.IsNull() ? nullptr : Row->CharacterLive2D.LoadSynchronous();
			RequestCharacterImageTransition(ArtResource, Live2DResource);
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
