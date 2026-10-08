// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Lobby/CNF_LobbyWidget.h"
#include "Subsystem/CNF_UISFXSubsystem.h"
#include "CodeNeonForge.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "UnrealClient.h"

UCNF_LobbyWidget::UCNF_LobbyWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FClassFinder<UUserWidget> CodexFinder(TEXT("/Game/UI/Lobby/WBP_Codex"));
	if (CodexFinder.Succeeded())
	{
		CodexUIClass = CodexFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> SettingFinder(TEXT("/Game/UI/Lobby/WBP_OptionsMenu"));
	if (SettingFinder.Succeeded())
	{
		SettingUIClass = SettingFinder.Class;
	}
}

void UCNF_LobbyWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 0. 배경/타이틀 이미지 적용 (텍스처/머티리얼 중 설정된 리소스 타입에 맞춰 자동 적용)
	ApplyImageResource(Image_Background, BackgroundImage);
	ApplyImageResource(Image_Title, TitleImage);

	// 1. 밑줄 이미지 자동 탐색 (BindWidgetOptional 미지정 또는 이름 불일치 시에도 하위 위젯 트리에서 자동 검색)
	if (!Line_GameStart) Line_GameStart = FindChildUnderlineImage(Btn_GameStart);
	if (!Line_Codex)     Line_Codex     = FindChildUnderlineImage(Btn_Codex);
	if (!Line_Setting)   Line_Setting   = FindChildUnderlineImage(Btn_Setting);
	if (!Line_Exit)      Line_Exit      = FindChildUnderlineImage(Btn_Exit);

	// 2. 초기 상태: 밑줄 모두 숨김
	if (Line_GameStart) Line_GameStart->SetVisibility(ESlateVisibility::Hidden);
	if (Line_Codex)     Line_Codex->SetVisibility(ESlateVisibility::Hidden);
	if (Line_Setting)   Line_Setting->SetVisibility(ESlateVisibility::Hidden);
	if (Line_Exit)      Line_Exit->SetVisibility(ESlateVisibility::Hidden);

	// 3. 각 버튼 클릭 및 호버/언호버 이벤트 델리게이트 바인딩
	if (Btn_GameStart)
	{
		Btn_GameStart->OnClicked.RemoveDynamic(this, &UCNF_LobbyWidget::OnGameStartClicked);
		Btn_GameStart->OnClicked.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnGameStartClicked);
		Btn_GameStart->OnHovered.RemoveDynamic(this, &UCNF_LobbyWidget::OnGameStartHovered);
		Btn_GameStart->OnHovered.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnGameStartHovered);
		Btn_GameStart->OnUnhovered.RemoveDynamic(this, &UCNF_LobbyWidget::OnGameStartUnhovered);
		Btn_GameStart->OnUnhovered.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnGameStartUnhovered);
	}
    
	if (Btn_Codex)
	{
		Btn_Codex->OnClicked.RemoveDynamic(this, &UCNF_LobbyWidget::OnCodexClicked);
		Btn_Codex->OnClicked.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnCodexClicked);
		Btn_Codex->OnHovered.RemoveDynamic(this, &UCNF_LobbyWidget::OnCodexHovered);
		Btn_Codex->OnHovered.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnCodexHovered);
		Btn_Codex->OnUnhovered.RemoveDynamic(this, &UCNF_LobbyWidget::OnCodexUnhovered);
		Btn_Codex->OnUnhovered.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnCodexUnhovered);
	}
    
	if (Btn_Setting)
	{
		Btn_Setting->OnClicked.RemoveDynamic(this, &UCNF_LobbyWidget::OnSettingClicked);
		Btn_Setting->OnClicked.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnSettingClicked);
		Btn_Setting->OnHovered.RemoveDynamic(this, &UCNF_LobbyWidget::OnSettingHovered);
		Btn_Setting->OnHovered.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnSettingHovered);
		Btn_Setting->OnUnhovered.RemoveDynamic(this, &UCNF_LobbyWidget::OnSettingUnhovered);
		Btn_Setting->OnUnhovered.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnSettingUnhovered);
	}
    
	if (Btn_Exit)
	{
		Btn_Exit->OnClicked.RemoveDynamic(this, &UCNF_LobbyWidget::OnExitClicked);
		Btn_Exit->OnClicked.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnExitClicked);
		Btn_Exit->OnHovered.RemoveDynamic(this, &UCNF_LobbyWidget::OnExitHovered);
		Btn_Exit->OnHovered.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnExitHovered);
		Btn_Exit->OnUnhovered.RemoveDynamic(this, &UCNF_LobbyWidget::OnExitUnhovered);
		Btn_Exit->OnUnhovered.AddUniqueDynamic(this, &UCNF_LobbyWidget::OnExitUnhovered);
	}

	// 화면이 21:9보다 넓어져도 이 위젯은 그 비율 이상으로 늘어나지 않고 중앙 정렬된 채 고정되도록 한다.
	ApplyLetterboxSafeArea();
	FViewport::ViewportResizedEvent.AddUObject(this, &UCNF_LobbyWidget::HandleViewportResized);
}

