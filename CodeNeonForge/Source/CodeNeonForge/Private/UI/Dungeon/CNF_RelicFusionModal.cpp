// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_RelicFusionModal.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Core/CNF_GameInstance.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Character/CNF_CharacterBase.h"
#include "Component/CNF_RelicComponent.h"
#include "Data/CNF_RelicDataRow.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "CodeNeonForge.h"

UCNF_RelicFusionModal::UCNF_RelicFusionModal(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UDataTable> RelicDTFinder(TEXT("/Game/Data/DT_RelicData"));
	if (RelicDTFinder.Succeeded())
	{
		RelicDataTable = RelicDTFinder.Object;
	}
}

void UCNF_RelicFusionModal::ClosePopup()
{
	if (!bFusionCompleted)
	{
		OnFusionCancelled.Broadcast();
	}
	Super::ClosePopup();
}

void UCNF_RelicFusionModal::NativeConstruct()
{
	Super::NativeConstruct();

	SelectedRelicIDs.Init(NAME_None, 3);

	if (!RelicDataTable)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			RelicDataTable = GI->GetRelicDataTable();
		}
	}

	if (Btn_Slot_1)
	{
		Btn_Slot_1->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::OnSlot1Clicked);
		Btn_Slot_1->OnClicked.AddUniqueDynamic(this, &UCNF_RelicFusionModal::OnSlot1Clicked);
	}
	if (Btn_Slot_2)
	{
		Btn_Slot_2->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::OnSlot2Clicked);
		Btn_Slot_2->OnClicked.AddUniqueDynamic(this, &UCNF_RelicFusionModal::OnSlot2Clicked);
	}
	if (Btn_Slot_3)
	{
		Btn_Slot_3->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::OnSlot3Clicked);
		Btn_Slot_3->OnClicked.AddUniqueDynamic(this, &UCNF_RelicFusionModal::OnSlot3Clicked);
	}
	if (Btn_Synthesize)
	{
		Btn_Synthesize->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::OnSynthesizeButtonClicked);
		Btn_Synthesize->OnClicked.AddUniqueDynamic(this, &UCNF_RelicFusionModal::OnSynthesizeButtonClicked);
		Btn_Synthesize->SetIsEnabled(false); // 재료 3개 채워지기 전 비활성화
	}
	if (Btn_Cancel)
	{
		Btn_Cancel->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::OnCancelButtonClicked);
		Btn_Cancel->OnClicked.AddUniqueDynamic(this, &UCNF_RelicFusionModal::OnCancelButtonClicked);
	}
	if (Text_ModalTitle)
	{
		Text_ModalTitle->SetText(CNFLOC("UI.RelicFusion.Title", "성유물 연금술 (3개 합성 연성)"));
	}

	UpdateSlotVisuals();
	RefreshOwnedRelics();
}

void UCNF_RelicFusionModal::NativeDestruct()
{
	if (Btn_Slot_1)
	{
		Btn_Slot_1->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::OnSlot1Clicked);
	}
	if (Btn_Slot_2)
	{
		Btn_Slot_2->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::OnSlot2Clicked);
	}
	if (Btn_Slot_3)
	{
		Btn_Slot_3->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::OnSlot3Clicked);
	}
	if (Btn_Synthesize)
	{
		Btn_Synthesize->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::OnSynthesizeButtonClicked);
	}
	if (Btn_Cancel)
	{
		Btn_Cancel->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::OnCancelButtonClicked);
	}

	for (const FCNF_RelicFusionEntry& Entry : ActiveRelicEntries)
	{
		if (Entry.ItemButton)
		{
			Entry.ItemButton->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::HandleRelicItemClicked);
		}
	}
	ActiveRelicEntries.Empty();

	Super::NativeDestruct();
}

void UCNF_RelicFusionModal::OnLanguageRefreshed_Implementation()
{
	// 소지 성유물 목록(이름/설명)과 슬롯을 현재 언어로 다시 그린다.
	RefreshOwnedRelics();
	UpdateSlotVisuals();
}

