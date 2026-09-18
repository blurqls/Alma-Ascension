// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CombatRewardScreen.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "UI/Dungeon/CNF_CardRewardDraft.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_NodeManager.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
#include "Component/CNF_PotionComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Data/CNF_RelicDataRow.h"
#include "Data/CNF_PotionDataRow.h"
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

	if (GoldRewardButton)   GoldRewardButton->OnClicked.RemoveAll(this);
	if (PotionRewardButton) PotionRewardButton->OnClicked.RemoveAll(this);
	if (RelicRewardButton)  RelicRewardButton->OnClicked.RemoveAll(this);
	if (CardRewardButton)   CardRewardButton->OnClicked.RemoveAll(this);

	Super::NativeDestruct();
}

void UCNF_CombatRewardScreen::SetupRewards(const FCNF_BattleReward& InReward)
{
	CachedReward = InReward;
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

	if (GoldRewardButton)
	{
		GoldRewardButton->OnClicked.RemoveAll(this);
	}
	if (PotionRewardButton)
	{
		PotionRewardButton->OnClicked.RemoveAll(this);
	}
	if (RelicRewardButton)
	{
		RelicRewardButton->OnClicked.RemoveAll(this);
	}
	if (CardRewardButton)
	{
		CardRewardButton->OnClicked.RemoveAll(this);
	}

	RewardListContainer->ClearChildren();

	// ─── 1. 골드 보상 행 (Gold Reward) ──────────────────────────────────────────
	if (CachedReward.GoldReward > 0)
	{
		USizeBox* RowSizeBox = NewObject<USizeBox>(this);
		RowSizeBox->SetHeightOverride(56.f);

		GoldRewardButton = NewObject<UButton>(this);
		GoldRewardButton->OnClicked.AddDynamic(this, &UCNF_CombatRewardScreen::OnGoldClicked);

		// 네온 골드 스타일
		FButtonStyle BtnStyle = GoldRewardButton->GetStyle();
		BtnStyle.Normal.TintColor = FSlateColor(FLinearColor(0.08f, 0.12f, 0.22f, 0.95f));
		BtnStyle.Hovered.TintColor = FSlateColor(FLinearColor(0.15f, 0.22f, 0.38f, 1.0f));
		BtnStyle.Pressed.TintColor = FSlateColor(FLinearColor(0.05f, 0.08f, 0.15f, 1.0f));
		BtnStyle.Disabled.TintColor = FSlateColor(FLinearColor(0.04f, 0.06f, 0.10f, 0.6f));
		GoldRewardButton->SetStyle(BtnStyle);

		GoldRewardText = NewObject<UTextBlock>(this);
		GoldRewardText->SetText(FText::Format(CNFLOC("UI.Reward.GoldFormat", "+{0} 골드 획득"), FText::AsNumber(CachedReward.GoldReward)));
		FSlateFontInfo Font = GoldRewardText->GetFont();
		Font.Size = 18;
		GoldRewardText->SetFont(Font);
		GoldRewardText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.84f, 0.0f, 1.0f))); // 골드

		GoldRewardButton->AddChild(GoldRewardText);
		RowSizeBox->AddChild(GoldRewardButton);

		if (UVerticalBoxSlot* VSlot = RewardListContainer->AddChildToVerticalBox(RowSizeBox))
		{
			VSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 6.f));
			VSlot->SetHorizontalAlignment(HAlign_Fill);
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

		USizeBox* RowSizeBox = NewObject<USizeBox>(this);
		RowSizeBox->SetHeightOverride(56.f);

		PotionRewardButton = NewObject<UButton>(this);
		PotionRewardButton->OnClicked.AddDynamic(this, &UCNF_CombatRewardScreen::OnPotionClicked);

		FButtonStyle BtnStyle = PotionRewardButton->GetStyle();
		BtnStyle.Normal.TintColor = FSlateColor(FLinearColor(0.06f, 0.15f, 0.12f, 0.95f));
		BtnStyle.Hovered.TintColor = FSlateColor(FLinearColor(0.10f, 0.25f, 0.20f, 1.0f));
		BtnStyle.Pressed.TintColor = FSlateColor(FLinearColor(0.04f, 0.10f, 0.08f, 1.0f));
		BtnStyle.Disabled.TintColor = FSlateColor(FLinearColor(0.04f, 0.06f, 0.10f, 0.6f));
		PotionRewardButton->SetStyle(BtnStyle);

		PotionRewardText = NewObject<UTextBlock>(this);
		OriginalPotionRewardText = FText::Format(CNFLOC("UI.Reward.PotionFormat", "🧪  {0} 물약 획득"), PotionDisplayName);
		PotionRewardText->SetText(OriginalPotionRewardText);
		FSlateFontInfo Font = PotionRewardText->GetFont();
		Font.Size = 18;
		PotionRewardText->SetFont(Font);
		PotionRewardText->SetColorAndOpacity(FSlateColor(FLinearColor(0.0f, 1.0f, 0.65f, 1.0f))); // 네온 그린

		PotionRewardButton->AddChild(PotionRewardText);
		RowSizeBox->AddChild(PotionRewardButton);

		if (UVerticalBoxSlot* VSlot = RewardListContainer->AddChildToVerticalBox(RowSizeBox))
		{
			VSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 6.f));
			VSlot->SetHorizontalAlignment(HAlign_Fill);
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

		USizeBox* RowSizeBox = NewObject<USizeBox>(this);
		RowSizeBox->SetHeightOverride(56.f);

		RelicRewardButton = NewObject<UButton>(this);
		RelicRewardButton->OnClicked.AddDynamic(this, &UCNF_CombatRewardScreen::OnRelicClicked);

		FButtonStyle BtnStyle = RelicRewardButton->GetStyle();
		BtnStyle.Normal.TintColor = FSlateColor(FLinearColor(0.12f, 0.08f, 0.22f, 0.95f));
		BtnStyle.Hovered.TintColor = FSlateColor(FLinearColor(0.20f, 0.14f, 0.35f, 1.0f));
		BtnStyle.Pressed.TintColor = FSlateColor(FLinearColor(0.08f, 0.05f, 0.15f, 1.0f));
		BtnStyle.Disabled.TintColor = FSlateColor(FLinearColor(0.04f, 0.06f, 0.10f, 0.6f));
		RelicRewardButton->SetStyle(BtnStyle);

		RelicRewardText = NewObject<UTextBlock>(this);
		RelicRewardText->SetText(FText::Format(CNFLOC("UI.Reward.RelicFormat", "💎  {0} (성유물 획득)"), RelicDisplayName));
		FSlateFontInfo Font = RelicRewardText->GetFont();
		Font.Size = 18;
		RelicRewardText->SetFont(Font);
		RelicRewardText->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.4f, 1.0f, 1.0f))); // 네온 퍼플

		RelicRewardButton->AddChild(RelicRewardText);
		RowSizeBox->AddChild(RelicRewardButton);

		if (UVerticalBoxSlot* VSlot = RewardListContainer->AddChildToVerticalBox(RowSizeBox))
		{
			VSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 6.f));
			VSlot->SetHorizontalAlignment(HAlign_Fill);
		}
	}

	// ─── 4. 카드 보상 행 (Card Reward Draft) ──────────────────────────────────────
	if (CachedReward.CardDraftOptions.Num() > 0)
	{
		USizeBox* RowSizeBox = NewObject<USizeBox>(this);
		RowSizeBox->SetHeightOverride(56.f);

		CardRewardButton = NewObject<UButton>(this);
		CardRewardButton->OnClicked.AddDynamic(this, &UCNF_CombatRewardScreen::OnCardClicked);

		FButtonStyle BtnStyle = CardRewardButton->GetStyle();
		BtnStyle.Normal.TintColor = FSlateColor(FLinearColor(0.08f, 0.16f, 0.25f, 0.95f));
		BtnStyle.Hovered.TintColor = FSlateColor(FLinearColor(0.12f, 0.25f, 0.40f, 1.0f));
		BtnStyle.Pressed.TintColor = FSlateColor(FLinearColor(0.05f, 0.10f, 0.18f, 1.0f));
		BtnStyle.Disabled.TintColor = FSlateColor(FLinearColor(0.04f, 0.06f, 0.10f, 0.6f));
		CardRewardButton->SetStyle(BtnStyle);

		CardRewardText = NewObject<UTextBlock>(this);
		CardRewardText->SetText(CNFLOC("UI.Reward.CardAdd", "🃏  카드 보상 추가 (3장 중 1장 선택)"));
		FSlateFontInfo Font = CardRewardText->GetFont();
		Font.Size = 18;
		CardRewardText->SetFont(Font);
		CardRewardText->SetColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.95f, 1.0f, 1.0f))); // 네온 시안

		CardRewardButton->AddChild(CardRewardText);
		RowSizeBox->AddChild(CardRewardButton);

		if (UVerticalBoxSlot* VSlot = RewardListContainer->AddChildToVerticalBox(RowSizeBox))
		{
			VSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 6.f));
			VSlot->SetHorizontalAlignment(HAlign_Fill);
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

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->PlayerGold += CachedReward.GoldReward;
		UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 골드 수령: +%dG (현재 총 %dG)"), CachedReward.GoldReward, GI->PlayerGold);
	}

	if (GoldRewardText)
	{
		GoldRewardText->SetText(FText::Format(CNFLOC("UI.Reward.GoldClaimed", "+{0} 골드 (수령 완료)"), FText::AsNumber(CachedReward.GoldReward)));
		GoldRewardText->SetColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f, 0.8f)));
	}
	if (GoldRewardButton)
	{
		GoldRewardButton->SetIsEnabled(false);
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
			const bool bEquipped = PotionComp->EquipPotion(CachedReward.PotionIDReward);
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

				UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 포션 장착 완료: %s"), *CachedReward.PotionIDReward.ToString());

				if (PotionRewardText)
				{
					PotionRewardText->SetText(CNFLOC("UI.Reward.PotionEquipped", "🧪  물약 (장착 완료)"));
					PotionRewardText->SetColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f, 0.8f)));
				}
				if (PotionRewardButton)
				{
					PotionRewardButton->SetIsEnabled(false);
				}
				return;
			}
			else
			{
				UE_LOG(LogCNF, Warning, TEXT("[CombatRewardScreen] 포션 슬롯이 가득 차 장착할 수 없습니다."));

				if (PotionRewardText)
				{
					PotionRewardText->SetText(CNFLOC("UI.Reward.PotionFull", "⚠️  물약 슬롯 가득 참 (수령 불가)"));
					PotionRewardText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.2f, 0.2f, 1.0f)));
				}
				if (PotionRewardButton)
				{
					PotionRewardButton->SetIsEnabled(false);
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

	if (PotionRewardText)
	{
		PotionRewardText->SetText(OriginalPotionRewardText.IsEmpty() ? CNFLOC("UI.Reward.PotionAvailable", "🧪  물약 (수령 가능)") : OriginalPotionRewardText);
		PotionRewardText->SetColorAndOpacity(FSlateColor(FLinearColor(0.0f, 1.0f, 0.65f, 1.0f)));
	}
	if (PotionRewardButton)
	{
		PotionRewardButton->SetIsEnabled(true);
	}
}

