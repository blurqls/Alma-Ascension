// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_CharacterSelectButton.generated.h"

class UButton;
class UImage;
class UTexture2D;
class UMaterialInterface;
struct FCNF_CharacterDataRow;
class UCNF_CharacterSelectButton;

/* 버튼 클릭 시 클릭된 캐릭터의 CharacterID(DT_CharacterData 행 이름)를 전달하며 브로드캐스트 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCharacterSelectButtonClicked, FName, CharacterID);

/* 마우스 호버 시작/종료 시 브로드캐스트. UCNF_CharacterSelectUI가 구독해, 호버 중이 아닌 다른
   버튼들(특히 선택된 버튼)의 테두리 명도를 갱신하는 데 사용한다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCharacterSelectButtonHoverStarted, UCNF_CharacterSelectButton*, HoveredButton);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCharacterSelectButtonHoverEnded, UCNF_CharacterSelectButton*, HoveredButton);

/**
 * DT_CharacterData의 각 행마다 UCNF_CharacterSelectUI가 동적으로 생성하는 캐릭터 선택 썸네일 버튼
 * (WBP_CharacterSelectButton). 초상화(PortraitTexture) 이미지와 선택 전/후 테두리 이미지를 표시한다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_CharacterSelectButton : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "CharacterSelect")
	FOnCharacterSelectButtonClicked OnCharacterSelectButtonClicked;

	UPROPERTY(BlueprintAssignable, Category = "CharacterSelect")
	FOnCharacterSelectButtonHoverStarted OnCharacterSelectButtonHoverStarted;

	UPROPERTY(BlueprintAssignable, Category = "CharacterSelect")
	FOnCharacterSelectButtonHoverEnded OnCharacterSelectButtonHoverEnded;

	/* DT_CharacterData 행 데이터로 이 버튼을 초기화한다 (초상화 로드 + CharacterID 저장). */
	UFUNCTION(BlueprintCallable, Category = "CharacterSelect")
	void InitializeButton(FName InCharacterID, const FCNF_CharacterDataRow& InRow);

	/* 선택됨/선택 안 됨 상태에 맞는 테두리 이미지로 갱신한다. */
	UFUNCTION(BlueprintCallable, Category = "CharacterSelect")
	void SetSelected(bool bInSelected);

	/* 이 버튼이 아닌 다른 형제 버튼이 지금 호버 중인지 알려준다. 이 버튼이 선택된 상태인데
	   다른 버튼이 호버 중이면, 호버 중인 버튼이 도드라져 보이도록 테두리 명도를 일시적으로
	   낮춘다(호버가 끝나면 다시 밝아짐). */
	UFUNCTION(BlueprintCallable, Category = "CharacterSelect")
	void SetAnySiblingHovered(bool bInAnySiblingHovered);

	UFUNCTION(BlueprintPure, Category = "CharacterSelect")
	FName GetCharacterID() const { return CharacterID; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Select;

	/* 캐릭터 초상화(PortraitTexture)를 띄우는 이미지 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Portrait;

	/* 선택 전/후 상태에 맞는 테두리 머티리얼(SelectedBorderMaterial/UnselectedBorderMaterial)을 표시하는 이미지 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_SelectionBorder;

	/* 선택되었을 때 표시할 테두리 머티리얼 */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect")
	TObjectPtr<UMaterialInterface> SelectedBorderMaterial;

	/* 선택되지 않았을 때 표시할 테두리 머티리얼 */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect")
	TObjectPtr<UMaterialInterface> UnselectedBorderMaterial;

	/* 선택된 버튼인데 다른 형제 버튼이 호버 중일 때, SelectedBorderMaterial에 일시적으로 곱해줄
	   명도(0~1). 1.0이면 원본과 동일, 0.3이면 어둡게. 호버가 끝나면 다시 원본 밝기로 돌아간다. */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SelectedDimBrightness = 0.3f;

	// ─── 호버 시 확대 + 들어올림 연출 ───────────────────────────────────────────

	/* 호버 시 확대 배율 */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect|Hover")
	FVector2D HoverScale = FVector2D(1.1f, 1.1f);

	/* 호버 시 위로 들어올려지는 오프셋(로컬 렌더 좌표, Y가 음수일수록 더 위로) */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect|Hover")
	FVector2D HoverLiftOffset = FVector2D(0.f, -10.f);

	/* 호버 보간 속도(클수록 목표 크기/위치에 더 빨리 도달) */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect|Hover")
	float HoverInterpSpeed = 14.f;

private:
	UFUNCTION()
	void HandleClicked();

	/* bIsSelected/bIsHovered/bAnySiblingHovered 조합으로 TargetBorderBrightness를 다시 계산한다.
	   - 이 버튼이 호버 중이면 항상 1.0(원본 밝기).
	   - 선택된 버튼인데 다른 형제가 호버 중이면 SelectedDimBrightness(일시적으로 어둡게).
	   - 그 외에는 항상 1.0(선택/비선택 여부는 이제 머티리얼 자체로 구분하므로 밝기로 표현할 필요 없음). */
	void UpdateBorderBrightnessTarget();

	FName CharacterID;
	bool bIsSelected = false;
	bool bIsHovered = false;
	bool bAnySiblingHovered = false;

	// 호버 확대/들어올림 보간용 상태 (NativeTick에서 Current를 Target으로 서서히 보간)
	FVector2D CurrentHoverScale = FVector2D(1.f, 1.f);
	FVector2D TargetHoverScale = FVector2D(1.f, 1.f);
	FVector2D CurrentHoverTranslation = FVector2D::ZeroVector;
	FVector2D TargetHoverTranslation = FVector2D::ZeroVector;

	// 테두리 명도 보간용 상태 (같은 NativeTick에서 함께 보간)
	float CurrentBorderBrightness = 1.f;
	float TargetBorderBrightness = 1.f;
};
