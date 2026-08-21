// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Battle/CNF_HealthBarWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"

void UCNF_HealthBarWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ApplyBarStyle();
}

void UCNF_HealthBarWidget::ApplyBarStyle()
{
	if (!HealthBar)
	{
		return;
	}

	// UProgressBar는 렌더링 시 FillColorAndOpacity × WidgetStyle.FillImage.TintColor를 곱해서 그린다
	// (Engine/Source/Runtime/UMG/Private/Components/ProgressBar.cpp SynchronizeProperties 참고).
	// 실제 표시색은 SetFillColorAndOpacity()로 직접 지정하고 FillImage 틴트는 흰색으로 고정해 중복 곱셈을 막는다.
	HealthBar->SetFillColorAndOpacity(FillColor);

	FProgressBarStyle HealthStyle = HealthBar->GetWidgetStyle();
	HealthStyle.FillImage.TintColor = FSlateColor(FLinearColor::White);
	if (FillMaterial)
	{
		HealthStyle.FillImage.SetResourceObject(FillMaterial);
	}

	// DamageBar가 있으면 그 뒤에서 비어진/피격 잔상 구간을 보여줘야 하므로 HealthBar 배경은 투명하게 비운다.
	// DamageBar가 없으면 기존처럼 HealthBar 배경 자체가 진짜 빈 칸(Background) 색을 보여준다.
	if (DamageBar)
	{
		HealthStyle.BackgroundImage.TintColor = FSlateColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	}
	else
	{
		HealthStyle.BackgroundImage.TintColor = FSlateColor(BackgroundColor);
		if (BackgroundMaterial)
		{
			HealthStyle.BackgroundImage.SetResourceObject(BackgroundMaterial);
		}
	}
	HealthBar->SetWidgetStyle(HealthStyle);

	if (DamageBar)
	{
		DamageBar->SetFillColorAndOpacity(HitFlashColor);

		FProgressBarStyle DamageStyle = DamageBar->GetWidgetStyle();
		DamageStyle.FillImage.TintColor = FSlateColor(FLinearColor::White);
		DamageStyle.BackgroundImage.TintColor = FSlateColor(BackgroundColor);
		if (BackgroundMaterial)
		{
			DamageStyle.BackgroundImage.SetResourceObject(BackgroundMaterial);
		}
		DamageBar->SetWidgetStyle(DamageStyle);
	}

	if (ShieldBar)
	{
		ShieldBar->SetFillColorAndOpacity(ShieldColor);

		FProgressBarStyle ShieldStyle = ShieldBar->GetWidgetStyle();
		ShieldStyle.FillImage.TintColor = FSlateColor(FLinearColor::White);
		if (ShieldMaterial)
		{
			ShieldStyle.FillImage.SetResourceObject(ShieldMaterial);
		}
		ShieldBar->SetWidgetStyle(ShieldStyle);
	}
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

	if (ShieldBar)
	{
		ShieldBar->SetVisibility(bHasShield ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bHasShield)
		{
			// 방어도는 최대치 개념이 없어 비율 표시가 불가능하므로 항상 가득 찬 상태로 HP를 덮는다.
			ShieldBar->SetPercent(1.0f);
		}
	}

	const float Percent = MaxHealth > 0.0f ? FMath::Clamp(CurrentHealth / MaxHealth, 0.0f, 1.0f) : 0.0f;
	const bool bIsDamage = bDisplayedPercentInitialized && Percent < TargetPercent;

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
		if (bHasShield)
		{
			const int32 ShieldInt = FMath::RoundToInt(Shield);
			HealthText->SetText(FText::FromString(FString::Printf(TEXT("%d"), ShieldInt)));
		}
		else
		{
			const int32 CurrentInt = FMath::Max(0, FMath::RoundToInt(CurrentHealth));
			const int32 MaxInt = FMath::Max(0, FMath::RoundToInt(MaxHealth));
			HealthText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), CurrentInt, MaxInt)));
		}
	}
}

void UCNF_HealthBarWidget::OnHitFlashElapsed()
{
	TargetPercent = PendingTargetPercent;
}
