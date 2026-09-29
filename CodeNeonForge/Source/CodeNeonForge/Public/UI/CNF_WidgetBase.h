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

protected:
	virtual void NativeConstruct() override;

private:
	/* WidgetFont가 지정돼 있으면 그걸, 아니면 GameInstance::DefaultUIFont를 이 위젯 하위의
	 * 모든 UTextBlock에 적용한다. 둘 다 비어있으면(FontObject == nullptr) 아무것도 하지 않는다. */
	void ApplySharedUIFont();
};
