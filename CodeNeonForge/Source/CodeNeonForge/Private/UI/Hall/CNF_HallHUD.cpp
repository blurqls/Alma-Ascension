// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Hall/CNF_HallHUD.h"
#include "UI/Hall/CNF_HallWidget.h"
#include "Blueprint/UserWidget.h"

ACNF_HallHUD::ACNF_HallHUD()
{
	// 블루프린트에서 별도로 지정하지 않아도 바로 동작하도록 기본 위젯 클래스를 지정
	HallWidgetClass = UCNF_HallWidget::StaticClass();
}

void ACNF_HallHUD::BeginPlay()
{
	Super::BeginPlay();

	if (HallWidgetClass && !HallWidgetInstance)
	{
		HallWidgetInstance = CreateWidget<UCNF_HallWidget>(GetOwningPlayerController(), HallWidgetClass);
		if (HallWidgetInstance)
		{
			HallWidgetInstance->AddToViewport();
		}
	}
}
