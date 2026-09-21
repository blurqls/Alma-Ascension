// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Lobby/CNF_OptionsMenu.h"
#include "Subsystem/CNF_SettingsSubsystem.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"

void UCNF_OptionsMenu::NativeConstruct()
{
	Super::NativeConstruct();

	UCNF_SettingsSubsystem* SettingsSub = GetSettingsSubsystem();

	// ─── 1. ComboBox 해상도 / 창모드 옵션 초기 세팅 ─────────────────────────────
	SetupComboBoxes();

	// ─── 2. Subsystem 의 현 상태로 UI 컴포넌트 초깃값 복원 ───────────────────────
	if (SettingsSub)
	{
		if (Slider_Master)
		{
			Slider_Master->SetValue(SettingsSub->MasterVolume);
		}
		if (Slider_BGM)
		{
			Slider_BGM->SetValue(SettingsSub->BGMVolume);
		}
		if (Slider_SFX)
		{
			Slider_SFX->SetValue(SettingsSub->SFXVolume);
		}
		if (CheckBox_FastMode)
		{
			CheckBox_FastMode->SetIsChecked(SettingsSub->bFastModeEnabled);
		}
		if (CheckBox_AICorrectionMode)
		{
			CheckBox_AICorrectionMode->SetIsChecked(SettingsSub->bAICorrectionModeEnabled);
		}
	}

	// ─── 3. C++ 이벤트 바인딩 ──────────────────────────────────────────────────
	if (Slider_Master)
	{
		Slider_Master->OnValueChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnMasterVolumeChanged);
		Slider_Master->OnValueChanged.AddUniqueDynamic(this, &UCNF_OptionsMenu::OnMasterVolumeChanged);
	}
	if (Slider_BGM)
	{
		Slider_BGM->OnValueChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnBGMVolumeChanged);
		Slider_BGM->OnValueChanged.AddUniqueDynamic(this, &UCNF_OptionsMenu::OnBGMVolumeChanged);
	}
	if (Slider_SFX)
	{
		Slider_SFX->OnValueChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnSFXVolumeChanged);
		Slider_SFX->OnValueChanged.AddUniqueDynamic(this, &UCNF_OptionsMenu::OnSFXVolumeChanged);
	}
	if (CheckBox_FastMode)
	{
		CheckBox_FastMode->OnCheckStateChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnFastModeCheckChanged);
		CheckBox_FastMode->OnCheckStateChanged.AddUniqueDynamic(this, &UCNF_OptionsMenu::OnFastModeCheckChanged);
	}
	if (CheckBox_AICorrectionMode)
	{
		CheckBox_AICorrectionMode->OnCheckStateChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnAICorrectionModeCheckChanged);
		CheckBox_AICorrectionMode->OnCheckStateChanged.AddUniqueDynamic(this, &UCNF_OptionsMenu::OnAICorrectionModeCheckChanged);
	}
	if (ComboBox_Resolution)
	{
		ComboBox_Resolution->OnSelectionChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnResolutionSelected);
		ComboBox_Resolution->OnSelectionChanged.AddUniqueDynamic(this, &UCNF_OptionsMenu::OnResolutionSelected);
	}
	if (ComboBox_WindowMode)
	{
		ComboBox_WindowMode->OnSelectionChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnWindowModeSelected);
		ComboBox_WindowMode->OnSelectionChanged.AddUniqueDynamic(this, &UCNF_OptionsMenu::OnWindowModeSelected);
	}
	if (ComboBox_Language)
	{
		ComboBox_Language->OnSelectionChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnLanguageSelected);
		ComboBox_Language->OnSelectionChanged.AddUniqueDynamic(this, &UCNF_OptionsMenu::OnLanguageSelected);
	}
	if (Btn_Apply)
	{
		Btn_Apply->OnClicked.RemoveDynamic(this, &UCNF_OptionsMenu::OnApplyButtonClicked);
		Btn_Apply->OnClicked.AddUniqueDynamic(this, &UCNF_OptionsMenu::OnApplyButtonClicked);
	}
	if (Btn_Close)
	{
		Btn_Close->OnClicked.RemoveDynamic(this, &UCNF_OptionsMenu::OnCloseButtonClicked);
		Btn_Close->OnClicked.AddUniqueDynamic(this, &UCNF_OptionsMenu::OnCloseButtonClicked);
	}
}

