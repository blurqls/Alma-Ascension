// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_CharacterSelectNavBar.generated.h"

class UButton;
class UImage;

/* 뒤로가기/출전 버튼 클릭 시 브로드캐스트. CNF_CharacterSelectUI가 구독해 실제 레벨 전환 및
   게임 상태 설정을 처리한다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCharacterSelectNavBarBackClicked);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCharacterSelectNavBarEmbarkClicked);

/**
 * CharacterSelectUI 하단의 "뒤로가기"/"출전" 버튼을 묶은 위젯(WBP_CharacterSelectNavBar).
 * 레벨 전환이나 게임 상태 설정 같은 실제 로직은 전혀 갖지 않고, 버튼 클릭을 델리게이트로
 * 전달하고 활성/비활성 상태만 제어하는 얇은 UI 컴포넌트다.
 *
 * 각 버튼의 비주얼은 버튼 자체(Btn_Back/Btn_Embark)가 아니라 그 옆/위에 따로 배치된 이미지
 * 2장(Image_Back1/2, Image_Embark1/2)으로 표현하며, 해당 버튼을 호버하면 그 두 이미지가 함께
 * 살짝 확대된다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_CharacterSelectNavBar : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "CharacterSelect|NavBar")
	FOnCharacterSelectNavBarBackClicked OnBackClicked;

	UPROPERTY(BlueprintAssignable, Category = "CharacterSelect|NavBar")
	FOnCharacterSelectNavBarEmbarkClicked OnEmbarkClicked;

	/* Btn_Back의 활성/비활성 상태를 설정한다. */
	UFUNCTION(BlueprintCallable, Category = "CharacterSelect|NavBar")
	void SetBackEnabled(bool bInEnabled);

	/* Btn_Embark의 활성/비활성 상태를 설정한다. */
	UFUNCTION(BlueprintCallable, Category = "CharacterSelect|NavBar")
	void SetEmbarkEnabled(bool bInEnabled);

	/* Image_Back1/Image_Embark1의 Color and Opacity를 설정한다(DT_CharacterData::CharacterPersnalColor). */
	UFUNCTION(BlueprintCallable, Category = "CharacterSelect|NavBar")
	void SetPersonalColor(FLinearColor InColor);

	/* 4장(Image_Back1/2, Image_Embark1/2)의 RenderOpacity를 한 번에 설정한다. CNF_CharacterSelectUI가
	   캐릭터 전환 시 Image_CharacterArtwork/Image_CharacterLive2D와 똑같은 오파시티 값을 매 틱
	   전달해, NavBar의 버튼 이미지들도 화면 전환과 완전히 같은 타이밍으로 페이드인/아웃되게 한다. */
	UFUNCTION(BlueprintCallable, Category = "CharacterSelect|NavBar")
	void SetImagesRenderOpacity(float InOpacity);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Back;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Embark;

	/* Btn_Back 영역을 표현하는 이미지 2장 - 버튼 자체에는 비주얼을 넣지 않고 이 둘로 표현한다.
	   Btn_Back을 호버하면 이 둘이 함께 확대된다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Back1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Back2;

	/* Btn_Embark 영역을 표현하는 이미지 2장. Btn_Embark를 호버하면 이 둘이 함께 확대된다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Embark1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Embark2;

	/* 호버 시 이미지 확대 배율 */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect|NavBar|Hover")
	FVector2D HoverImageScale = FVector2D(1.1f, 1.1f);

	/* 호버 확대/축소 보간 속도(클수록 목표 크기에 더 빨리 도달) */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect|NavBar|Hover")
	float HoverInterpSpeed = 14.f;

	/* SetPersonalColor로 색이 바뀔 때 즉시 바뀌지 않고 부드럽게 전환되는 속도. 클수록 더 빠르게 전환된다. */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect|NavBar")
	float PersonalColorTransitionSpeed = 6.f;

private:
	UFUNCTION() void HandleBackClicked();
	UFUNCTION() void HandleEmbarkClicked();

	UFUNCTION() void HandleBackHovered();
	UFUNCTION() void HandleBackUnhovered();
	UFUNCTION() void HandleEmbarkHovered();
	UFUNCTION() void HandleEmbarkUnhovered();

	/* ImageA/ImageB의 RenderScale을 CurrentScale → TargetScale로 매 틱 보간해 함께 적용한다. */
	void TickHoverImageScale(UImage* ImageA, UImage* ImageB, FVector2D& CurrentScale, FVector2D& TargetScale, float DeltaTime) const;

	FVector2D CurrentBackImageScale = FVector2D(1.f, 1.f);
	FVector2D TargetBackImageScale = FVector2D(1.f, 1.f);
	FVector2D CurrentEmbarkImageScale = FVector2D(1.f, 1.f);
	FVector2D TargetEmbarkImageScale = FVector2D(1.f, 1.f);

	FLinearColor CurrentPersonalColor = FLinearColor::White;
	FLinearColor TargetPersonalColor = FLinearColor::White;
};
