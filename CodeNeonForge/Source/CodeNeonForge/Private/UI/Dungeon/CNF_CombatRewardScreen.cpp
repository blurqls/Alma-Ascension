// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CombatRewardScreen.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "UI/Dungeon/CNF_CardRewardDraft.h"
#include "UI/Dungeon/CNF_RewardRowWidget.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_NodeManager.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
#include "Component/CNF_PotionComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Data/CNF_RelicDataRow.h"
#include "Data/CNF_PotionDataRow.h"
#include "Subsystem/CNF_UISFXSubsystem.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "CodeNeonForge.h"

UCNF_CombatRewardScreen::UCNF_CombatRewardScreen(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 🛡️ 보상 화면에서 ESC를 눌러 보상 확정 없이 닫히고 던전 진행이 소프트락되는 현상 방어
	bCloseOnEscape = false;

	static ConstructorHelpers::FObjectFinder<UDataTable> RelicDTFinder(TEXT("/Game/Data/DT_RelicData"));
	if (RelicDTFinder.Succeeded()) RelicDataTable = RelicDTFinder.Object;

	static ConstructorHelpers::FObjectFinder<UDataTable> PotionDTFinder(TEXT("/Game/Data/DT_PotionData"));
	if (PotionDTFinder.Succeeded()) PotionDataTable = PotionDTFinder.Object;

	static ConstructorHelpers::FObjectFinder<UDataTable> CardDTFinder(TEXT("/Game/Data/DT_CardData"));
	if (CardDTFinder.Succeeded()) CardDataTable = CardDTFinder.Object;

	static ConstructorHelpers::FClassFinder<UCNF_CardRewardDraft> CardDraftFinder(TEXT("/Game/UI/Dungeon/WBP_CardRewardDraft"));
	if (CardDraftFinder.Succeeded())
	{
		CardRewardDraftWidgetClass = CardDraftFinder.Class;
	}
	else
	{
		static ConstructorHelpers::FClassFinder<UCNF_CardRewardDraft> CardDraftFinderOld(TEXT("/Game/UI/WBP_CardRewardDraft"));
		if (CardDraftFinderOld.Succeeded()) CardRewardDraftWidgetClass = CardDraftFinderOld.Class;
	}

	static ConstructorHelpers::FClassFinder<UCNF_RewardRowWidget> RewardRowFinder(TEXT("/Game/UI/Dungeon/WBP_RewardRow"));
	if (RewardRowFinder.Succeeded())
	{
		RewardRowWidgetClass = RewardRowFinder.Class;
	}
}

void UCNF_CombatRewardScreen::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Proceed)
	{
		Btn_Proceed->SetIsEnabled(true);
		Btn_Proceed->OnClicked.RemoveDynamic(this, &UCNF_CombatRewardScreen::OnProceedClicked);
		Btn_Proceed->OnClicked.AddDynamic(this, &UCNF_CombatRewardScreen::OnProceedClicked);
	}

	if (Text_Title)
	{
		Text_Title->SetText(CNFLOC("UI.Reward.Title", "전리품!"));
	}

	if (Text_Proceed)
	{
		Text_Proceed->SetText(CNFLOC("UI.Common.Skip", "넘기기"));
	}
}

void UCNF_CombatRewardScreen::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PotionFeedbackTimerHandle);
	}

	if (Btn_Proceed)
	{
		Btn_Proceed->SetIsEnabled(true);
		Btn_Proceed->OnClicked.RemoveDynamic(this, &UCNF_CombatRewardScreen::OnProceedClicked);
	}

	if (GoldRewardRow)   GoldRewardRow->OnRewardRowClicked.RemoveAll(this);
	if (PotionRewardRow) PotionRewardRow->OnRewardRowClicked.RemoveAll(this);
	if (RelicRewardRow)  RelicRewardRow->OnRewardRowClicked.RemoveAll(this);
	if (CardRewardRow)   CardRewardRow->OnRewardRowClicked.RemoveAll(this);

	Super::NativeDestruct();
}