void UCNF_OptionsMenu::NativeDestruct()
{
	if (Slider_Master)
	{
		Slider_Master->OnValueChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnMasterVolumeChanged);
	}
	if (Slider_BGM)
	{
		Slider_BGM->OnValueChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnBGMVolumeChanged);
	}
	if (Slider_SFX)
	{
		Slider_SFX->OnValueChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnSFXVolumeChanged);
	}
	if (CheckBox_FastMode)
	{
		CheckBox_FastMode->OnCheckStateChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnFastModeCheckChanged);
	}
	if (CheckBox_AICorrectionMode)
	{
		CheckBox_AICorrectionMode->OnCheckStateChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnAICorrectionModeCheckChanged);
	}
	if (ComboBox_Resolution)
	{
		ComboBox_Resolution->OnSelectionChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnResolutionSelected);
	}
	if (ComboBox_WindowMode)
	{
		ComboBox_WindowMode->OnSelectionChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnWindowModeSelected);
	}
	if (ComboBox_Language)
	{
		ComboBox_Language->OnSelectionChanged.RemoveDynamic(this, &UCNF_OptionsMenu::OnLanguageSelected);
	}
	if (Btn_Apply)
	{
		Btn_Apply->OnClicked.RemoveDynamic(this, &UCNF_OptionsMenu::OnApplyButtonClicked);
	}
	if (Btn_Close)
	{
		Btn_Close->OnClicked.RemoveDynamic(this, &UCNF_OptionsMenu::OnCloseButtonClicked);
	}

	Super::NativeDestruct();
}

UCNF_SettingsSubsystem* UCNF_OptionsMenu::GetSettingsSubsystem() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UCNF_SettingsSubsystem>() : nullptr;
}

void UCNF_OptionsMenu::OnLanguageRefreshed_Implementation()
{
	// 언어 전환 시 CNFLOC 번역된 콤보박스 라벨(창모드 등)을 현재 설정값 그대로 다시 채운다.
	SetupComboBoxes();
}

void UCNF_OptionsMenu::SetupComboBoxes()
{
	// ─── 해상도 콤보박스 ───────────────────────────────────────────────────────
	if (ComboBox_Resolution)
	{
		ComboBox_Resolution->ClearOptions();
		ComboBox_Resolution->AddOption(TEXT("1920x1080"));
		ComboBox_Resolution->AddOption(TEXT("2560x1440"));
		ComboBox_Resolution->AddOption(TEXT("1280x720"));
		ComboBox_Resolution->AddOption(TEXT("3840x2160"));

		// 현재 설정값과 매칭
		if (GEngine && GEngine->GetGameUserSettings())
		{
			FIntPoint Res = GEngine->GetGameUserSettings()->GetScreenResolution();
			FString CurrentResStr = FString::Printf(TEXT("%dx%d"), Res.X, Res.Y);
			ComboBox_Resolution->SetSelectedOption(CurrentResStr);
		}
		else
		{
			ComboBox_Resolution->SetSelectedOption(TEXT("1920x1080"));
		}
	}

	// ─── 창모드 콤보박스 ───────────────────────────────────────────────────────
	if (ComboBox_WindowMode)
	{
		ComboBox_WindowMode->ClearOptions();
		// 옵션 순서(인덱스)가 곧 창모드를 의미한다 → OnWindowModeSelected 는 문자열이 아니라 인덱스로 분기하므로
		// 아래 표시 문구는 자유롭게 번역해도 콜백 로직이 깨지지 않는다.
		ComboBox_WindowMode->AddOption(CNFLOC("UI.Options.WindowMode.Fullscreen", "전체 화면 (Fullscreen)").ToString());          // index 0
		ComboBox_WindowMode->AddOption(CNFLOC("UI.Options.WindowMode.Windowed", "창 모드 (Windowed)").ToString());                // index 1
		ComboBox_WindowMode->AddOption(CNFLOC("UI.Options.WindowMode.WindowedFullscreen", "전체 창 모드 (Windowed Fullscreen)").ToString()); // index 2

		if (GEngine && GEngine->GetGameUserSettings())
		{
			EWindowMode::Type Mode = GEngine->GetGameUserSettings()->GetFullscreenMode();
			switch (Mode)
			{
			case EWindowMode::Windowed:
				ComboBox_WindowMode->SetSelectedIndex(1);
				break;
			case EWindowMode::WindowedFullscreen:
				ComboBox_WindowMode->SetSelectedIndex(2);
				break;
			case EWindowMode::Fullscreen:
			default:
				ComboBox_WindowMode->SetSelectedIndex(0);
				break;
			}
		}
	}

	// ─── 언어 콤보박스 ─────────────────────────────────────────────────────────
	if (ComboBox_Language)
	{
		ComboBox_Language->ClearOptions();
		ComboBox_Language->AddOption(TEXT("한국어"));
		ComboBox_Language->AddOption(TEXT("English"));
		ComboBox_Language->AddOption(TEXT("日本語"));

		FString CurCulture = TEXT("ko");
		if (UGameInstance* GI = GetGameInstance())
		{
			if (const UCNF_LocSubsystem* LocSub = GI->GetSubsystem<UCNF_LocSubsystem>())
			{
				CurCulture = LocSub->CurrentCulture;
			}
		}

		if (CurCulture == TEXT("en"))       ComboBox_Language->SetSelectedOption(TEXT("English"));
		else if (CurCulture == TEXT("ja"))  ComboBox_Language->SetSelectedOption(TEXT("日本語"));
		else                                ComboBox_Language->SetSelectedOption(TEXT("한국어"));
	}
}

