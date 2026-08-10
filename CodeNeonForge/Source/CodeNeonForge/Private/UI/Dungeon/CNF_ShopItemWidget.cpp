// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_ShopItemWidget.h"
#include "UI/Dungeon/CNF_ShopUI.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "CodeNeonForge.h"

void UCNF_ShopItemWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_BuyItem)
	{
		Btn_BuyItem->OnClicked.AddDynamic(this, &UCNF_ShopItemWidget::OnBuyButtonClicked);
	}

	if (Image_SoldOut)
	{
		Image_SoldOut->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UCNF_ShopItemWidget::SetupCardItem(FName InCardID, int32 InPrice, UCNF_ShopUI* InParentShop)
{
	ItemType = ECNF_ShopItemType::Card;
	ItemID = InCardID;
	Price = InPrice;
	ParentShopUI = InParentShop;

	if (Text_Price)
	{
		Text_Price->SetText(FText::Format(NSLOCTEXT("Shop", "PriceFormat", "{0} G"), FText::AsNumber(Price)));
	}
	SetSoldOut(false);
}

void UCNF_ShopItemWidget::SetupRelicItem(FName InRelicID, int32 InPrice, UTexture2D* InIcon, UCNF_ShopUI* InParentShop)
{
	ItemType = ECNF_ShopItemType::Relic;
	ItemID = InRelicID;
	Price = InPrice;
	ParentShopUI = InParentShop;

	if (Text_Price)
	{
		Text_Price->SetText(FText::Format(NSLOCTEXT("Shop", "PriceFormat", "{0} G"), FText::AsNumber(Price)));
	}
	if (ItemImage && InIcon)
	{
		ItemImage->SetBrushFromTexture(InIcon);
	}
	SetSoldOut(false);
}

void UCNF_ShopItemWidget::SetupPotionItem(FName InPotionID, int32 InPrice, UTexture2D* InIcon, UCNF_ShopUI* InParentShop)
{
	ItemType = ECNF_ShopItemType::Potion;
	ItemID = InPotionID;
	Price = InPrice;
	ParentShopUI = InParentShop;

	if (Text_Price)
	{
		Text_Price->SetText(FText::Format(NSLOCTEXT("Shop", "PriceFormat", "{0} G"), FText::AsNumber(Price)));
	}
	if (ItemImage && InIcon)
	{
		ItemImage->SetBrushFromTexture(InIcon);
	}
	SetSoldOut(false);
}

void UCNF_ShopItemWidget::SetSoldOut(bool bSoldOut)
{
	bIsSoldOut = bSoldOut;

	if (Image_SoldOut)
	{
		Image_SoldOut->SetVisibility(bSoldOut ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Btn_BuyItem)
	{
		Btn_BuyItem->SetIsEnabled(!bSoldOut);
	}
}

void UCNF_ShopItemWidget::OnBuyButtonClicked()
{
	if (bIsSoldOut || !ParentShopUI.IsValid())
	{
		return;
	}

	bool bPurchaseSuccess = false;

	if (ItemType == ECNF_ShopItemType::Card)
	{
		bPurchaseSuccess = ParentShopUI->TryPurchaseCard(ItemID, Price);
	}
	else if (ItemType == ECNF_ShopItemType::Relic)
	{
		bPurchaseSuccess = ParentShopUI->TryPurchaseRelic(ItemID, Price);
	}
	else if (ItemType == ECNF_ShopItemType::Potion)
	{
		// 포션 구매 로직 지원
		bPurchaseSuccess = true;
	}

	if (bPurchaseSuccess)
	{
		SetSoldOut(true);
		UE_LOG(LogCNF, Log, TEXT("[ShopItemWidget] 구매 완료 및 품절 처리: %s (%d G)"), *ItemID.ToString(), Price);
	}
}
