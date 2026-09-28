// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Battle/CNF_PotionSlotWidget.h"
#include "Character/CNF_PlayerController.h"
#include "Component/CNF_PotionComponent.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "GameFramework/Pawn.h"

void UCNF_PotionSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Potion)
	{
		Btn_Potion->OnClicked.AddUniqueDynamic(this, &UCNF_PotionSlotWidget::OnSlotClicked);
	}
}

void UCNF_PotionSlotWidget::NativeDestruct()
{
	if (Btn_Potion)
	{
		Btn_Potion->OnClicked.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UCNF_PotionSlotWidget::SetupSlot(int32 InSlotIndex, FName InPotionID, UTexture2D* InIcon)
{
	SlotIndex = InSlotIndex;
	PotionID  = InPotionID;

	const bool bHasPotion = !PotionID.IsNone();

	// 빈 슬롯은 위젯 자체를 접는다(안 보이고 자리도 차지 안 함) → 포션 개수만큼만 슬롯이 보인다.
	SetVisibility(bHasPotion ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	if (Image_Icon)
	{
		if (bHasPotion && InIcon)
		{
			Image_Icon->SetBrushFromTexture(InIcon);
			Image_Icon->SetColorAndOpacity(FLinearColor::White);
			Image_Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			// 포션은 있는데 아이콘 에셋이 없을 때만 아이콘을 숨긴다(슬롯은 보임).
			Image_Icon->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (Btn_Potion)
	{
		Btn_Potion->SetIsEnabled(bHasPotion);
	}
}

void UCNF_PotionSlotWidget::OnSlotClicked()
{
	if (SlotIndex < 0 || PotionID.IsNone())
	{
		return;
	}

	// 🛡️ 물약 사용 클릭 즉시 버튼을 잠가 네트워크 레이턴시 중 연타로 인한 중복 RPC 전송 방어
	if (Btn_Potion)
	{
		Btn_Potion->SetIsEnabled(false);
	}

	// 1. 플레이어 컨트롤러를 통한 Server RPC 라우팅 (서버 턴 검증, 생존 검증 및 네트워크 동기화)
	if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(GetOwningPlayer()))
	{
		PC->Server_UsePotion(SlotIndex, nullptr);
		return;
	}

	// 2. 컨트롤러가 없는 에디터/독립 환경 폴백
	APawn* Pawn = GetOwningPlayerPawn();
	UCNF_PotionComponent* PotionComp = Pawn ? Pawn->FindComponentByClass<UCNF_PotionComponent>() : nullptr;
	if (PotionComp)
	{
		PotionComp->UsePotion(SlotIndex, nullptr);
	}
}
