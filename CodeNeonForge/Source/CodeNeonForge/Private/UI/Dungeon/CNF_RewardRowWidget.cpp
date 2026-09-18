// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_RewardRowWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "CodeNeonForge.h"

void UCNF_RewardRowWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (RewardButton)
	{
		RewardButton->OnClicked.RemoveDynamic(this, &UCNF_RewardRowWidget::HandleClicked);
		RewardButton->OnClicked.AddDynamic(this, &UCNF_RewardRowWidget::HandleClicked);
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[RewardRowWidget] NativeConstruct: RewardButton이 null - BindWidget 실패 가능성"));
	}

	// RewardText가 버튼과 같은 자리에 겹쳐 배치되어 있으면, 기본 Visibility(Visible)는 그
	// 영역의 클릭을 텍스트가 가로채서 뒤에 있는 RewardButton까지 전달되지 않는다.
	// Self Hit Test Invisible로 바꿔서 화면엔 그대로 보이되 히트테스트만 뒤로(버튼으로) 통과시킨다.
	if (RewardText)
	{
		RewardText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
}

void UCNF_RewardRowWidget::SetupRow(const FText& InText, UTexture2D* BackgroundImage)
{
	// 재사용 시(이론상) 이전에 MarkClaimed로 남아있었을 반투명 상태를 원상 복구한다.
	SetRenderOpacity(1.f);

	if (RewardButton)
	{
		RewardButton->SetIsEnabled(true);
	}

	if (RewardBackgroundImage)
	{
		if (BackgroundImage)
		{
			RewardBackgroundImage->SetBrushFromTexture(BackgroundImage);
			RewardBackgroundImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			// 이 보상 종류에 지정된 배경 이미지가 없으면 숨겨서 빈 텍스처가 그대로 보이지 않게 한다.
			RewardBackgroundImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	SetRowText(InText);
}

void UCNF_RewardRowWidget::SetRowText(const FText& InText)
{
	if (RewardText)
	{
		RewardText->SetText(InText);
	}
}

void UCNF_RewardRowWidget::SetRowTextWithColor(const FText& InText, const FLinearColor& TextColor)
{
	if (RewardText)
	{
		RewardText->SetText(InText);
		RewardText->SetColorAndOpacity(FSlateColor(TextColor));
	}
}

void UCNF_RewardRowWidget::MarkClaimed(const FText& CompletedText)
{
	SetRowTextWithColor(CompletedText, ClaimedTextColor);
	SetRowEnabled(false);

	// 행 전체를 반투명하게 만들어(기본 50%) 버튼을 눌러서 이미 받았다는 걸 시각적으로 확실히
	// 드러낸다. 버튼만이 아니라 위젯 전체(텍스트/배경 이미지 포함)에 적용한다.
	SetRenderOpacity(ClaimedOpacity);
}

void UCNF_RewardRowWidget::SetRowEnabled(bool bEnabled)
{
	if (RewardButton)
	{
		RewardButton->SetIsEnabled(bEnabled);
	}
}

bool UCNF_RewardRowWidget::IsRowEnabled() const
{
	return RewardButton && RewardButton->GetIsEnabled();
}

void UCNF_RewardRowWidget::HandleClicked()
{
	OnRewardRowClicked.Broadcast();
}