void UCNF_CombatRewardScreen::SetupRewards(const FCNF_BattleReward& InReward)
{
	CachedReward = InReward;
	ClaimedCardID   = NAME_None;
	bGoldClaimed    = false;
	bPotionClaimed  = false;
	bRelicClaimed   = false;
	bCardClaimed    = false;
	bProceedClicked = false;

	if (Btn_Proceed)
	{
		Btn_Proceed->SetIsEnabled(true);
	}

	if (Text_Proceed)
	{
		Text_Proceed->SetText(CNFLOC("UI.Common.Skip", "넘기기"));
	}

	if (!RewardListContainer)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CombatRewardScreen] RewardListContainer가 null입니다."));
		return;
	}

	if (!RewardRowWidgetClass)
	{
		UE_LOG(LogCNF, Error, TEXT("[CombatRewardScreen] RewardRowWidgetClass가 지정되지 않아 보상 행을 만들 수 없습니다."));
		return;
	}

	if (GoldRewardRow)   GoldRewardRow->OnRewardRowClicked.RemoveAll(this);
	if (PotionRewardRow) PotionRewardRow->OnRewardRowClicked.RemoveAll(this);
	if (RelicRewardRow)  RelicRewardRow->OnRewardRowClicked.RemoveAll(this);
	if (CardRewardRow)   CardRewardRow->OnRewardRowClicked.RemoveAll(this);
	GoldRewardRow = nullptr;
	PotionRewardRow = nullptr;
	RelicRewardRow = nullptr;
	CardRewardRow = nullptr;

	RewardListContainer->ClearChildren();

	// ─── 1. 골드 보상 행 (Gold Reward) ──────────────────────────────────────────
	if (CachedReward.GoldReward > 0)
	{
		GoldRewardRow = CreateWidget<UCNF_RewardRowWidget>(this, RewardRowWidgetClass);
		if (GoldRewardRow)
		{
			GoldRewardRow->SetupRow(
				FText::Format(CNFLOC("UI.Reward.GoldFormat", "+{0} 골드 획득"), FText::AsNumber(CachedReward.GoldReward)),
				GoldRewardBackgroundImage);
			GoldRewardRow->OnRewardRowClicked.AddDynamic(this, &UCNF_CombatRewardScreen::OnGoldClicked);

			if (UVerticalBoxSlot* VSlot = RewardListContainer->AddChildToVerticalBox(GoldRewardRow))
			{
				VSlot->SetPadding(FMargin(0.f, RewardRowSpacing, 0.f, RewardRowSpacing));
				VSlot->SetHorizontalAlignment(HAlign_Fill);
			}
		}
	}

	// ─── 2. 물약 보상 행 (Potion Reward) ─────────────────────────────────────────
	if (CachedReward.bHasPotionReward && !CachedReward.PotionIDReward.IsNone())
	{
		FText PotionDisplayName = FText::FromName(CachedReward.PotionIDReward);
		if (PotionDataTable)
		{
			if (const FCNF_PotionDataRow* PRow = PotionDataTable->FindRow<FCNF_PotionDataRow>(CachedReward.PotionIDReward, TEXT("")))
			{
				PotionDisplayName = PRow->PotionName;
			}
		}

		OriginalPotionRewardText = FText::Format(CNFLOC("UI.Reward.PotionFormat", "{0} 물약 획득"), PotionDisplayName);

		PotionRewardRow = CreateWidget<UCNF_RewardRowWidget>(this, RewardRowWidgetClass);
		if (PotionRewardRow)
		{
			PotionRewardRow->SetupRow(OriginalPotionRewardText, PotionRewardBackgroundImage);
			PotionRewardRow->OnRewardRowClicked.AddDynamic(this, &UCNF_CombatRewardScreen::OnPotionClicked);

			if (UVerticalBoxSlot* VSlot = RewardListContainer->AddChildToVerticalBox(PotionRewardRow))
			{
				VSlot->SetPadding(FMargin(0.f, RewardRowSpacing, 0.f, RewardRowSpacing));
				VSlot->SetHorizontalAlignment(HAlign_Fill);
			}
		}
	}

	// ─── 3. 성유물 보상 행 (Relic Reward - Elite / Boss) ──────────────────────────
	if (CachedReward.bHasRelicReward && !CachedReward.RelicReward.RelicID.IsNone())
	{
		FText RelicDisplayName = FText::FromName(CachedReward.RelicReward.RelicID);
		if (!RelicDataTable)
		{
			if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
			{
				RelicDataTable = GI->GetRelicDataTable();
			}
		}

		if (RelicDataTable)
		{
			if (const FCNF_RelicDataRow* RRow = RelicDataTable->FindRow<FCNF_RelicDataRow>(CachedReward.RelicReward.RelicID, TEXT("")))
			{
				RelicDisplayName = RRow->RelicName;
			}
		}

		RelicRewardRow = CreateWidget<UCNF_RewardRowWidget>(this, RewardRowWidgetClass);
		if (RelicRewardRow)
		{
			RelicRewardRow->SetupRow(
				FText::Format(CNFLOC("UI.Reward.RelicFormat", "{0} (성유물 획득)"), RelicDisplayName),
				RelicRewardBackgroundImage);
			RelicRewardRow->OnRewardRowClicked.AddDynamic(this, &UCNF_CombatRewardScreen::OnRelicClicked);

			if (UVerticalBoxSlot* VSlot = RewardListContainer->AddChildToVerticalBox(RelicRewardRow))
			{
				VSlot->SetPadding(FMargin(0.f, RewardRowSpacing, 0.f, RewardRowSpacing));
				VSlot->SetHorizontalAlignment(HAlign_Fill);
			}
		}
	}

	// ─── 4. 카드 보상 행 (Card Reward Draft) ──────────────────────────────────────
	if (CachedReward.CardDraftOptions.Num() > 0)
	{
		CardRewardRow = CreateWidget<UCNF_RewardRowWidget>(this, RewardRowWidgetClass);
		if (CardRewardRow)
		{
			CardRewardRow->SetupRow(
				CNFLOC("UI.Reward.CardAdd", "카드 보상 추가 (3장 중 1장 선택)"),
				CardRewardBackgroundImage);
			CardRewardRow->OnRewardRowClicked.AddDynamic(this, &UCNF_CombatRewardScreen::OnCardClicked);

			if (UVerticalBoxSlot* VSlot = RewardListContainer->AddChildToVerticalBox(CardRewardRow))
			{
				VSlot->SetPadding(FMargin(0.f, RewardRowSpacing, 0.f, RewardRowSpacing));
				VSlot->SetHorizontalAlignment(HAlign_Fill);
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 보상 화면 구성 완료: Gold=%d, 물약=%s, 유물=%s, 카드후보=%d장"),
		CachedReward.GoldReward,
		CachedReward.bHasPotionReward ? *CachedReward.PotionIDReward.ToString() : TEXT("없음"),
		CachedReward.bHasRelicReward ? *CachedReward.RelicReward.RelicID.ToString() : TEXT("없음"),
		CachedReward.CardDraftOptions.Num());
}

void UCNF_CombatRewardScreen::OnGoldClicked()
{
	if (bGoldClaimed) return;
	bGoldClaimed = true;
	UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::GoldChanged);

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->AddGold(CachedReward.GoldReward);
		UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 골드 수령: +%dG (현재 총 %dG)"), CachedReward.GoldReward, GI->PlayerGold);
	}

	// 🛡️ 호스트(리슨 서버) 환경에서 Server_ConfirmRoomReward 호출 시 골드 2중 지급 치트 방어
	if (ACNF_NodeManager* NM = ACNF_NodeManager::Get(this))
	{
		NM->PendingRoomReward.GoldReward = 0;
	}

	if (GoldRewardRow)
	{
		GoldRewardRow->MarkClaimed(FText::Format(CNFLOC("UI.Reward.GoldClaimed", "+{0} 골드 (수령 완료)"), FText::AsNumber(CachedReward.GoldReward)));
	}
}