void UCNF_RelicFusionModal::RefreshOwnedRelics()
{
	if (!ScrollBox_OwnedRelics)
	{
		return;
	}

	for (const FCNF_RelicFusionEntry& Entry : ActiveRelicEntries)
	{
		if (Entry.ItemButton)
		{
			Entry.ItemButton->OnClicked.RemoveDynamic(this, &UCNF_RelicFusionModal::HandleRelicItemClicked);
		}
	}
	ScrollBox_OwnedRelics->ClearChildren();
	ActiveRelicEntries.Empty();

	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return;
	}

	if (!RelicDataTable)
	{
		RelicDataTable = GI->GetRelicDataTable();
	}

	// 현재 슬롯에 등록되지 않은 소지 성유물만 리스트에 전시
	TArray<FName> AvailableRelics = GI->AcquiredRelicIDs;
	for (const FName& SelectedID : SelectedRelicIDs)
	{
		if (!SelectedID.IsNone())
		{
			AvailableRelics.RemoveSingle(SelectedID);
		}
	}

	for (const FName& RelicID : AvailableRelics)
	{
		if (RelicID.IsNone())
		{
			continue;
		}

		const FCNF_RelicDataRow* Row = RelicDataTable ? RelicDataTable->FindRow<FCNF_RelicDataRow>(RelicID, TEXT("RelicFusion")) : nullptr;

		USizeBox* RowSizeBox = NewObject<USizeBox>(this);
		RowSizeBox->SetMinDesiredHeight(52.f);

		UButton* ItemButton = NewObject<UButton>(this);
		FButtonStyle BtnStyle = ItemButton->GetStyle();
		BtnStyle.Normal.TintColor = FSlateColor(FLinearColor(0.08f, 0.12f, 0.22f, 0.95f));
		BtnStyle.Hovered.TintColor = FSlateColor(FLinearColor(0.18f, 0.28f, 0.48f, 1.0f));
		BtnStyle.Pressed.TintColor = FSlateColor(FLinearColor(0.04f, 0.08f, 0.16f, 1.0f));
		ItemButton->SetStyle(BtnStyle);

		UHorizontalBox* HBox = NewObject<UHorizontalBox>(this);

		UImage* IconImage = NewObject<UImage>(this);
		if (Row && !Row->RelicIcon.IsNull())
		{
			if (UTexture2D* Tex = Row->RelicIcon.LoadSynchronous())
			{
				IconImage->SetBrushFromTexture(Tex);
			}
		}
		if (UHorizontalBoxSlot* IconSlot = HBox->AddChildToHorizontalBox(IconImage))
		{
			IconSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
			IconSlot->SetPadding(FMargin(12.f, 6.f));
			IconSlot->SetVerticalAlignment(VAlign_Center);
		}

		UVerticalBox* VBox = NewObject<UVerticalBox>(this);
		UTextBlock* NameText = NewObject<UTextBlock>(this);
		NameText->SetText(Row ? Row->RelicName : FText::FromName(RelicID));
		FSlateFontInfo NameFont = NameText->GetFont();
		NameFont.Size = 15;
		NameText->SetFont(NameFont);
		NameText->SetColorAndOpacity(FSlateColor(FLinearColor(0.2f, 0.85f, 1.0f, 1.0f))); // 사이버 네온 시안

		UTextBlock* DescText = NewObject<UTextBlock>(this);
		DescText->SetText(Row ? Row->Description : FText::GetEmpty());
		DescText->SetAutoWrapText(true);
		FSlateFontInfo DescFont = DescText->GetFont();
		DescFont.Size = 11;
		DescText->SetFont(DescFont);
		DescText->SetColorAndOpacity(FSlateColor(FLinearColor(0.8f, 0.8f, 0.8f, 0.85f)));

		VBox->AddChildToVerticalBox(NameText);
		VBox->AddChildToVerticalBox(DescText);

		if (UHorizontalBoxSlot* TextSlot = HBox->AddChildToHorizontalBox(VBox))
		{
			TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			TextSlot->SetPadding(FMargin(6.f, 4.f));
			TextSlot->SetVerticalAlignment(VAlign_Center);
		}

		ItemButton->AddChild(HBox);
		RowSizeBox->AddChild(ItemButton);

		ItemButton->OnClicked.AddUniqueDynamic(this, &UCNF_RelicFusionModal::HandleRelicItemClicked);

		FCNF_RelicFusionEntry Entry;
		Entry.ItemButton = ItemButton;
		Entry.RelicID = RelicID;
		ActiveRelicEntries.Add(Entry);

		ScrollBox_OwnedRelics->AddChild(RowSizeBox);
	}

	UE_LOG(LogCNF, Log, TEXT("[RelicFusionModal] 소지 성유물 %d개 갱신 완료"), AvailableRelics.Num());
}

void UCNF_RelicFusionModal::HandleRelicItemClicked()
{
	for (const FCNF_RelicFusionEntry& Entry : ActiveRelicEntries)
	{
		if (Entry.ItemButton && Entry.ItemButton->IsHovered())
		{
			AddRelicToSlot(Entry.RelicID);
			break;
		}
	}
}