void UCNF_CombatRewardScreen::OnRelicClicked()
{
	if (bRelicClaimed) return;
	bRelicClaimed = true;

	const FName RelicID = CachedReward.RelicReward.RelicID;

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->AcquiredRelicIDs.AddUnique(RelicID);

		// 아카식 도감(Codex) 성유물 자동 해금
		if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
		{
			SaveSub->UnlockCodexItem(RelicID, FName(TEXT("Relic")));
		}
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

	if (RelicRewardText)
	{
		RelicRewardText->SetText(CNFLOC("UI.Reward.RelicDone", "💎  성유물 (획득 완료)"));
		RelicRewardText->SetColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f, 0.8f)));
	}
	if (RelicRewardButton)
	{
		RelicRewardButton->SetIsEnabled(false);
	}
	UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 성유물 수령 완료: %s"), *RelicID.ToString());
}

void UCNF_CombatRewardScreen::OnCardClicked()
{
	if (bCardClaimed || (CardRewardButton && !CardRewardButton->GetIsEnabled()))
	{
		return;
	}

	if (CardRewardButton)
	{
		CardRewardButton->SetIsEnabled(false);
	}

	OnCardDraftRequested.Broadcast(CachedReward.CardDraftOptions);
	UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 카드 보상 드래프트 요청"));
}

