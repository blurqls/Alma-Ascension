// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_RewardRowWidget.generated.h"

class UButton;
class UTextBlock;
class UImage;
class UTexture2D;

/* 보상 행 버튼 클릭 시 브로드캐스트. UCNF_CombatRewardScreen이 구독해 실제 보상 지급을 처리한다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRewardRowClicked);

/**
 * 전투 보상 화면(WBP_CombatRewardScreen)의 보상 한 줄(골드/물약/성유물/카드)을 나타내는 재사용
 * 가능한 위젯. 예전에는 UCNF_CombatRewardScreen::SetupRewards()가 매번 NewObject로 Button/
 * TextBlock을 즉석 조립했는데, 그 대신 이 위젯(WBP_RewardRow)을 CreateWidget으로 만들어 쓴다 -
 * 버튼/텍스트 레이아웃과 폰트 등은 WBP 디자이너에서 직접 꾸민다.
 * 보상 종류를 구분하는 방식은 더 이상 버튼 틴트 색(네온 톤)이 아니라, 종류별로 다른 배경
 * 이미지(RewardBackgroundImage)를 붙이는 방식이다 - 실제 이미지는 SetupRow가 넘겨준다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_RewardRowWidget : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Reward")
	FOnRewardRowClicked OnRewardRowClicked;

	/* 보상 행을 초기(미수령) 상태로 세팅한다. BackgroundImage를 지정하면 그 텍스처를 배경
	   이미지로 보여주고(보상 종류 구분용), 비워두면(nullptr) 배경 이미지를 숨긴다. 텍스트 색은
	   건드리지 않는다(WBP에 디자인된 기본 색을 그대로 씀). */
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void SetupRow(const FText& InText, UTexture2D* BackgroundImage = nullptr);

	/* 텍스트만 바꾼다(색은 그대로 유지). */
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void SetRowText(const FText& InText);

	/* 텍스트와 색을 함께 바꾼다 - 예: 물약 슬롯 가득 참 경고(빨강) 같은 임시 상태 피드백용. */
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void SetRowTextWithColor(const FText& InText, const FLinearColor& TextColor);

	/* 수령 완료 처리: 텍스트를 CompletedText로, 색은 완료 표시용 회색(ClaimedTextColor)으로
	   바꾸고 버튼을 비활성화한다. 또한 이 행 전체를 ClaimedOpacity(기본 50%)로 반투명하게 만들어
	   "이미 눌러서 받았다"는 걸 한눈에 알아볼 수 있게 한다. */
	UFUNCTION(BlueprintCallable, Category = "Reward")
	void MarkClaimed(const FText& CompletedText);

	UFUNCTION(BlueprintCallable, Category = "Reward")
	void SetRowEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Reward")
	bool IsRowEnabled() const;

protected:
	virtual void NativeConstruct() override;

	// 이 행의 클릭 가능 영역. WBP 디자이너에서 원하는 크기/패딩으로 배치.
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RewardButton;

	// 보상 설명 텍스트.
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RewardText;

	// 보상 종류별로 다른 그림을 보여줄 배경 이미지. SetupRow가 텍스처를 넣어준다 - 선택 바인딩이라
	// WBP에 안 두면(구버전 레이아웃) 그냥 무시된다.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> RewardBackgroundImage;

	// 수령 완료 시 공통으로 쓰는 회색 텍스트 색.
	UPROPERTY(EditDefaultsOnly, Category = "Reward")
	FLinearColor ClaimedTextColor = FLinearColor(0.5f, 0.5f, 0.5f, 0.8f);

	// 수령 완료 시 이 행 전체(버튼+텍스트+배경 이미지)에 적용할 불투명도(0~1). 기본 50%.
	UPROPERTY(EditDefaultsOnly, Category = "Reward", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ClaimedOpacity = 0.5f;

private:
	UFUNCTION()
	void HandleClicked();
};