bool UCNF_RelicFusionModal::AddRelicToSlot(FName InRelicID)
{
	if (InRelicID.IsNone())
	{
		return false;
	}

	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI)
	{
		return false;
	}

	// 🛡️ [치트 방어] 플레이어가 실제 보유한 해당 성유물의 개수를 초과하여 슬롯에 등록할 수 없도록 검증
	int32 OwnedCount = 0;
	for (const FName& RelicID : GI->AcquiredRelicIDs)
	{
		if (RelicID == InRelicID)
		{
			++OwnedCount;
		}
	}

	int32 SlottedCount = 0;
	for (int32 i = 0; i < 3; ++i)
	{
		if (SelectedRelicIDs.IsValidIndex(i) && SelectedRelicIDs[i] == InRelicID)
		{
			++SlottedCount;
		}
	}

	if (SlottedCount >= OwnedCount)
	{
		UE_LOG(LogCNF, Warning, TEXT("[RelicFusionModal] 슬롯 중복 등록 차단: 보유 수량(%d)을 초과하여 등록할 수 없습니다."), OwnedCount);
		return false;
	}

	// 빈 슬롯(인덱스 0~2) 찾기
	for (int32 i = 0; i < 3; ++i)
	{
		if (SelectedRelicIDs[i].IsNone())
		{
			SelectedRelicIDs[i] = InRelicID;
			UpdateSlotVisuals();
			RefreshOwnedRelics();
			UE_LOG(LogCNF, Log, TEXT("[RelicFusionModal] 재료 슬롯 %d번에 등록: %s"), i + 1, *InRelicID.ToString());
			return true;
		}
	}

	return false; // 모든 슬롯이 꽉 참
}

void UCNF_RelicFusionModal::RemoveRelicFromSlot(int32 SlotIndex)
{
	if (SelectedRelicIDs.IsValidIndex(SlotIndex) && !SelectedRelicIDs[SlotIndex].IsNone())
	{
		UE_LOG(LogCNF, Log, TEXT("[RelicFusionModal] 슬롯 %d번에서 제거: %s"), SlotIndex + 1, *SelectedRelicIDs[SlotIndex].ToString());
		SelectedRelicIDs[SlotIndex] = NAME_None;
		UpdateSlotVisuals();
		RefreshOwnedRelics();
	}
}

void UCNF_RelicFusionModal::UpdateSlotVisuals()
{
	bool bAllSlotsFilled = true;

	for (int32 i = 0; i < 3; ++i)
	{
		const FName RelicID = SelectedRelicIDs.IsValidIndex(i) ? SelectedRelicIDs[i] : NAME_None;
		UImage* TargetImage = (i == 0) ? Image_Slot_1 : ((i == 1) ? Image_Slot_2 : Image_Slot_3);

		if (RelicID.IsNone())
		{
			bAllSlotsFilled = false;
			if (TargetImage)
			{
				TargetImage->SetVisibility(ESlateVisibility::Hidden);
			}
		}
		else
		{
			if (TargetImage && RelicDataTable)
			{
				static const FString ContextString(TEXT("RelicFusionSlot"));
				if (const FCNF_RelicDataRow* Row = RelicDataTable->FindRow<FCNF_RelicDataRow>(RelicID, ContextString))
				{
					if (UTexture2D* IconTex = Row->RelicIcon.LoadSynchronous())
					{
						TargetImage->SetBrushFromTexture(IconTex);
						TargetImage->SetVisibility(ESlateVisibility::Visible);
					}
				}
			}
		}
	}

	if (Btn_Synthesize)
	{
		Btn_Synthesize->SetIsEnabled(bAllSlotsFilled);
	}
}

