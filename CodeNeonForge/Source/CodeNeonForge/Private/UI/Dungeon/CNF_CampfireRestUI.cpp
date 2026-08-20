// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CampfireRestUI.h"
#include "UI/Dungeon/CNF_CardUpgradeModal.h"
#include "UI/Dungeon/CNF_RelicFusionModal.h"
#include "Core/CNF_GameInstance.h"
#include "Character/CNF_CharacterBase.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Data/CNF_CardDataRow.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "CodeNeonForge.h"

UCNF_CampfireRestUI::UCNF_CampfireRestUI(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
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
}

void UCNF_CampfireRestUI::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::Visible);

	if (!CardUpgradeModalClass)
	{
		CardUpgradeModalClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_CardUpgradeModal.WBP_CardUpgradeModal_C"));
	}
	if (!RelicFusionModalClass)
	{
		RelicFusionModalClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/Dungeon/WBP_RelicFusionModal.WBP_RelicFusionModal_C"));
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

	UpdateRestUI();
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
			NSLOCTEXT("Campfire", "HealAmountFormat", "+{0} HP 회복"),
			FText::AsNumber(FMath::RoundToInt(CalculatedHealAmount))
		));
	}

	// 4. 카드 제련 버튼 조건 검사 (마스터 덱에 미강화 카드가 있거나 무한 강화 가능 카드가 있으면 제련 활성화)
	if (Btn_Forge && GI)
	{
		bool bHasUpgradeableCard = false;
		static UDataTable* CardDT = Cast<UDataTable>(StaticLoadObject(UDataTable::StaticClass(), nullptr, TEXT("/Game/Data/DT_CardData")));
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

void UCNF_CampfireRestUI::ExecuteRestOption()
{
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

		UE_LOG(LogCNF, Log, TEXT("[CampfireRestUI] 휴식 실행 완료: HP %0.f → %0.f (회복량: +%0.f)"),
			CurrentHP, NewHP, CalculatedHealAmount);
	}

	CompleteAndProceed();
}

void UCNF_CampfireRestUI::ExecuteForgeOption()
{
	UE_LOG(LogCNF, Log, TEXT("[CampfireRestUI] 카드 제련 모달 스폰 시도"));

	if (CardUpgradeModalClass)
	{
		UUserWidget* CreatedWidget = CreateWidget<UUserWidget>(this, CardUpgradeModalClass);
		if (UCNF_CardUpgradeModal* UpgradeModal = Cast<UCNF_CardUpgradeModal>(CreatedWidget))
		{
			UpgradeModal->OnCardUpgraded.AddDynamic(this, &UCNF_CampfireRestUI::HandleChildModalCompleted);
			UpgradeModal->AddToViewport(15);
			return;
		}
		else if (CreatedWidget)
		{
			CreatedWidget->AddToViewport(15);
			return;
		}
	}

	CompleteAndProceed();
}

void UCNF_CampfireRestUI::ExecuteFusionOption()
{
	UE_LOG(LogCNF, Log, TEXT("[CampfireRestUI] 성유물 연금술 모달 스폰 시도"));

	if (RelicFusionModalClass)
	{
		UUserWidget* CreatedWidget = CreateWidget<UUserWidget>(this, RelicFusionModalClass);
		if (UCNF_RelicFusionModal* FusionModal = Cast<UCNF_RelicFusionModal>(CreatedWidget))
		{
			FusionModal->OnRelicFusionCompleted.AddDynamic(this, &UCNF_CampfireRestUI::HandleChildModalCompleted);
			FusionModal->AddToViewport(15);
			return;
		}
		else if (CreatedWidget)
		{
			CreatedWidget->AddToViewport(15);
			return;
		}
	}

	CompleteAndProceed();
}

void UCNF_CampfireRestUI::HandleChildModalCompleted(FName ResultID)
{
	UE_LOG(LogCNF, Log, TEXT("[CampfireRestUI] 서브 모달 작업 완료 수신(%s) ➔ 휴식터 완료 및 다음 층 진행"), *ResultID.ToString());
	CompleteAndProceed();
}

void UCNF_CampfireRestUI::CompleteAndProceed()
{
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
