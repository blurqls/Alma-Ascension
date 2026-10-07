// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_LobbyWidget.generated.h"

class UButton;
class UImage;
class FViewport;

/**
 *
 */
UCLASS()
class CODENEONFORGE_API UCNF_LobbyWidget : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	UCNF_LobbyWidget(const FObjectInitializer& ObjectInitializer);

	static constexpr int32 ZOrder_LobbyModal = 10;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// CNF_CharacterSelectUI/CNF_DungeonWidget과 동일한 레터박스 방식: 화면이 이 비율보다 넓어져도
	// 이 위젯은 가로로 그 이상 늘어나지 않고(세로는 그대로) 중앙 정렬된 채 고정되어, 바깥으로
	// 위젯이 튀어나가거나 지나치게 넓게 늘어지는 것을 막는다.
	UPROPERTY(EditDefaultsOnly, Category = "UI|Safe Area")
	float MaxAspectRatio = 21.f / 9.f;

	/* 현재 뷰포트 크기를 기준으로 이 위젯이 뷰포트 안에서 실제로 차지할 영역(중앙 정렬, 최대
	   21:9)을 계산해 적용한다. NativeConstruct와 뷰포트 크기가 바뀔 때(창 크기 변경/전체화면
	   전환/해상도 변경)마다 호출된다. */
	void ApplyLetterboxSafeArea();

	void HandleViewportResized(FViewport* Viewport, uint32 Unused);

protected:
	// ---------------------------------------------------
	// UI 위젯 바인딩 (UMG의 이름과 변수명이 정확히 일치해야 함)
	// ---------------------------------------------------

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_GameStart;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Codex;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Setting;

	UPROPERTY(meta = (BindWidget))
	UButton* Btn_Exit;

	// ---------------------------------------------------
	// 버튼 밑줄 이미지 (WBP_MainLobbyUI에서 이름이 일치하면 자동 바인딩)
	// ---------------------------------------------------
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Line_GameStart;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Line_Codex;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Line_Setting;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Line_Exit;

	// ---------------------------------------------------
	// 배경/타이틀 이미지 (WBP_MainLobbyUI에서 이름이 일치하면 자동 바인딩)
	// ---------------------------------------------------
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Background;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Title;
	
	/* 계속 시계 반대 방향으로 회전하는 장식용 뱀 이미지 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Snake;

	/* 로비 배경 에셋. UTexture2D 또는 UMaterialInterface(머티리얼/머티리얼 인스턴스) 중 하나를
	 * 넣을 수 있다 - 실제 타입에 맞춰 Image_Background에 텍스처/머티리얼 브러시로 자동 적용된다. */
	UPROPERTY(EditDefaultsOnly, Category = "Lobby UI|Visuals", meta = (AllowedClasses = "/Script/Engine.Texture2D,/Script/Engine.MaterialInterface"))
	TSoftObjectPtr<UObject> BackgroundImage;

	/* 로비 타이틀 에셋. 역시 UTexture2D 또는 UMaterialInterface 중 하나를 넣을 수 있다. */
	UPROPERTY(EditDefaultsOnly, Category = "Lobby UI|Visuals", meta = (AllowedClasses = "/Script/Engine.Texture2D,/Script/Engine.MaterialInterface"))
	TSoftObjectPtr<UObject> TitleImage;

	/* Image_Snake 회전 속도(초당 각도, deg/s). 클수록 더 빠르게 회전한다. */
	UPROPERTY(EditDefaultsOnly, Category = "Lobby UI|Visuals")
	float SnakeRotationSpeed = 30.f;

	// ---------------------------------------------------
	// 띄울 UI 클래스 등록 (블루프린트 디테일 패널에서 할당)
	// ---------------------------------------------------
	UPROPERTY(EditDefaultsOnly, Category = "Lobby UI")
	TSubclassOf<UUserWidget> CodexUIClass;

	UPROPERTY(EditDefaultsOnly, Category = "Lobby UI")
	TSubclassOf<UUserWidget> SettingUIClass;

private:
	// ---------------------------------------------------
	// 생성된 UI 인스턴스 보관용 (메모리 캐싱, 중복 생성 방지)
	// ---------------------------------------------------

	UPROPERTY()
	UUserWidget* CodexUIInstance;
	
	UPROPERTY()
	UUserWidget* SettingUIInstance;
	
    // ---------------------------------------------------
    // 버튼 클릭 이벤트 처리 함수
    // ---------------------------------------------------
    
    UFUNCTION()
    void OnGameStartClicked();

    UFUNCTION()
    void OnCodexClicked();
	
    UFUNCTION()
    void OnSettingClicked();

    UFUNCTION()
    void OnExitClicked();

	// ---------------------------------------------------
	// 버튼 마우스 호버 / 언호버 이벤트 처리 함수 (밑줄 표시/숨김)
	// ---------------------------------------------------

	UFUNCTION()
	void OnGameStartHovered();
	UFUNCTION()
	void OnGameStartUnhovered();

	UFUNCTION()
	void OnCodexHovered();
	UFUNCTION()
	void OnCodexUnhovered();

	UFUNCTION()
	void OnSettingHovered();
	UFUNCTION()
	void OnSettingUnhovered();

	UFUNCTION()
	void OnExitHovered();
	UFUNCTION()
	void OnExitUnhovered();

	/* 버튼 하위 트리의 밑줄용 UImage 자동 검색 헬퍼 */
	UImage* FindChildUnderlineImage(UButton* TargetButton) const;

	// UI 인스턴스 생성 및 화면 출력
	void ShowUI(TSubclassOf<UUserWidget> UIClass, UUserWidget*& UIInstance);

	/* Resource(TSoftObjectPtr<UObject>, UTexture2D 또는 UMaterialInterface)를 로드해 Image에
	 * 텍스처/머티리얼 브러시로 적용한다. Resource가 비어있으면 아무 것도 하지 않는다. */
	void ApplyImageResource(UImage* Image, const TSoftObjectPtr<UObject>& Resource) const;

	/* Image_Snake의 현재 회전 각도(도). 매 틱 SnakeRotationSpeed만큼 감소시켜(시계 반대 방향)
	 * 계속 회전시킨다. */
	float CurrentSnakeRotationAngle = 0.f;
};