void UCNF_CombatRewardScreen::MarkCardRewardClaimed(FName InChosenCardID)
{
	ClaimedCardID = InChosenCardID;
	bCardClaimed = true;
	if (CardRewardText)
	{
		CardRewardText->SetText(CNFLOC("UI.Reward.CardDone", "🃏  카드 보상 (선택 완료)"));
		CardRewardText->SetColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f, 0.8f)));
	}
	if (CardRewardButton)
	{
		CardRewardButton->SetIsEnabled(false);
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
	if (!bCardClaimed && CardRewardButton)
	{
		CardRewardButton->SetIsEnabled(true);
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

	UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 계속 진행하기 (PROCEED) 클릭 ➔ 다음 층 전이 (선택 카드=%s)"), *ClaimedCardID.ToString());
	OnCombatRewardProceeded.Broadcast();

	if (UCNF_GameInstance* GI = GetCNFGameInstance())
	{
		GI->SaveSession();
	}

	const ACNF_NodeManager* NM = ACNF_NodeManager::Get(this);
	if (NM && NM->IsAwaitingRewardChoice())
	{
		if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
		{
			PC->Server_ConfirmRoomReward(ClaimedCardID);
		}
	}
	else
	{
		UE_LOG(LogCNF, Log, TEXT("[CombatRewardScreen] 이벤트방 또는 비보상 노드: Server_ConfirmRoomReward 호출 생략"));
	}

	ClosePopup();
}

UCNF_GameInstance* UCNF_CombatRewardScreen::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}