void UCNF_LobbyWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (Image_Snake)
	{
		// 시계 반대 방향으로 계속 회전 - UMG는 각도가 커질수록 시계 방향이므로, 반대로 돌리려면
		// 매 틱 각도를 "감소"시킨다.
		CurrentSnakeRotationAngle = FMath::Fmod(CurrentSnakeRotationAngle - SnakeRotationSpeed * InDeltaTime, 360.f);
		Image_Snake->SetRenderTransformAngle(CurrentSnakeRotationAngle);
	}
}

void UCNF_LobbyWidget::NativeDestruct()
{
	if (Btn_GameStart)
	{
		Btn_GameStart->OnClicked.RemoveAll(this);
		Btn_GameStart->OnHovered.RemoveAll(this);
		Btn_GameStart->OnUnhovered.RemoveAll(this);
	}

	if (Btn_Codex)
	{
		Btn_Codex->OnClicked.RemoveAll(this);
		Btn_Codex->OnHovered.RemoveAll(this);
		Btn_Codex->OnUnhovered.RemoveAll(this);
	}

	if (Btn_Setting)
	{
		Btn_Setting->OnClicked.RemoveAll(this);
		Btn_Setting->OnHovered.RemoveAll(this);
		Btn_Setting->OnUnhovered.RemoveAll(this);
	}

	if (Btn_Exit)
	{
		Btn_Exit->OnClicked.RemoveAll(this);
		Btn_Exit->OnHovered.RemoveAll(this);
		Btn_Exit->OnUnhovered.RemoveAll(this);
	}

	FViewport::ViewportResizedEvent.RemoveAll(this);

	Super::NativeDestruct();
}

void UCNF_LobbyWidget::HandleViewportResized(FViewport* Viewport, uint32 Unused)
{
	ApplyLetterboxSafeArea();
}

// 뷰포트 크기를 기준으로, 이 위젯이 뷰포트 안에서 중앙 정렬로 차지할 영역(최대 21:9)을 계산해
// 적용한다. CNF_CharacterSelectUI::ApplyLetterboxSafeArea와 동일한 방식.
void UCNF_LobbyWidget::ApplyLetterboxSafeArea()
{
	const FVector2D RawViewportSize = UWidgetLayoutLibrary::GetViewportSize(this);
	if (RawViewportSize.Y <= 0.f)
	{
		return;
	}

	const float CurrentAspectRatio = RawViewportSize.X / RawViewportSize.Y;

	FVector2D SafeSize = RawViewportSize;
	if (CurrentAspectRatio > MaxAspectRatio)
	{
		// 화면이 MaxAspectRatio보다 넓다 - 세로는 그대로, 가로만 그 비율만큼으로 줄여서 그 이상
		// 바깥으로 늘어나지 않게 한다.
		SafeSize.X = RawViewportSize.Y * MaxAspectRatio;
	}

	// SetPositionInViewport/SetDesiredSizeInViewport가 실제로 쓰는 좌표계는 DPI 스케일을 나눈
	// "로컬" 픽셀이다. SetPositionInViewport는 bRemoveDPIScale=true로 넘기면 알아서 나눠주지만
	// SetDesiredSizeInViewport에는 그런 옵션이 없어 크기는 직접 나눠줘야 한다 - 그래서 위치도
	// 같은 방식(직접 나눔)으로 통일해 둘이 서로 어긋나지 않게 한다.
	const float DPIScale = UWidgetLayoutLibrary::GetViewportScale(this);
	const FVector2D LocalViewportSize = (DPIScale > 0.f) ? (RawViewportSize / DPIScale) : RawViewportSize;
	const FVector2D LocalSafeSize = (DPIScale > 0.f) ? (SafeSize / DPIScale) : SafeSize;

	// Anchors는 Position/Size를 설정하는 순간 내부적으로 (0,0)으로 재설정되므로 따로 지정할
	// 필요가 없다 - Alignment(0.5, 0.5) + Position(뷰포트 중앙) 조합만으로 중앙 정렬이 완성된다.
	SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
	SetPositionInViewport(LocalViewportSize * 0.5f, false);
	SetDesiredSizeInViewport(LocalSafeSize);
}

