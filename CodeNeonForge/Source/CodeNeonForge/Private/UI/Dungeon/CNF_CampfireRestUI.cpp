// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CampfireRestUI.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "UI/Dungeon/CNF_CardUpgradeModal.h"
#include "UI/Dungeon/CNF_RelicFusionModal.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/OverlaySlot.h"
#include "Data/CNF_CardDataRow.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "UI/Dungeon/CNF_DungeonStatusBar.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet/GameplayStatics.h"
#include "CodeNeonForge.h"

UCNF_CampfireRestUI::UCNF_CampfireRestUI(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 🛡️ 휴식터 화면에서 ESC를 눌러 완료/스킵 델리게이트 브로드캐스트 없이 닫혀 방에 갇히는 현상 방어
	bCloseOnEscape = false;

	static ConstructorHelpers::FClassFinder<UUserWidget> UpgradeFinder(TEXT("/Game/UI/Dungeon/WBP_CardUpgradeModal"));
	if (UpgradeFinder.Succeeded())
	{
		CardUpgradeModalClass = UpgradeFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> FusionFinder(TEXT("/Game/UI/Dungeon/WBP_RelicFusionModal"));
	if (FusionFinder.Succeeded())
	{
		RelicFusionModalClass = FusionFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_DungeonStatusBar> StatusBarFinder(TEXT("/Game/UI/Dungeon/WBP_DungeonStatusBar"));
	if (StatusBarFinder.Succeeded())
	{
		DungeonStatusBarClass = StatusBarFinder.Class;
	}

	static ConstructorHelpers::FObjectFinder<UDataTable> CardDTFinder(TEXT("/Game/Data/DT_CardData"));
	if (CardDTFinder.Succeeded())
	{
		CardDataTable = CardDTFinder.Object;
	}
}

void UCNF_CampfireRestUI::NativeConstruct()
{
	Super::NativeConstruct();

	bActionInProgress = false;
	SetVisibility(ESlateVisibility::Visible);

	if (!CardUpgradeModalClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CampfireRestUI] CardUpgradeModalClass가 null입니다. WBP_CampfireRestUI에서 지정해주세요."));
	}
	if (!RelicFusionModalClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CampfireRestUI] RelicFusionModalClass가 null입니다. WBP_CampfireRestUI에서 지정해주세요."));
	}

	if (!WBP_DungeonStatusBar && WidgetTree)
	{
		TArray<UWidget*> AllWidgets;
		WidgetTree->GetAllWidgets(AllWidgets);
		for (UWidget* W : AllWidgets)
		{
			if (UCNF_DungeonStatusBar* SB = Cast<UCNF_DungeonStatusBar>(W))
			{
				WBP_DungeonStatusBar = SB;
				UE_LOG(LogCNF, Log, TEXT("[CampfireRestUI] WBP_DungeonStatusBar 자동 탐색 매칭 성공: %s"), *SB->GetName());
				break;
			}
		}

		// UMG 에셋에 WBP_DungeonStatusBar 배치가 빠졌을 경우 C++이 동적으로 자동 생성하여 최상단 뷰포트 배치!
		if (!WBP_DungeonStatusBar && DungeonStatusBarClass)
		{
			WBP_DungeonStatusBar = WidgetTree->ConstructWidget<UCNF_DungeonStatusBar>(DungeonStatusBarClass, FName("DynamicDungeonStatusBar"));
			if (WBP_DungeonStatusBar)
			{
				WBP_DungeonStatusBar->AddToViewport(ZOrder_CampfireStatusBar); // 서브 모달(ZOrder 15)보다 높게 설정하여 상단 바 상시 유지
				UE_LOG(LogCNF, Log, TEXT("[CampfireRestUI] 동적 WBP_DungeonStatusBar 생성 및 뷰포트(ZOrder %d) 추가 완료"), ZOrder_CampfireStatusBar);
			}
		}
	}

	if (Btn_Rest)
	{
		Btn_Rest->OnClicked.RemoveDynamic(this, &UCNF_CampfireRestUI::OnRestButtonClicked);
		Btn_Rest->OnClicked.AddUniqueDynamic(this, &UCNF_CampfireRestUI::OnRestButtonClicked);
	}
	if (Btn_Forge)
	{
		Btn_Forge->OnClicked.RemoveDynamic(this, &UCNF_CampfireRestUI::OnForgeButtonClicked);
		Btn_Forge->OnClicked.AddUniqueDynamic(this, &UCNF_CampfireRestUI::OnForgeButtonClicked);
	}
	if (Btn_Fusion)
	{
		Btn_Fusion->OnClicked.RemoveDynamic(this, &UCNF_CampfireRestUI::OnFusionButtonClicked);
		Btn_Fusion->OnClicked.AddUniqueDynamic(this, &UCNF_CampfireRestUI::OnFusionButtonClicked);
	}
	if (Btn_Proceed)
	{
		Btn_Proceed->OnClicked.RemoveDynamic(this, &UCNF_CampfireRestUI::OnProceedButtonClicked);
		Btn_Proceed->OnClicked.AddUniqueDynamic(this, &UCNF_CampfireRestUI::OnProceedButtonClicked);
	}

	SetCampfireButtonsEnabled(true);
}

