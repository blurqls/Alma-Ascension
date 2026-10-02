// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "CNF_WidgetBase.generated.h"

/**
 * 프로젝트의 모든 UMG 위젯이 공유하는 최상위 베이스 클래스.
 * ESC 닫기/입력모드 강제전환 같은 팝업 전용 동작은 포함하지 않으며(그건 UCNF_PopupBaseUI 전용),
 * 위젯 전반에서 공통으로 쓰는 폰트 지정 등 순수 공용 프로퍼티만 담는다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_WidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	/* 이 위젯에서 사용할 기본 폰트 (디자이너가 위젯 블루프린트 디테일 패널에서 지정).
	 * 비워두면 UCNF_GameInstance::DefaultUIFont(프로젝트 공통 폰트)가 대신 적용된다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Font")
	FSlateFontInfo WidgetFont;

	/* 이 위젯만 베이스라인 보정 비율을 따로 쓰고 싶을 때 켠다. 꺼져 있으면(기본값)
	 * UCNF_GameInstance::DefaultTextBaselineOffsetRatio를 그대로 따른다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Font")
	bool bOverrideTextBaselineOffsetRatio = false;

	/* bOverrideTextBaselineOffsetRatio가 켜져 있을 때 이 위젯에 적용할 보정 비율(폰트 Size 대비,
	 * 음수면 위로/양수면 아래로 이동). GameInstance::DefaultTextBaselineOffsetRatio와 같은 의미. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Font", meta = (EditCondition = "bOverrideTextBaselineOffsetRatio"))
	float TextBaselineOffsetRatioOverride = 0.f;

protected:
	virtual void NativeConstruct() override;

private:
	/* WidgetFont가 지정돼 있으면 그걸, 아니면 GameInstance::DefaultUIFont를 이 위젯 하위의 모든
	 * UTextBlock에 적용한다(폰트가 둘 다 비어있으면 폰트 교체는 건너뜀). 그와 함께, 적용되는
	 * 폰트의 ascender/descender가 치우쳐 있어 글자가 라인 박스 안에서 위/아래로 쏠려 보이는
	 * 문제를 보정하기 위해, 유효 보정 비율(이 위젯의 override 또는 GameInstance 전역값)이
	 * 0이 아니면 각 텍스트블록의 세로 RenderTranslation을 "폰트 Size × 비율"만큼 적용한다. */
	void ApplySharedUIFont();
};
