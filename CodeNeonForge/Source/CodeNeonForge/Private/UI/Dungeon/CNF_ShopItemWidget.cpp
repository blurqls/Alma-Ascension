#include "UI/Dungeon/CNF_ShopItemWidget.h"
#include "UI/Dungeon/CNF_ShopUI.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Blueprint/WidgetTree.h"
#include "CodeNeonForge.h"

void UCNF_ShopItemWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (WidgetTree)
	{
		TArray<UWidget*> AllWidgets;
		WidgetTree->GetAllWidgets(AllWidgets);
		for (UWidget* W : AllWidgets)
		{
			if (UTextBlock* TB = Cast<UTextBlock>(W))
			{
				const FString N = TB->GetName().ToLower();
				if (!Text_ItemName && (N.Contains(TEXT("name")) || N.Contains(TEXT("title")) || N.Contains(TEXT("item"))))
				{
					Text_ItemName = TB;
				}
				else if (!Text_Price && (N.Contains(TEXT("price")) || N.Contains(TEXT("cost")) || N.Contains(TEXT("gold"))))
				{
					Text_Price = TB;
				}
				else if (!Text_Description && (N.Contains(TEXT("desc")) || N.Contains(TEXT("info")) || N.Contains(TEXT("detail"))))
				{
					Text_Description = TB;
				}
			}
			else if (UImage* Img = Cast<UImage>(W))
			{
				const FString N = Img->GetName().ToLower();
				if (!ItemImage && !N.Contains(TEXT("sold")) && (N.Contains(TEXT("icon")) || N.Contains(TEXT("image")) || N.Contains(TEXT("thumb")) || N.Contains(TEXT("card"))))
				{
					ItemImage = Img;
				}
				else if (!Image_SoldOut && N.Contains(TEXT("sold")))
				{
					Image_SoldOut = Img;
				}
			}
			else if (UButton* Btn = Cast<UButton>(W))
			{
				if (!Btn_BuyItem)
				{
					Btn_BuyItem = Btn;
				}
			}
		}
	}

	if (Btn_BuyItem)
	{
		Btn_BuyItem->OnClicked.RemoveDynamic(this, &UCNF_ShopItemWidget::OnBuyButtonClicked);
		Btn_BuyItem->OnClicked.AddUniqueDynamic(this, &UCNF_ShopItemWidget::OnBuyButtonClicked);
	}

	if (Image_SoldOut)
	{
		Image_SoldOut->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UCNF_ShopItemWidget::NativeDestruct()
{
	if (Btn_BuyItem)
	{
		Btn_BuyItem->OnClicked.RemoveDynamic(this, &UCNF_ShopItemWidget::OnBuyButtonClicked);
	}

	Super::NativeDestruct();
}

void UCNF_ShopItemWidget::SetupCardItem(FName InCardID, int32 InPrice, UTexture2D* InIcon, FText InName, FText InDesc, UCNF_ShopUI* InParentShop)
{
	ItemType = ECNF_ShopItemType::Card;
	ItemID = InCardID;
	Price = InPrice;
	ParentShopUI = InParentShop;

	if (Text_Price)
	{
		Text_Price->SetText(FText::Format(NSLOCTEXT("Shop", "PriceFormat", "💰 {0} G"), FText::AsNumber(Price)));
		Text_Price->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.1f, 1.0f)));
	}
	if (Text_ItemName)
	{
		Text_ItemName->SetText(InName);
		Text_ItemName->SetColorAndOpacity(FSlateColor(FLinearColor(0.2f, 0.9f, 1.0f, 1.0f)));
		Text_ItemName->SetVisibility(ESlateVisibility::Visible);
	}
	if (Text_Description)
	{
		Text_Description->SetText(InDesc);
		Text_Description->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.85f, 0.9f, 1.0f)));
		Text_Description->SetVisibility(ESlateVisibility::Visible);
	}
	if (ItemImage)
	{
		if (InIcon)
		{
			ItemImage->SetBrushFromTexture(InIcon);
			ItemImage->SetColorAndOpacity(FLinearColor::White);
		}
		else
		{
			ItemImage->SetColorAndOpacity(FLinearColor(0.06f, 0.10f, 0.18f, 0.95f));
		}
	}
	SetSoldOut(false);
}

