// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_CharacterPlayer2D.h"
#include "PaperFlipbookComponent.h"
#include "PaperZDAnimationComponent.h"
#include "PaperFlipbook.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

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

void ACNF_CharacterPlayer2D::SetEnemyHighlight(bool bHighlight)
{
	if (FlipbookComponent)
	{
		FlipbookComponent->SetSpriteColor(bHighlight ? HighlightTintColor : FLinearColor::White);
	}
}

void ACNF_CharacterPlayer2D::ApplySpriteFlipbook(const FCNF_SpriteFlipbookSet& InSprites)
{
	CachedSprites = InSprites;
	SetFlipbookState(CachedSprites.Idle);
}

void ACNF_CharacterPlayer2D::SetFlipbookState(const TSoftObjectPtr<UPaperFlipbook>& InFlipbook)
{
	if (!FlipbookComponent)
	{
		return;
	}

	if (InFlipbook.IsValid())
	{
		FlipbookComponent->SetFlipbook(InFlipbook.Get());
	}
	else if (!InFlipbook.IsNull())
	{
		UAssetManager::GetStreamableManager().RequestAsyncLoad(
			InFlipbook.ToSoftObjectPath(),
			FStreamableDelegate::CreateWeakLambda(this, [this, SoftFlipbook = InFlipbook]()
			{
				if (FlipbookComponent && SoftFlipbook.IsValid())
				{
					FlipbookComponent->SetFlipbook(SoftFlipbook.Get());
				}
			})
		);
	}
}

void ACNF_CharacterPlayer2D::RevertToIdleAfter(float Duration, int32 ForGeneration)
{
	FTimerHandle LocalTimerHandle;
	GetWorldTimerManager().SetTimer(
		LocalTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this, ForGeneration]()
		{
			if (ForGeneration == SpriteStateGeneration)
			{
				SetFlipbookState(CachedSprites.Idle);
			}
		}),
		Duration,
		false);
}

float ACNF_CharacterPlayer2D::PlayTransientFlipbookState(const TSoftObjectPtr<UPaperFlipbook>& InFlipbook, float FallbackDuration, bool bRevertToIdle)
{
	// 세대 값을 올려서, 이전에 예약된 Attack/Hit/Death 복귀 델리게이트를 서로 참조/취소하지 않고도 무효화한다.
	const int32 ThisGeneration = ++SpriteStateGeneration;

	if (InFlipbook.IsNull())
	{
		return FallbackDuration;
	}

	SetFlipbookState(InFlipbook);

	const UPaperFlipbook* Flipbook = InFlipbook.Get();
	const float Duration = Flipbook ? FMath::Max(0.1f, Flipbook->GetTotalDuration()) : FallbackDuration;

	if (bRevertToIdle)
	{
		RevertToIdleAfter(Duration, ThisGeneration);
	}

	return Duration;
}

float ACNF_CharacterPlayer2D::PlayAttackAnimation(const TSoftObjectPtr<UAnimMontage>& OverrideMontage)
{
	if (CachedSprites.Attack.IsNull())
	{
		return Super::PlayAttackAnimation(OverrideMontage);
	}

	return PlayTransientFlipbookState(CachedSprites.Attack, 0.6f, true);
}

void ACNF_CharacterPlayer2D::PlayHitVisual()
{
	PlayTransientFlipbookState(CachedSprites.Hit, 0.4f, true);
}

float ACNF_CharacterPlayer2D::ApplyDeathVisual()
{
	return PlayTransientFlipbookState(CachedSprites.Death, 0.0f, false);
}