void UCNF_CampfireRestUI::NativeDestruct()
{
	if (ActiveUpgradeModal)
	{
		ActiveUpgradeModal->OnCardUpgraded.RemoveDynamic(this, &UCNF_CampfireRestUI::HandleChildModalCompleted);
		ActiveUpgradeModal->OnUpgradeCancelled.RemoveDynamic(this, &UCNF_CampfireRestUI::HandleChildModalCancelled);
		ActiveUpgradeModal->RemoveFromParent();
		ActiveUpgradeModal = nullptr;
	}
	if (ActiveFusionModal)
	{
		ActiveFusionModal->OnRelicFusionCompleted.RemoveDynamic(this, &UCNF_CampfireRestUI::HandleChildModalCompleted);
		ActiveFusionModal->OnFusionCancelled.RemoveDynamic(this, &UCNF_CampfireRestUI::HandleChildModalCancelled);
		ActiveFusionModal->RemoveFromParent();
		ActiveFusionModal = nullptr;
	}

	if (WBP_DungeonStatusBar && WBP_DungeonStatusBar->GetName().Contains(TEXT("DynamicDungeonStatusBar")))
	{
		WBP_DungeonStatusBar->RemoveFromParent();
		WBP_DungeonStatusBar = nullptr;
	}

	if (Btn_Rest)
	{
		Btn_Rest->OnClicked.RemoveDynamic(this, &UCNF_CampfireRestUI::OnRestButtonClicked);
	}
	if (Btn_Forge)
	{
		Btn_Forge->OnClicked.RemoveDynamic(this, &UCNF_CampfireRestUI::OnForgeButtonClicked);
	}
	if (Btn_Fusion)
	{
		Btn_Fusion->OnClicked.RemoveDynamic(this, &UCNF_CampfireRestUI::OnFusionButtonClicked);
	}
	if (Btn_Proceed)
	{
		Btn_Proceed->OnClicked.RemoveDynamic(this, &UCNF_CampfireRestUI::OnProceedButtonClicked);
	}

	Super::NativeDestruct();
}

