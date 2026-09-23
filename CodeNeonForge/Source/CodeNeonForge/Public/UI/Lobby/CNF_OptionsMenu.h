// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_OptionsMenu.generated.h"

class USlider;
class UCheckBox;
class UComboBoxString;
class UButton;
class UCNF_SettingsSubsystem;

/**
 * CodeNeonForge 옵션 메뉴 UI 베이스 클래스.
 * WBP_OptionsMenu 블루프린트에 상속받아 사용하며,
 * BindWidget 위젯들과 C++ CNF_SettingsSubsystem을 자동으로 유기적 연결합니다.
 * CNF_PopupBaseUI를 상속받아 ESC 닫기 및 포커스 처리가 통합 지원됩니다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_OptionsMenu : public UCNF_PopupBaseUI, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// ─── UI BindWidget 매핑 ───────────────────────────────────────────────────

	/* 마스터 음량 슬라이더 (0.0 ~ 1.0) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> Slider_Master;

	/* BGM 음량 슬라이더 (0.0 ~ 1.0) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> Slider_BGM;

	/* SFX 음량 슬라이더 (0.0 ~ 1.0) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> Slider_SFX;

	/* FastMode 2배속 연출 토글 체크박스 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCheckBox> CheckBox_FastMode;

	/* 🤖 AI 보정모드 옵션 토글 체크박스 (BindWidgetOptional) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCheckBox> CheckBox_AICorrectionMode;

	/* 해상도 선택 드롭다운 콤보박스 (예: 1920x1080, 2560x1440, 1280x720) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> ComboBox_Resolution;

	/* 화면 창 모드 선택 드롭다운 콤보박스 (전체화면, 창모드, 전체창모드) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> ComboBox_WindowMode;

	/* 🌐 언어 선택 드롭다운 콤보박스 (한국어 / English / 日本語). WBP 에 없어도 무방(Optional). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UComboBoxString> ComboBox_Language;

	/* 설정 적용 & 저장 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Apply;

	/* 메뉴 닫기 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Close;

private:
	// ─── 이벤트 콜백 핸들러 ──────────────────────────────────────────────────────

	UFUNCTION()
	void OnMasterVolumeChanged(float Value);

	UFUNCTION()
	void OnBGMVolumeChanged(float Value);

	UFUNCTION()
	void OnSFXVolumeChanged(float Value);

	UFUNCTION()
	void OnFastModeCheckChanged(bool bIsChecked);

	UFUNCTION()
	void OnAICorrectionModeCheckChanged(bool bIsChecked);

	UFUNCTION()
	void OnResolutionSelected(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void OnWindowModeSelected(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void OnLanguageSelected(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void OnApplyButtonClicked();

	UFUNCTION()
	void OnCloseButtonClicked();

	/* Settings Subsystem 안전 참조 가져오기 */
	UCNF_SettingsSubsystem* GetSettingsSubsystem() const;

	/* 해상도/창모드 콤보박스 옵션 목록 초기화 */
	void SetupComboBoxes();
};