void UCNF_CombatRewardScreen::OnPotionClicked()
{
	if (bPotionClaimed) return;

	APlayerController* PC = GetOwningPlayer();
	ACNF_CharacterBase* PlayerChar = PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
	if (PlayerChar)
	{
		if (UCNF_PotionComponent* PotionComp = PlayerChar->FindComponentByClass<UCNF_PotionComponent>())
		{
			const FName ClaimedPotionID = CachedReward.PotionIDReward;
			const bool bEquipped = PotionComp->EquipPotion(ClaimedPotionID);
			if (bEquipped)
			{
				if (UWorld* World = GetWorld())
				{
					World->GetTimerManager().ClearTimer(PotionFeedbackTimerHandle);
				}

				bPotionClaimed = true;
				CachedReward.bHasPotionReward = false;
				CachedReward.PotionIDReward = NAME_None;

				if (ACNF_NodeManager* NM = ACNF_NodeManager::Get(this))
				{
					NM->PendingRoomReward.bHasPotionReward = false;
					NM->PendingRoomReward.PotionIDReward = NAME_None;
				}

				UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 포션 장착 완료: %s"), *ClaimedPotionID.ToString());

				if (PotionRewardRow)
				{
					PotionRewardRow->MarkClaimed(CNFLOC("UI.Reward.PotionEquipped", "물약 (장착 완료)"));
				}
				return;
			}
			else
			{
				UE_LOG(LogCNF, Warning, TEXT("[CombatRewardScreen] 포션 슬롯이 가득 차 장착할 수 없습니다."));

				if (PotionRewardRow)
				{
					PotionRewardRow->SetRowTextWithColor(CNFLOC("UI.Reward.PotionFull", "물약 슬롯 가득 참 (수령 불가)"), FLinearColor(1.0f, 0.2f, 0.2f, 1.0f));
					PotionRewardRow->SetRowEnabled(false);
				}

				if (UWorld* World = GetWorld())
				{
					World->GetTimerManager().ClearTimer(PotionFeedbackTimerHandle);
					World->GetTimerManager().SetTimer(PotionFeedbackTimerHandle, this, &UCNF_CombatRewardScreen::ResetPotionRewardText, 1.5f, false);
				}
			}
		}
	}
}

