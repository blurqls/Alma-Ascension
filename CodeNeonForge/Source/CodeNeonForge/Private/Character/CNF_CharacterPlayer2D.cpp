// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_CharacterPlayer2D.h"
#include "PaperFlipbookComponent.h"
#include "PaperZDAnimationComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"

ACNF_CharacterPlayer2D::ACNF_CharacterPlayer2D()
{
	FlipbookComponent = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("FlipbookComponent"));
	FlipbookComponent->SetupAttachment(GetCapsuleComponent());

	PaperZDAnimComponent = CreateDefaultSubobject<UPaperZDAnimationComponent>(TEXT("PaperZDAnimComponent"));
	PaperZDAnimComponent->InitRenderComponent(FlipbookComponent);

	// 기존 3D 스켈레탈 메시는 화면에서만 숨기고, 콜리전/무브먼트는 그대로 캡슐이 담당한다.
	GetMesh()->SetVisibility(false);
	GetMesh()->SetHiddenInGame(true);
}

float ACNF_CharacterPlayer2D::GetAutoWidgetTopOffset() const
{
	if (FlipbookComponent)
	{
		const FBoxSphereBounds Bounds = FlipbookComponent->Bounds;
		return (Bounds.Origin.Z + Bounds.BoxExtent.Z) - GetActorLocation().Z;
	}
	return Super::GetAutoWidgetTopOffset();
}

float ACNF_CharacterPlayer2D::GetAutoWidgetBottomOffset() const
{
	if (FlipbookComponent)
	{
		const FBoxSphereBounds Bounds = FlipbookComponent->Bounds;
		return (Bounds.Origin.Z - Bounds.BoxExtent.Z) - GetActorLocation().Z;
	}
	return Super::GetAutoWidgetBottomOffset();
}

UPrimitiveComponent* ACNF_CharacterPlayer2D::GetHighlightTargetComponent() const
{
	return FlipbookComponent;
}