void UCNF_CampfireRestUI::UpdateRestUI()
{
	ACNF_CharacterBase* PlayerChar = GetPlayerCharacter();
	UCNF_GameInstance* GI = GetCNFGameInstance();

	float CurrentHealth = 0.0f;
	float MaxHealth = 80.0f;

	if (PlayerChar)
	{
		if (UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent())
		{
			CurrentHealth = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
			MaxHealth = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
		}
	}

	// 0. 상단 던전 상태 바(골드, 층수, 마스터 덱 버튼 등) 실시간 갱신 및 화면 해상도 동적 가변 스트레치 강제 설정
	if (WBP_DungeonStatusBar)
	{
		WBP_DungeonStatusBar->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		WBP_DungeonStatusBar->RefreshGoldAndFloorText();

		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(WBP_DungeonStatusBar->Slot))
		{
			CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f)); // Top-Stretch (가로 100% 자동 반응형)
			CanvasSlot->SetOffsets(FMargin(0.0f, 0.0f, 0.0f, 80.0f)); // Left:0, Top:0, Right:0, Bottom/Height:80
			CanvasSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		}
		else if (UOverlaySlot* OverlaySlot = Cast<UOverlaySlot>(WBP_DungeonStatusBar->Slot))
		{
			OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
			OverlaySlot->SetVerticalAlignment(VAlign_Top);
		}
	}

	// 1. 승천 난이도에 따른 회복 비율 연산 (승천 5 이상 시 20% 패널티)
	const float HealRatio = (GI && GI->AscensionLevel >= 5) ? AscensionHealRatio : BaseHealRatio;
	CalculatedHealAmount = FMath::RoundToFloat(MaxHealth * HealRatio);

	// 2. 체력 텍스트 갱신
	if (Text_HealthStatus)
	{
		Text_HealthStatus->SetText(FText::Format(
			NSLOCTEXT("Campfire", "HPFormat", "HP {0} / {1}"),
			FText::AsNumber(FMath::RoundToInt(CurrentHealth)),
			FText::AsNumber(FMath::RoundToInt(MaxHealth))
		));
	}

	// 3. 휴식 버튼 회복량 표시
	if (Text_RestAmount)
	{
		Text_RestAmount->SetText(FText::Format(
			CNFLOC("UI.Campfire.HealFormat", "+{0} HP 회복"),
			FText::AsNumber(FMath::RoundToInt(CalculatedHealAmount))
		));
	}

	// 4. 카드 제련 버튼 조건 검사 (마스터 덱에 미강화 카드가 있거나 무한 강화 가능 카드가 있으면 제련 활성화)
	if (Btn_Forge && GI)
	{
		bool bHasUpgradeableCard = false;
		UDataTable* CardDT = CardDataTable ? CardDataTable.Get() : (GI ? GI->GetCardDataTable() : nullptr);
		for (const FName& CardID : GI->MasterDeckCardIDs)
		{
			if (CardID.IsNone()) continue;

			FName BaseCardID;
			bool bIsUpgraded = false;
			int32 UpgradeLevel = 0;
			FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded, UpgradeLevel);

			if (!bIsUpgraded)
			{
				bHasUpgradeableCard = true;
				break;
			}

			if (CardDT)
			{
				if (const FCNF_CardDataRow* Row = CardDT->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("CampfireCheck")))
				{
					if (Row->bAllowInfiniteUpgrade)
					{
						bHasUpgradeableCard = true;
						break;
					}
				}
			}
		}
		Btn_Forge->SetIsEnabled(bHasUpgradeableCard);
	}

	// 5. 성유물 연금술 버튼 조건 검사 (소지 성유물 3개 미만 시 비활성화)
	if (Btn_Fusion && GI)
	{
		Btn_Fusion->SetIsEnabled(GI->AcquiredRelicIDs.Num() >= 3);
	}
}

void UCNF_CampfireRestUI::SetCampfireButtonsEnabled(bool bEnabled)
{
	if (Btn_Rest)    Btn_Rest->SetIsEnabled(bEnabled);
	if (Btn_Proceed) Btn_Proceed->SetIsEnabled(bEnabled);
	if (!bEnabled)
	{
		if (Btn_Forge)  Btn_Forge->SetIsEnabled(false);
		if (Btn_Fusion) Btn_Fusion->SetIsEnabled(false);
	}
	else
	{
		UpdateRestUI();
	}
}

void UCNF_CampfireRestUI::ExecuteRestOption()
{
	if (bActionInProgress)
	{
		return;
	}
	bActionInProgress = true;
	SetCampfireButtonsEnabled(false);

	ACNF_CharacterBase* PlayerChar = GetPlayerCharacter();
	if (!PlayerChar)
	{
		CompleteAndProceed();
		return;
	}

	if (UAbilitySystemComponent* ASC = PlayerChar->GetAbilitySystemComponent())
	{
		const float CurrentHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
		const float MaxHP = ASC->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
		const float NewHP = FMath::Min(MaxHP, CurrentHP + CalculatedHealAmount);

		ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewHP);

		if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
		{
			GI->PlayerCurrentHP = NewHP;
			GI->PlayerMaxHP = MaxHP;
			GI->SaveSession();
		}

		UE_LOG(LogCNF, Log, TEXT("[CampfireRestUI] 휴식 실행 완료 및 세이브 저장: HP %0.f → %0.f (회복량: +%0.f)"),
			CurrentHP, NewHP, CalculatedHealAmount);
	}

	CompleteAndProceed();
}

