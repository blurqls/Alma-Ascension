// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/CNF_LoadingScreenWidget.h"
#include "Data/CNF_LoadingScreenDataAsset.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Engine/Texture2D.h"

void UCNF_LoadingScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}

	SetProgress(0.0f);
}

void UCNF_LoadingScreenWidget::BuildDefaultLayout()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	BackgroundImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("BackgroundImage"));
	BackgroundImage->SetColorAndOpacity(FLinearColor::Black);
	if (UOverlaySlot* BgSlot = Root->AddChildToOverlay(BackgroundImage))
	{
		BgSlot->SetHorizontalAlignment(HAlign_Fill);
		BgSlot->SetVerticalAlignment(VAlign_Fill);
	}

	USizeBox* BarBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("LoadingBarBox"));
	BarBox->SetHeightOverride(14.0f);
	if (UOverlaySlot* BarSlot = Root->AddChildToOverlay(BarBox))
	{
		BarSlot->SetHorizontalAlignment(HAlign_Fill);
		BarSlot->SetVerticalAlignment(VAlign_Bottom);
		BarSlot->SetPadding(FMargin(200.0f, 0.0f, 200.0f, 90.0f));
	}

	LoadingBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("LoadingBar"));
	BarBox->AddChild(LoadingBar);
}

void UCNF_LoadingScreenWidget::ApplyData(const UCNF_LoadingScreenDataAsset* Data)
{
	if (!Data)
	{
		return;
	}

	// WBP(비네이티브 클래스)로 만든 로딩 화면은 ProgressBar 스타일(텍스처/색)을 WBP에서 정하므로 덮어쓰지 않는다.
	if (LoadingBar && GetClass()->HasAnyClassFlags(CLASS_Native))
	{
		LoadingBar->SetFillColorAndOpacity(Data->BarFillColor);
	}

	if (!BackgroundImage)
	{
		return;
	}

	TArray<TSoftObjectPtr<UTexture2D>> Candidates = Data->BackgroundImages;
	Candidates.RemoveAll([](const TSoftObjectPtr<UTexture2D>& Ptr) { return Ptr.IsNull(); });
	if (Candidates.IsEmpty())
	{
		return;
	}

	if (UTexture2D* Texture = Candidates[FMath::RandRange(0, Candidates.Num() - 1)].LoadSynchronous())
	{
		BackgroundImage->SetBrushFromTexture(Texture);
		BackgroundImage->SetColorAndOpacity(FLinearColor::White);
	}
}

void UCNF_LoadingScreenWidget::SetProgress(float InProgress)
{
	if (LoadingBar)
	{
		LoadingBar->SetPercent(FMath::Clamp(InProgress, 0.0f, 1.0f));
	}
}