void UCNF_RelicFusionModal::ExecuteRelicFusion()
{
	if (bIsSynthesizing || bFusionCompleted)
	{
		return;
	}

	UCNF_GameInstance* GI = GetCNFGameInstance();
	if (!GI || !RelicDataTable)
	{
		return;
	}

	// 🛡️ 재료 슬롯 3개가 모두 유효한 성유물로 채워졌는지 검증 (미완성 합성 조작 방어)
	if (SelectedRelicIDs.Num() < 3)
	{
		return;
	}

	for (int32 i = 0; i < 3; ++i)
	{
		if (SelectedRelicIDs[i].IsNone())
		{
			UE_LOG(LogCNF, Warning, TEXT("[RelicFusionModal] 재료 슬롯 %d번이 비어있어 합성을 실행할 수 없습니다."), i + 1);
			return;
		}
	}

	// 🛡️ [보안/안전성 강화] 새로운 성유물 추출 후보 풀을 재료 소모 전에 사전 검증
	// 제물로 바친 성유물과 이미 보유 중인 성유물은 후보 풀에서 완전히 제외
	TArray<FName> CandidatePool;
	for (const FName& RowName : RelicDataTable->GetRowNames())
	{
		if (const FCNF_RelicDataRow* Row = RelicDataTable->FindRow<FCNF_RelicDataRow>(RowName, TEXT("RelicFusion")))
		{
			const bool bAlreadyOwned = GI->AcquiredRelicIDs.Contains(RowName);
			const bool bSacrificed = SelectedRelicIDs.Contains(RowName);
			if (!Row->bIsRecipeExclusive && !bAlreadyOwned && !bSacrificed)
			{
				CandidatePool.Add(RowName);
			}
		}
	}

	if (CandidatePool.IsEmpty())
	{
		UE_LOG(LogCNF, Warning, TEXT("[RelicFusionModal] 합성 가능한 유물 후보가 없어(모든 유물 보유 또는 데이터 테이블 미설정) 연성 취소 - 재료 보존"));
		return;
	}

	bIsSynthesizing = true;
	bFusionCompleted = true;

	if (Btn_Synthesize)
	{
		Btn_Synthesize->SetIsEnabled(false);
	}

	// 1. 소지 성유물에서 3개 재료 제거
	for (const FName& RelicID : SelectedRelicIDs)
	{
		if (!RelicID.IsNone())
		{
			GI->AcquiredRelicIDs.RemoveSingle(RelicID);
		}
	}

	// 2. 신규 성유물 추출 및 등록
	const int32 RandIdx = FMath::RandRange(0, CandidatePool.Num() - 1);
	const FName SynthesizedResultID = CandidatePool[RandIdx];
	GI->AcquiredRelicIDs.Add(SynthesizedResultID);
	if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
	{
		SaveSub->UnlockCodexItem(SynthesizedResultID, FName(TEXT("Relic")));
	}

	APlayerController* PC = GetOwningPlayer();
	ACNF_CharacterBase* PlayerChar = PC ? Cast<ACNF_CharacterBase>(PC->GetPawn()) : nullptr;
	if (PlayerChar)
	{
		if (UCNF_RelicComponent* RelicComp = PlayerChar->FindComponentByClass<UCNF_RelicComponent>())
		{
			// 1. 소모된 3개 재료 유물만 안전하게 제거 (저주/시한성 유물 및 기존 유물 보존)
			for (const FName& ConsumedID : SelectedRelicIDs)
			{
				if (!ConsumedID.IsNone())
				{
					for (int32 i = 0; i < RelicComp->Relics.Num(); ++i)
					{
						if (RelicComp->Relics[i].RelicID == ConsumedID)
						{
							RelicComp->Relics.RemoveAt(i);
							break;
						}
					}
				}
			}

			// 2. 신규 합성 유물 등록 및 획득 즉시 효과(최대체력/골드 등) 처리
			if (!SynthesizedResultID.IsNone())
			{
				FCNF_RelicItem NewItem;
				NewItem.RelicID = SynthesizedResultID;
				RelicComp->Relics.Add(NewItem);
				RelicComp->ProcessOnAcquireEffects(NewItem);
				RelicComp->OnRelicObtained.Broadcast(NewItem);
			}

			// 3. UI 갱신 이벤트 방송 (HUD RelicBar 즉시 동기화)
			RelicComp->OnRelicsChanged.Broadcast();

			UE_LOG(LogCNF, Log, TEXT("[RelicFusionModal] 현재 플레이어 RelicComponent 성유물 %d개 재동기화 완료"), RelicComp->Relics.Num());
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[RelicFusionModal] 성유물 합성 연성 완료! 획득: %s"), *SynthesizedResultID.ToString());

	GI->SaveSession();

	OnRelicFusionCompleted.Broadcast(SynthesizedResultID);
	ClosePopup();
}

void UCNF_RelicFusionModal::OnSlot1Clicked()
{
	RemoveRelicFromSlot(0);
}

void UCNF_RelicFusionModal::OnSlot2Clicked()
{
	RemoveRelicFromSlot(1);
}

void UCNF_RelicFusionModal::OnSlot3Clicked()
{
	RemoveRelicFromSlot(2);
}

void UCNF_RelicFusionModal::OnSynthesizeButtonClicked()
{
	ExecuteRelicFusion();
}

void UCNF_RelicFusionModal::OnCancelButtonClicked()
{
	ClosePopup();
}

UCNF_GameInstance* UCNF_RelicFusionModal::GetCNFGameInstance() const
{
	UGameInstance* GI = GetGameInstance();
	return Cast<UCNF_GameInstance>(GI);
}