void UCNF_LobbyWidget::OnGameStartClicked()
{
	if (Btn_GameStart) Btn_GameStart->SetIsEnabled(false);
	if (Btn_Codex)     Btn_Codex->SetIsEnabled(false);
	if (Btn_Setting)   Btn_Setting->SetIsEnabled(false);
	if (Btn_Exit)      Btn_Exit->SetIsEnabled(false);

	// Hall 레벨(마을/스테이징 허브)로 전환
	UGameplayStatics::OpenLevel(this, TEXT("Hall"));
}

void UCNF_LobbyWidget::OnCodexClicked()
{
	if (!CodexUIClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[LobbyWidget] CodexUIClass is null! Check BP_LobbyWidget."));
	}
	ShowUI(CodexUIClass, CodexUIInstance);
}


void UCNF_LobbyWidget::OnSettingClicked()
{
	if (!SettingUIClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("[LobbyWidget] SettingUIClass is null! Check BP_LobbyWidget."));
	}
	ShowUI(SettingUIClass, SettingUIInstance);
}

void UCNF_LobbyWidget::OnExitClicked()
{
	if (Btn_GameStart) Btn_GameStart->SetIsEnabled(false);
	if (Btn_Codex)     Btn_Codex->SetIsEnabled(false);
	if (Btn_Setting)   Btn_Setting->SetIsEnabled(false);
	if (Btn_Exit)      Btn_Exit->SetIsEnabled(false);

	if (APlayerController* PlayerController = GetWorld()->GetFirstPlayerController())
	{
		PlayerController->ConsoleCommand(TEXT("quit"));
	}
}

void UCNF_LobbyWidget::ShowUI(TSubclassOf<UUserWidget> UIClass, UUserWidget*& UIInstance)
{
	if (!UIClass)
	{
		UE_LOG(LogCNF, Warning, TEXT("UI 클래스가 등록되지 않았습니다! 블루프린트를 확인하세요."));
		return;
	}
	
	if (!UIInstance)
	{
		UIInstance = CreateWidget<UUserWidget>(GetWorld(), UIClass);
	}
	
	if (UIInstance && !UIInstance->IsInViewport())
	{
		UIInstance->AddToViewport(ZOrder_LobbyModal); 
	}
}

void UCNF_LobbyWidget::OnGameStartHovered()
{
	if (Line_GameStart)
	{
		Line_GameStart->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::MapNodeSelect);
}

void UCNF_LobbyWidget::OnGameStartUnhovered()
{
	if (Line_GameStart)
	{
		Line_GameStart->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UCNF_LobbyWidget::OnCodexHovered()
{
	if (Line_Codex)
	{
		Line_Codex->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::MapNodeSelect);
}

void UCNF_LobbyWidget::OnCodexUnhovered()
{
	if (Line_Codex)
	{
		Line_Codex->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UCNF_LobbyWidget::OnSettingHovered()
{
	if (Line_Setting)
	{
		Line_Setting->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::MapNodeSelect);
}

void UCNF_LobbyWidget::OnSettingUnhovered()
{
	if (Line_Setting)
	{
		Line_Setting->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UCNF_LobbyWidget::OnExitHovered()
{
	if (Line_Exit)
	{
		Line_Exit->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::MapNodeSelect);
}

void UCNF_LobbyWidget::OnExitUnhovered()
{
	if (Line_Exit)
	{
		Line_Exit->SetVisibility(ESlateVisibility::Hidden);
	}
}

UImage* UCNF_LobbyWidget::FindChildUnderlineImage(UButton* TargetButton) const
{
	if (!TargetButton)
	{
		return nullptr;
	}

	TFunction<UImage*(UWidget*)> SearchWidget;
	SearchWidget = [&SearchWidget](UWidget* Current) -> UImage*
	{
		if (!Current)
		{
			return nullptr;
		}
		if (UImage* FoundImage = Cast<UImage>(Current))
		{
			return FoundImage;
		}
		if (UPanelWidget* Panel = Cast<UPanelWidget>(Current))
		{
			for (int32 i = 0; i < Panel->GetChildrenCount(); ++i)
			{
				if (UImage* Child = SearchWidget(Panel->GetChildAt(i)))
				{
					return Child;
				}
			}
		}
		return nullptr;
	};

	return SearchWidget(TargetButton);
}

void UCNF_LobbyWidget::ApplyImageResource(UImage* Image, const TSoftObjectPtr<UObject>& Resource) const
{
	if (!Image || Resource.IsNull())
	{
		return;
	}

	UObject* LoadedResource = Resource.LoadSynchronous();
	if (UTexture2D* Texture = Cast<UTexture2D>(LoadedResource))
	{
		Image->SetBrushFromTexture(Texture, true);
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else if (UMaterialInterface* Material = Cast<UMaterialInterface>(LoadedResource))
	{
		Image->SetBrushFromMaterial(Material);
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}
