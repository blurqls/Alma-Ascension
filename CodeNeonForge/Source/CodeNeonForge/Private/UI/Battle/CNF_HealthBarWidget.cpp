// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Battle/CNF_HealthBarWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UCNF_HealthBarWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ApplyBarStyle();
}

void UCNF_HealthBarWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HitFlashTimerHandle);
	}

	Super::NativeDestruct();
}

namespace
{
	void ClearProgressBarBackground(UProgressBar* Bar)
	{
		if (!Bar)
		{
			return;
		}

		FProgressBarStyle Style = Bar->GetWidgetStyle();
		Style.BackgroundImage.TintColor = FSlateColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
		Bar->SetWidgetStyle(Style);
	}
}

void UCNF_HealthBarWidget::ApplyBarStyle()
{
	if (!HealthBar)
	{
		return;
	}

	ClearProgressBarBackground(HealthBar);
	ClearProgressBarBackground(DamageBar);
	ClearProgressBarBackground(ShieldBar);
}

void UCNF_HealthBarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!DamageBar || FMath::IsNearlyEqual(DisplayedPercent, TargetPercent, KINDA_SMALL_NUMBER))
	{
		return;
	}

	DisplayedPercent = FMath::FInterpTo(DisplayedPercent, TargetPercent, InDeltaTime, DamageBarInterpSpeed);
	DamageBar->SetPercent(DisplayedPercent);
}

void UCNF_HealthBarWidget::UpdateHealth(float CurrentHealth, float MaxHealth, float Shield)
{
	const bool bHasShield = Shield > 0.0f;
	const float Percent = MaxHealth > 0.0f ? FMath::Clamp(CurrentHealth / MaxHealth, 0.0f, 1.0f) : 0.0f;
	const bool bIsDamage = bDisplayedPercentInitialized && Percent < TargetPercent;

	if (ShieldBar)
	{
		ShieldBar->SetVisibility(bHasShield ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bHasShield)
		{
			ShieldBar->SetPercent(Percent);
		}
	}

	// HealthBar(녹색, 앞)는 항상 실제 체력을 즉시 반영한다.
	if (HealthBar)
	{
		HealthBar->SetPercent(Percent);
	}

	if (!bDisplayedPercentInitialized)
	{
		// 스폰 직후 첫 갱신은 DamageBar도 애니메이션 없이 바로 스냅
		TargetPercent = Percent;
		DisplayedPercent = Percent;
		if (DamageBar)
		{
			DamageBar->SetPercent(DisplayedPercent);
		}
		bDisplayedPercentInitialized = true;
	}
	else if (bIsDamage)
	{
		// 피격: DamageBar는 피격 직전 값에 그대로 머무르고(=HealthBar보다 뒤처져 그 차이만큼 빨갛게 노출),
		// HitFlashDelay 뒤에야 새 값으로 보간 축소를 시작해 빨간 잔상이 서서히 0으로 사라진다.
		PendingTargetPercent = Percent;

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				HitFlashTimerHandle, this, &UCNF_HealthBarWidget::OnHitFlashElapsed, HitFlashDelay, false);
		}
	}
	else
	{
		// 회복 등 증가는 지연 없이 DamageBar도 즉시 따라간다.
		TargetPercent = Percent;
		DisplayedPercent = Percent;
		if (DamageBar)
		{
			DamageBar->SetPercent(DisplayedPercent);
		}
	}

	if (HealthText)
	{
		const int32 CurrentInt = FMath::Max(0, FMath::RoundToInt(CurrentHealth));
		const int32 MaxInt = FMath::Max(0, FMath::RoundToInt(MaxHealth));

		if (bHasShield)
		{
			const int32 ShieldInt = FMath::RoundToInt(Shield);
			HealthText->SetText(FText::FromString(FString::Printf(TEXT("(%d) %d / %d"), ShieldInt, CurrentInt, MaxInt)));
		}
		else
		{
			HealthText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), CurrentInt, MaxInt)));
		}
	}
}

void UCNF_HealthBarWidget::OnHitFlashElapsed()
{
	TargetPercent = PendingTargetPercent;
}
