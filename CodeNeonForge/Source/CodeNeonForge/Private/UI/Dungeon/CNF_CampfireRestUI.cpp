// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CampfireRestUI.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "UI/Dungeon/CNF_CardUpgradeModal.h"
#include "UI/Dungeon/CNF_RelicFusionModal.h"
#include "UI/Dungeon/CNF_DungeonWidget.h"
#include "Components/PanelWidget.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Data/CNF_CardDataRow.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/CNF_UISFXSubsystem.h"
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

	// 던전 UI(WBP_DungeonUI)에 내장된 상단 상태바를 이 휴식터 화면으로 잠깐 빌려온다 - ShopUI와
	// 동일한 패턴(Borrow/Reclaim)으로, 상태바를 실제로 이 화면 쪽에 옮겨 붙여 위에 그대로 보이게 한다.
	if (UCNF_DungeonWidget* DungeonWidget = UCNF_DungeonWidget::GetActiveInstance())
	{
		DungeonWidget->BorrowStatusBar(this);
	}

	if (!CardUpgradeModalClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CampfireRestUI] CardUpgradeModalClass가 null입니다. WBP_CampfireRestUI에서 지정해주세요."));
	}
	if (!RelicFusionModalClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CampfireRestUI] RelicFusionModalClass가 null입니다. WBP_CampfireRestUI에서 지정해주세요."));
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
	if (UCNF_DungeonWidget* DungeonWidget = UCNF_DungeonWidget::GetActiveInstance())
	{
		DungeonWidget->ReclaimStatusBar(this);
	}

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

void UCNF_CampfireRestUI::OnLanguageRefreshed_Implementation()
{
	UpdateRestUI();

	
	if (bActionInProgress)
	{
		SetCampfireButtonsEnabled(false);
	}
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

	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		PC->Server_ExecuteCampfireRest();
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

	OnCampfireCompleted.Broadcast();

	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		if (!PC->HasAuthority())
		{
			PC->Server_FinishCampfire();
		}
	}

	ClosePopup();
}

void UCNF_CampfireRestUI::OnRestButtonClicked()
{
	UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::CampfireRest);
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
	// 🛡️ 멀티플레이/클라이언트 환경에서 Host(0번 플레이어)의 캐릭터를 오참조하는 디싱크 방어
	if (APlayerController* PC = GetOwningPlayer())
	{
		return Cast<ACNF_CharacterBase>(PC->GetPawn());
	}

	UWorld* World = GetWorld();
	APlayerController* PC = World ? UGameplayStatics::GetPlayerController(World, 0) : nullptr;
	return PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
}
