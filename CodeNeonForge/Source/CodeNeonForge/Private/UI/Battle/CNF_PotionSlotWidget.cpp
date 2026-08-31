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
			// 빈 칸: 아이콘 숨김(레이아웃은 유지).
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

	UE_LOG(LogTemp, Warning, TEXT("[PotionSlot] Clicked. SlotIndex=%d, PotionID=%s, Comp=%s"),
		SlotIndex, *PotionID.ToString(), PotionComp ? TEXT("OK") : TEXT("NULL"));

	if (!PotionComp)
	{
		return;
	}

	// 타겟은 nullptr → UsePotion 내부에서 BattleManager 기본 적 대상을 자동으로 사용한다.
	// 사용에 성공하면 컴포넌트가 OnPotionUsed를 브로드캐스트해 PotionBar가 자동 갱신된다.
	const bool bUsed = PotionComp->UsePotion(SlotIndex, nullptr);
	UE_LOG(LogTemp, Warning, TEXT("[PotionSlot] UsePotion 결과=%s (실패면: 슬롯 빔 / DataTable 미지정 / PotionID 행 없음)"),
		bUsed ? TEXT("성공") : TEXT("실패"));
}
