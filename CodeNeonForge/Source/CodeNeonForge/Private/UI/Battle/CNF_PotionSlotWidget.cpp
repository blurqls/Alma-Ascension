// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Battle/CNF_PotionSlotWidget.h"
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

	APawn* Pawn = GetOwningPlayerPawn();
	UCNF_PotionComponent* PotionComp = Pawn ? Pawn->FindComponentByClass<UCNF_PotionComponent>() : nullptr;
	if (!PotionComp)
	{
		return;
	}

	// 타겟은 nullptr → UsePotion 내부에서 BattleManager 기본 적 대상을 자동으로 사용한다.
	// 사용에 성공하면 컴포넌트가 OnPotionUsed를 브로드캐스트해 PotionBar가 자동 갱신된다.
	PotionComp->UsePotion(SlotIndex, nullptr);
}