void UCNF_CombatRewardScreen::ResetPotionRewardText()
{
	if (bPotionClaimed) return;

	if (PotionRewardRow)
	{
		// 색은 건드리지 않는다 - 경고(빨강)로 바뀌기 전 WBP 기본 텍스트 색으로 자연스럽게 돌아간다.
		PotionRewardRow->SetRowText(
			OriginalPotionRewardText.IsEmpty() ? CNFLOC("UI.Reward.PotionAvailable", "물약 (수령 가능)") : OriginalPotionRewardText);
		PotionRewardRow->SetRowEnabled(true);
	}
}

void UCNF_CombatRewardScreen::OnRelicClicked()
{
	if (bRelicClaimed) return;
	bRelicClaimed = true;
	UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::RelicAcquire);

	const FName RelicID = CachedReward.RelicReward.RelicID;

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->AcquiredRelicIDs.AddUnique(RelicID);

		// 아카식 도감(Codex) 성유물 자동 해금
		if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
		{
			SaveSub->UnlockCodexItem(RelicID, FName(TEXT("Relic")));
		}
		GI->SaveSession();
	}

	APlayerController* PC = GetOwningPlayer();
	ACNF_CharacterBase* PlayerChar = PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
	if (PlayerChar)
	{
		if (UCNF_RelicComponent* RelicComp = PlayerChar->FindComponentByClass<UCNF_RelicComponent>())
		{
			FCNF_RelicItem Item;
			Item.RelicID = RelicID;
			RelicComp->Relics.Add(Item);
			RelicComp->ProcessOnAcquireEffects(Item);
			RelicComp->OnRelicObtained.Broadcast(Item);
			RelicComp->OnRelicsChanged.Broadcast();
		}
	}

	if (RelicRewardRow)
	{
		RelicRewardRow->MarkClaimed(CNFLOC("UI.Reward.RelicDone", "성유물 (획득 완료)"));
	}

	// 🛡️ 호스트(리슨 서버) 환경에서 Server_ConfirmRoomReward 호출 시 성유물 2중 지급 치트 방어
	if (ACNF_NodeManager* NM = ACNF_NodeManager::Get(this))
	{
		NM->PendingRoomReward.bHasRelicReward = false;
		NM->PendingRoomReward.RelicReward.RelicID = NAME_None;
	}

	UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 성유물 수령 완료: %s"), *RelicID.ToString());
}

