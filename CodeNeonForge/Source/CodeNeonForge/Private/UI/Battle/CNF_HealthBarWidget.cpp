// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Battle/CNF_HealthBarWidget.h"
#include "Components/ProgressBar.h"

void UCNF_HealthBarWidget::UpdateHealth(float CurrentHealth, float MaxHealth)
{
	if (!HealthBar)
	{
		return;
	}

	const float Percent = MaxHealth > 0.0f ? FMath::Clamp(CurrentHealth / MaxHealth, 0.0f, 1.0f) : 0.0f;
	HealthBar->SetPercent(Percent);
}
