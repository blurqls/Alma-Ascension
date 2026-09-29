// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "UI/Battle/CNF_StatusIconWidget.h"
#include "CNF_StatusEffectWidget.generated.h"

class UPanelWidget;
class UTexture2D;

UENUM(BlueprintType)
enum class ECNF_StatusIconKind : uint8
{
	Vulnerable,
	Weak,
	Shock,
	Stunned,
	Mark,
	Strength,
	Dexterity,
	Poison,
};

USTRUCT(BlueprintType)
struct FCNF_StatusIconEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "StatusIcon")
	ECNF_StatusIconKind Kind = ECNF_StatusIconKind::Vulnerable;

	UPROPERTY(BlueprintReadWrite, Category = "StatusIcon")
	int32 Value = 0;

	UPROPERTY(BlueprintReadWrite, Category = "StatusIcon")
	bool bShowValue = true;
};


UCLASS()
class CODENEONFORGE_API UCNF_StatusEffectWidget : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	/* 현재 활성 상태 목록으로 아이콘 풀을 다시 채운다. 비어있으면 컨테이너가 그냥 비워진다. */
	UFUNCTION(BlueprintCallable, Category = "StatusEffect")
	void RefreshIcons(const TArray<FCNF_StatusIconEntry>& Entries);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> IconContainer;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StatusEffect")
	TSubclassOf<UCNF_StatusIconWidget> StatusIconWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StatusEffect")
	float IconSpacing = 4.0f;


	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StatusEffect|Icons")
	TObjectPtr<UTexture2D> VulnerableIconTexture;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StatusEffect|Icons")
	TObjectPtr<UTexture2D> WeakIconTexture;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StatusEffect|Icons")
	TObjectPtr<UTexture2D> ShockIconTexture;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StatusEffect|Icons")
	TObjectPtr<UTexture2D> StunnedIconTexture;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StatusEffect|Icons")
	TObjectPtr<UTexture2D> MarkIconTexture;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StatusEffect|Icons")
	TObjectPtr<UTexture2D> StrengthIconTexture;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StatusEffect|Icons")
	TObjectPtr<UTexture2D> DexterityIconTexture;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StatusEffect|Icons")
	TObjectPtr<UTexture2D> PoisonIconTexture;

private:
	UTexture2D* GetIconTexture(ECNF_StatusIconKind Kind) const;
};
