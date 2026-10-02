#include "UI/CNF_WidgetBase.h"
#include "Core/CNF_GameInstance.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"

void UCNF_WidgetBase::NativeConstruct()
{
	Super::NativeConstruct();

	ApplySharedUIFont();
}

void UCNF_WidgetBase::ApplySharedUIFont()
{
	if (!WidgetTree)
	{
		return;
	}

	UCNF_GameInstance* GI = UCNF_GameInstance::Get(this);

	// 이 위젯 자체에 폰트가 지정돼 있으면 그걸 우선 사용하고, 없으면 프로젝트 공통 폰트를 사용한다.
	const FSlateFontInfo* FontToApply = nullptr;
	if (WidgetFont.FontObject)
	{
		FontToApply = &WidgetFont;
	}
	else if (GI && GI->DefaultUIFont.FontObject)
	{
		FontToApply = &GI->DefaultUIFont;
	}

	if (!FontToApply)
	{
		return;
	}

	// 폰트 패밀리(타입페이스)만 교체하고, 각 텍스트블록이 개별로 가진 Size/Outline/자간 등은
	// 그대로 둔다. FSlateFontInfo를 통째로 덮어쓰면 WBP마다 다르게 잡아둔 글자 크기까지
	// 전부 공용 값 하나로 강제 통일돼버리기 때문.
	const UObject* FontObjectToApply = FontToApply->FontObject;
	UObject* FontMaterialToApply = FontToApply->FontMaterial;
	const FName TypefaceToApply = FontToApply->TypefaceFontName;

	// 이 폰트의 ascender/descender가 치우쳐 있어 글자가 라인 박스 안에서 위/아래로 쏠려 보이는
	// 문제를 보정한다. 이 위젯이 개별 보정값을 켰으면 그걸 쓰고, 아니면 GameInstance 전역값을 따른다.
	const float BaselineOffsetRatio = bOverrideTextBaselineOffsetRatio
		? TextBaselineOffsetRatioOverride
		: (GI ? GI->DefaultTextBaselineOffsetRatio : 0.f);

	WidgetTree->ForEachWidget([FontObjectToApply, FontMaterialToApply, TypefaceToApply, BaselineOffsetRatio](UWidget* Widget)
	{
		if (UTextBlock* TextBlock = Cast<UTextBlock>(Widget))
		{
			FSlateFontInfo CurrentFont = TextBlock->GetFont();
			CurrentFont.FontObject = FontObjectToApply;
			CurrentFont.FontMaterial = FontMaterialToApply;
			CurrentFont.TypefaceFontName = TypefaceToApply;
			TextBlock->SetFont(CurrentFont);

			if (!FMath::IsNearlyZero(BaselineOffsetRatio))
			{
				// 폰트 크기에 비례한 보정값이라 글자 크기가 다른 텍스트블록들에도 똑같이 자연스럽게 맞는다.
				TextBlock->SetRenderTranslation(FVector2D(0.f, CurrentFont.Size * BaselineOffsetRatio));
			}
		}
	});
}