void UCNF_CombatRewardScreen::OnCardClicked()
{
	if (bCardClaimed || (CardRewardRow && !CardRewardRow->IsRowEnabled()))
	{
		return;
	}

	if (CardRewardRow)
	{
		CardRewardRow->SetRowEnabled(false);
	}

	OnCardDraftRequested.Broadcast(CachedReward.CardDraftOptions);
	UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 카드 보상 드래프트 요청"));
}

void UCNF_CombatRewardScreen::MarkCardRewardClaimed(FName InChosenCardID)
{
	ClaimedCardID = InChosenCardID;
	bCardClaimed = true;
	if (CardRewardRow)
	{
		CardRewardRow->MarkClaimed(CNFLOC("UI.Reward.CardDone", "카드 보상 (선택 완료)"));
	}
	if (Text_Proceed)
	{
		Text_Proceed->SetText(CNFLOC("UI.Common.Proceed", "진행"));
	}
	if (Btn_Proceed)
	{
		Btn_Proceed->SetIsEnabled(true);
	}
	UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 카드 보상 수령 완료 처리됨: %s"), *ClaimedCardID.ToString());
}

void UCNF_CombatRewardScreen::ReEnableCardRewardButton()
{
	if (!bCardClaimed && CardRewardRow)
	{
		CardRewardRow->SetRowEnabled(true);
		UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 카드 드래프트 스킵 복귀 ➔ 카드 버튼 재활성화"));
	}
}

void UCNF_CombatRewardScreen::OnProceedClicked()
{
	if (bProceedClicked)
	{
		return;
	}
	bProceedClicked = true;

	if (Btn_Proceed)
	{
		Btn_Proceed->SetIsEnabled(false);
	}

	// 미수령한 골드가 있으면 자동으로 유저에게 지급 (골드 유실 방지 UX)
	if (!bGoldClaimed && CachedReward.GoldReward > 0)
	{
		OnGoldClicked();
	}

	// 미수령한 성유물이 있으면 자동으로 유저에게 지급 (성유물 유실 방지 UX)
	if (!bRelicClaimed && CachedReward.bHasRelicReward && !CachedReward.RelicReward.RelicID.IsNone())
	{
		OnRelicClicked();
	}

	// 🔊 [넘기기 전용 효과음] 카드를 선택하지 않고 넘겼을 때 취소/스킵 효과음 재생
	if (!bCardClaimed)
	{
		UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::ModalClose);
	}

	UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 계속 진행하기 (PROCEED) 클릭 ➔ 다음 층 전이 (선택 카드=%s)"), *ClaimedCardID.ToString());
	OnCombatRewardProceeded.Broadcast();

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->SaveSession();
	}

	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		const FName CardToConfirm = bCardClaimed ? ClaimedCardID : NAME_None;
		PC->Server_ConfirmRoomReward(CardToConfirm);
	}

	ClosePopup();
}

UCNF_GameInstance* UCNF_CombatRewardScreen::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}
