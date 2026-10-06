#include "UI/Hall/CNF_CharacterSelectNavBar.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "CodeNeonForge.h"

void UCNF_CharacterSelectNavBar::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Back)
	{
		Btn_Back->OnClicked.RemoveDynamic(this, &UCNF_CharacterSelectNavBar::HandleBackClicked);
		Btn_Back->OnClicked.AddUniqueDynamic(this, &UCNF_CharacterSelectNavBar::HandleBackClicked);
		Btn_Back->OnHovered.RemoveDynamic(this, &UCNF_CharacterSelectNavBar::HandleBackHovered);
		Btn_Back->OnHovered.AddUniqueDynamic(this, &UCNF_CharacterSelectNavBar::HandleBackHovered);
		Btn_Back->OnUnhovered.RemoveDynamic(this, &UCNF_CharacterSelectNavBar::HandleBackUnhovered);
		Btn_Back->OnUnhovered.AddUniqueDynamic(this, &UCNF_CharacterSelectNavBar::HandleBackUnhovered);
	}
	else
	{
		// 🛠️ 진단용 로그 - WBP_CharacterSelectNavBar 안의 버튼 이름이 정확히 "Btn_Back"인지,
		// 그리고 이 블루프린트 자체가 컴파일/저장됐는지 확인하세요.
		UE_LOG(LogCNF, Warning, TEXT("[CharacterSelectNavBar] Btn_Back 바인딩 실패"));
	}

	if (Btn_Embark)
	{
		Btn_Embark->OnClicked.RemoveDynamic(this, &UCNF_CharacterSelectNavBar::HandleEmbarkClicked);
		Btn_Embark->OnClicked.AddUniqueDynamic(this, &UCNF_CharacterSelectNavBar::HandleEmbarkClicked);
		Btn_Embark->OnHovered.RemoveDynamic(this, &UCNF_CharacterSelectNavBar::HandleEmbarkHovered);
		Btn_Embark->OnHovered.AddUniqueDynamic(this, &UCNF_CharacterSelectNavBar::HandleEmbarkHovered);
		Btn_Embark->OnUnhovered.RemoveDynamic(this, &UCNF_CharacterSelectNavBar::HandleEmbarkUnhovered);
		Btn_Embark->OnUnhovered.AddUniqueDynamic(this, &UCNF_CharacterSelectNavBar::HandleEmbarkUnhovered);
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[CharacterSelectNavBar] Btn_Embark 바인딩 실패"));
	}
}

void UCNF_CharacterSelectNavBar::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	TickHoverImageScale(Image_Back1, Image_Back2, CurrentBackImageScale, TargetBackImageScale, InDeltaTime);
	TickHoverImageScale(Image_Embark1, Image_Embark2, CurrentEmbarkImageScale, TargetEmbarkImageScale, InDeltaTime);

	if (!CurrentPersonalColor.Equals(TargetPersonalColor, 0.01f))
	{
		CurrentPersonalColor = FMath::CInterpTo(CurrentPersonalColor, TargetPersonalColor, InDeltaTime, PersonalColorTransitionSpeed);

		if (Image_Back1)
		{
			Image_Back1->SetColorAndOpacity(CurrentPersonalColor);
		}
		if (Image_Embark1)
		{
			Image_Embark1->SetColorAndOpacity(CurrentPersonalColor);
		}
	}
}

void UCNF_CharacterSelectNavBar::TickHoverImageScale(UImage* ImageA, UImage* ImageB, FVector2D& CurrentScale, FVector2D& TargetScale, float DeltaTime) const
{
	if (CurrentScale.Equals(TargetScale, 0.001f))
	{
		return;
	}

	CurrentScale = FMath::Vector2DInterpTo(CurrentScale, TargetScale, DeltaTime, HoverInterpSpeed);

	if (ImageA)
	{
		ImageA->SetRenderScale(CurrentScale);
	}
	if (ImageB)
	{
		ImageB->SetRenderScale(CurrentScale);
	}
}

void UCNF_CharacterSelectNavBar::SetBackEnabled(bool bInEnabled)
{
	if (Btn_Back)
	{
		Btn_Back->SetIsEnabled(bInEnabled);
	}
}

void UCNF_CharacterSelectNavBar::SetEmbarkEnabled(bool bInEnabled)
{
	if (Btn_Embark)
	{
		Btn_Embark->SetIsEnabled(bInEnabled);
	}
}

void UCNF_CharacterSelectNavBar::SetPersonalColor(FLinearColor InColor)
{
	// 목표만 설정 - 실제 색상 변화는 NativeTick의 보간이 부드럽게 처리한다.
	TargetPersonalColor = InColor;
}

void UCNF_CharacterSelectNavBar::SetImagesRenderOpacity(float InOpacity)
{
	if (Image_Back1)
	{
		Image_Back1->SetRenderOpacity(InOpacity);
	}
	if (Image_Back2)
	{
		Image_Back2->SetRenderOpacity(InOpacity);
	}
	if (Image_Embark1)
	{
		Image_Embark1->SetRenderOpacity(InOpacity);
	}
	if (Image_Embark2)
	{
		Image_Embark2->SetRenderOpacity(InOpacity);
	}
}

void UCNF_CharacterSelectNavBar::HandleBackClicked()
{
	OnBackClicked.Broadcast();
}

void UCNF_CharacterSelectNavBar::HandleEmbarkClicked()
{
	OnEmbarkClicked.Broadcast();
}

void UCNF_CharacterSelectNavBar::HandleBackHovered()
{
	TargetBackImageScale = HoverImageScale;
}

void UCNF_CharacterSelectNavBar::HandleBackUnhovered()
{
	TargetBackImageScale = FVector2D(1.f, 1.f);
}

void UCNF_CharacterSelectNavBar::HandleEmbarkHovered()
{
	TargetEmbarkImageScale = HoverImageScale;
}

void UCNF_CharacterSelectNavBar::HandleEmbarkUnhovered()
{
	TargetEmbarkImageScale = FVector2D(1.f, 1.f);
}