// ─── 콜백 핸들러 구현 ─────────────────────────────────────────────────────────

void UCNF_OptionsMenu::OnMasterVolumeChanged(float Value)
{
	if (UCNF_SettingsSubsystem* SettingsSub = GetSettingsSubsystem())
	{
		SettingsSub->SetMasterVolume(Value);
	}
}

void UCNF_OptionsMenu::OnBGMVolumeChanged(float Value)
{
	if (UCNF_SettingsSubsystem* SettingsSub = GetSettingsSubsystem())
	{
		SettingsSub->SetBGMVolume(Value);
	}
}

void UCNF_OptionsMenu::OnSFXVolumeChanged(float Value)
{
	if (UCNF_SettingsSubsystem* SettingsSub = GetSettingsSubsystem())
	{
		SettingsSub->SetSFXVolume(Value);
	}
}

void UCNF_OptionsMenu::OnFastModeCheckChanged(bool bIsChecked)
{
	if (UCNF_SettingsSubsystem* SettingsSub = GetSettingsSubsystem())
	{
		SettingsSub->SetFastModeEnabled(bIsChecked);
	}
}

void UCNF_OptionsMenu::OnAICorrectionModeCheckChanged(bool bIsChecked)
{
	if (UCNF_SettingsSubsystem* SettingsSub = GetSettingsSubsystem())
	{
		SettingsSub->SetAICorrectionModeEnabled(bIsChecked);
	}
}

void UCNF_OptionsMenu::OnResolutionSelected(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	UCNF_SettingsSubsystem* SettingsSub = GetSettingsSubsystem();
	if (!SettingsSub)
	{
		return;
	}

	FString WidthStr, HeightStr;
	if (SelectedItem.Split(TEXT("x"), &WidthStr, &HeightStr))
	{
		const int32 Width = FCString::Atoi(*WidthStr);
		const int32 Height = FCString::Atoi(*HeightStr);
		if (Width > 0 && Height > 0)
		{
			SettingsSub->SetScreenResolution(Width, Height);
		}
	}
}

void UCNF_OptionsMenu::OnWindowModeSelected(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	UCNF_SettingsSubsystem* SettingsSub = GetSettingsSubsystem();
	if (!SettingsSub)
	{
		return;
	}

	// 표시 문구가 번역되어도 안전하도록 문자열이 아닌 옵션 인덱스로 분기한다(AddOption 순서와 일치).
	const int32 Index = ComboBox_WindowMode ? ComboBox_WindowMode->GetSelectedIndex() : 0;
	switch (Index)
	{
	case 1:
		SettingsSub->SetWindowMode(EWindowMode::Windowed);
		break;
	case 2:
		SettingsSub->SetWindowMode(EWindowMode::WindowedFullscreen);
		break;
	case 0:
	default:
		SettingsSub->SetWindowMode(EWindowMode::Fullscreen);
		break;
	}
}

void UCNF_OptionsMenu::OnLanguageSelected(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	// 사용자 직접 선택만 처리(초기 SetSelectedOption 의 Direct 이벤트 무시)
	if (SelectionType == ESelectInfo::Direct)
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	UCNF_LocSubsystem* LocSub = GI ? GI->GetSubsystem<UCNF_LocSubsystem>() : nullptr;
	if (!LocSub)
	{
		return;
	}

	FString Culture = TEXT("ko");
	if (SelectedItem == TEXT("English"))      Culture = TEXT("en");
	else if (SelectedItem == TEXT("日本語"))  Culture = TEXT("ja");

	LocSub->SetLanguage(Culture);
}

void UCNF_OptionsMenu::OnApplyButtonClicked()
{
	if (UCNF_SettingsSubsystem* SettingsSub = GetSettingsSubsystem())
	{
		SettingsSub->ApplyAndSaveSettings();
	}
}

void UCNF_OptionsMenu::OnCloseButtonClicked()
{
	ClosePopup();
}