void UCNF_ShopItemWidget::SetupRelicItem(FName InRelicID, int32 InPrice, UTexture2D* InIcon, FText InName, FText InDesc, UCNF_ShopUI* InParentShop)
{
	ItemType = ECNF_ShopItemType::Relic;
	ItemID = InRelicID;
	Price = InPrice;
	ParentShopUI = InParentShop;

	if (Text_Price)
	{
		Text_Price->SetText(FText::Format(NSLOCTEXT("Shop", "PriceFormat", "💰 {0} G"), FText::AsNumber(Price)));
		Text_Price->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.1f, 1.0f)));
	}
	if (Text_ItemName)
	{
		Text_ItemName->SetText(InName);
		Text_ItemName->SetColorAndOpacity(FSlateColor(FLinearColor(0.9f, 0.6f, 1.0f, 1.0f)));
		Text_ItemName->SetVisibility(ESlateVisibility::Visible);
	}
	if (Text_Description)
	{
		Text_Description->SetText(InDesc);
		Text_Description->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.85f, 0.9f, 1.0f)));
		Text_Description->SetVisibility(ESlateVisibility::Visible);
	}
	if (ItemImage)
	{
		if (InIcon)
		{
			ItemImage->SetBrushFromTexture(InIcon);
			ItemImage->SetColorAndOpacity(FLinearColor::White);
		}
		else
		{
			ItemImage->SetColorAndOpacity(FLinearColor(0.14f, 0.08f, 0.20f, 0.95f));
		}
	}
	SetSoldOut(false);
}

void UCNF_ShopItemWidget::SetupPotionItem(FName InPotionID, int32 InPrice, UTexture2D* InIcon, FText InName, FText InDesc, UCNF_ShopUI* InParentShop)
{
	ItemType = ECNF_ShopItemType::Potion;
	ItemID = InPotionID;
	Price = InPrice;
	ParentShopUI = InParentShop;

	if (Text_Price)
	{
		Text_Price->SetText(FText::Format(NSLOCTEXT("Shop", "PriceFormat", "💰 {0} G"), FText::AsNumber(Price)));
		Text_Price->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.1f, 1.0f)));
	}
	if (Text_ItemName)
	{
		Text_ItemName->SetText(InName);
		Text_ItemName->SetColorAndOpacity(FSlateColor(FLinearColor(0.2f, 1.0f, 0.65f, 1.0f)));
		Text_ItemName->SetVisibility(ESlateVisibility::Visible);
	}
	if (Text_Description)
	{
		Text_Description->SetText(InDesc);
		Text_Description->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.85f, 0.9f, 1.0f)));
		Text_Description->SetVisibility(ESlateVisibility::Visible);
	}
	if (ItemImage)
	{
		if (InIcon)
		{
			ItemImage->SetBrushFromTexture(InIcon);
			ItemImage->SetColorAndOpacity(FLinearColor::White);
		}
		else
		{
			ItemImage->SetColorAndOpacity(FLinearColor(0.04f, 0.16f, 0.12f, 0.95f));
		}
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

	if (Btn_BuyItem)
	{
		Btn_BuyItem->SetIsEnabled(false);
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
		bPurchaseSuccess = ParentShopUI->TryPurchasePotion(ItemID, Price);
	}

	if (bPurchaseSuccess)
	{
		SetSoldOut(true);
		UE_LOG(LogCNF, Log, TEXT("[ShopItemWidget] 구매 완료 및 품절 처리: %s (%d G)"), *ItemID.ToString(), Price);
	}
	else
	{
		if (Btn_BuyItem)
		{
			Btn_BuyItem->SetIsEnabled(true);
		}
	}
}
