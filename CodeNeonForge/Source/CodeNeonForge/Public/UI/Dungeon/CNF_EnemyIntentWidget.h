// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "Data/CNF_MonsterDataRow.h"
#include "CNF_EnemyIntentWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;

UCLASS()
class CODENEONFORGE_API UCNF_EnemyIntentWidget : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	
	UFUNCTION(BlueprintCallable, Category = "EnemyIntent")
	void UpdateIntent(ECNF_EnemyIntentType IntentType, float Value);

protected:
	
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> IntentIcon;

	
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> IntentValueText;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EnemyIntent|Icons")
	TObjectPtr<UTexture2D> AttackIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EnemyIntent|Icons")
	TObjectPtr<UTexture2D> DefendIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EnemyIntent|Icons")
	TObjectPtr<UTexture2D> BuffIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EnemyIntent|Icons")
	TObjectPtr<UTexture2D> DebuffIcon;
};
