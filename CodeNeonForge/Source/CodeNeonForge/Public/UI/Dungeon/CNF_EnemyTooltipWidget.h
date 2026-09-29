// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_EnemyTooltipWidget.generated.h"

class UTextBlock;
class ACNF_CharacterBase;

/**
 * 마우스 커서가 적 위에 올라갔을 때 화면에 띄우는 정보 툴팁.
 * WBP_EnemyTooltip에서 이 클래스를 부모로 지정하고
 * 아래 이름과 동일한 TextBlock들을 배치해야 BindWidget이 연결된다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_EnemyTooltipWidget : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	/* 적 캐릭터의 이름을 읽어 텍스트 블록을 갱신한다. */
	UFUNCTION(BlueprintCallable, Category = "Tooltip")
	void InitializeFromEnemy(ACNF_CharacterBase* Enemy);

protected:
	/* 몬스터 표시 이름 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TooltipNameText;
};