void UCNF_CampfireRestUI::ExecuteForgeOption()
{
	if (bActionInProgress)
	{
		return;
	}
	bActionInProgress = true;
	SetCampfireButtonsEnabled(false);

	UE_LOG(LogCNF, Log, TEXT("[CampfireRestUI] 카드 제련 모달 스폰 시도"));

	if (CardUpgradeModalClass)
	{
		UUserWidget* CreatedWidget = CreateWidget<UUserWidget>(this, CardUpgradeModalClass);
		if (UCNF_CardUpgradeModal* UpgradeModal = Cast<UCNF_CardUpgradeModal>(CreatedWidget))
		{
			ActiveUpgradeModal = UpgradeModal;
			UpgradeModal->OnCardUpgraded.AddDynamic(this, &UCNF_CampfireRestUI::HandleChildModalCompleted);
			UpgradeModal->OnUpgradeCancelled.AddDynamic(this, &UCNF_CampfireRestUI::HandleChildModalCancelled);
			UpgradeModal->AddToViewport(ZOrder_CampfireSubModal);
			return;
		}
		else if (CreatedWidget)
		{
			CreatedWidget->AddToViewport(ZOrder_CampfireSubModal);
			return;
		}
	}

	bActionInProgress = false;
	SetCampfireButtonsEnabled(true);
}

void UCNF_CampfireRestUI::ExecuteFusionOption()
{
	if (bActionInProgress)
	{
		return;
	}
	bActionInProgress = true;
	SetCampfireButtonsEnabled(false);

	UE_LOG(LogCNF, Log, TEXT("[CampfireRestUI] 성유물 연금술 모달 스폰 시도"));

	if (RelicFusionModalClass)
	{
		UUserWidget* CreatedWidget = CreateWidget<UUserWidget>(this, RelicFusionModalClass);
		if (UCNF_RelicFusionModal* FusionModal = Cast<UCNF_RelicFusionModal>(CreatedWidget))
		{
			ActiveFusionModal = FusionModal;
			FusionModal->OnRelicFusionCompleted.AddDynamic(this, &UCNF_CampfireRestUI::HandleChildModalCompleted);
			FusionModal->OnFusionCancelled.AddDynamic(this, &UCNF_CampfireRestUI::HandleChildModalCancelled);
			FusionModal->AddToViewport(ZOrder_CampfireSubModal);
			return;
		}
		else if (CreatedWidget)
		{
			CreatedWidget->AddToViewport(ZOrder_CampfireSubModal);
			return;
		}
	}

	bActionInProgress = false;
	SetCampfireButtonsEnabled(true);
}

void UCNF_CampfireRestUI::HandleChildModalCompleted(FName ResultID)
{
	ActiveUpgradeModal = nullptr;
	ActiveFusionModal = nullptr;

	UE_LOG(LogCNF, Log, TEXT("[CampfireRestUI] 서브 모달 작업 완료 수신(%s) ➔ 휴식터 완료 및 다음 층 진행"), *ResultID.ToString());
	CompleteAndProceed();
}

void UCNF_CampfireRestUI::HandleChildModalCancelled()
{
	ActiveUpgradeModal = nullptr;
	ActiveFusionModal = nullptr;

	UE_LOG(LogCNF, Log, TEXT("[CampfireRestUI] 서브 모달 취소 수신 ➔ 휴식터 상태 복원"));
	bActionInProgress = false;
	SetCampfireButtonsEnabled(true);
}

void UCNF_CampfireRestUI::CompleteAndProceed()
{
	SetCampfireButtonsEnabled(false);

	if (WBP_DungeonStatusBar && WBP_DungeonStatusBar->GetName().Contains(TEXT("DynamicDungeonStatusBar")))
	{
		WBP_DungeonStatusBar->RemoveFromParent();
		WBP_DungeonStatusBar = nullptr;
	}

	OnCampfireCompleted.Broadcast();
	ClosePopup();
}

void UCNF_CampfireRestUI::OnRestButtonClicked()
{
	ExecuteRestOption();
}

void UCNF_CampfireRestUI::OnForgeButtonClicked()
{
	ExecuteForgeOption();
}

void UCNF_CampfireRestUI::OnFusionButtonClicked()
{
	ExecuteFusionOption();
}

void UCNF_CampfireRestUI::OnProceedButtonClicked()
{
	if (bActionInProgress)
	{
		return;
	}
	bActionInProgress = true;
	SetCampfireButtonsEnabled(false);
	CompleteAndProceed();
}

UCNF_GameInstance* UCNF_CampfireRestUI::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}

ACNF_CharacterBase* UCNF_CampfireRestUI::GetPlayerCharacter() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	return PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
}
