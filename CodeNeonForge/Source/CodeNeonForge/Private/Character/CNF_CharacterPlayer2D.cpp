// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_CharacterPlayer2D.h"
#include "Character/Anim/CNF_PaperZDAnimInstance.h"
#include "CNFLogCategories.h"
#include "PaperFlipbookComponent.h"
#include "PaperZDAnimationComponent.h"
#include "AnimSequences/PaperZDAnimSequence.h"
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

void ACNF_CharacterPlayer2D::BeginPlay()
{
	Super::BeginPlay();

	// PossessedBy가 PaperZDAnimComponent::BeginPlay()보다 먼저 돌면 ApplySpriteFlipbook()에서 세팅한
	// 시퀀스가 그 BeginPlay의 AnimInstance 재생성으로 날아갈 수 있다. Super::BeginPlay()가 끝난 지금은
	// 컴포넌트 BeginPlay도 전부 끝난 시점이라, 여기서 한 번 더 동기화하면 순서와 무관하게 Idle이 반영된다.
	if (!CachedSprites.IdleSequence.IsNull() || !CachedSprites.AttackSequence.IsNull() || !CachedSprites.HitSequence.IsNull())
	{
		SyncCachedSequencesToAnimInstance();
	}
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

	if (!CachedSprites.IdleSequence.IsNull() || !CachedSprites.AttackSequence.IsNull() || !CachedSprites.HitSequence.IsNull())
	{
		SyncCachedSequencesToAnimInstance();
	}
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

UCNF_PaperZDAnimInstance* ACNF_CharacterPlayer2D::SyncCachedSequencesToAnimInstance()
{
	if (!PaperZDAnimComponent)
	{
		return nullptr;
	}

	UCNF_PaperZDAnimInstance* ZDInstance = Cast<UCNF_PaperZDAnimInstance>(PaperZDAnimComponent->GetOrCreateAnimInstance());
	if (!ZDInstance)
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CharacterPlayer2D] %s: AnimInstance가 UCNF_PaperZDAnimInstance 기반이 아님 (PaperZDAnimComponent의 AnimInstanceClass 확인)"), *GetName());
		return nullptr;
	}

	if (!CachedSprites.IdleSequence.IsNull())
	{
		ZDInstance->IdleSequence = CachedSprites.IdleSequence.IsValid()
			? CachedSprites.IdleSequence.Get()
			: CachedSprites.IdleSequence.LoadSynchronous();
	}

	if (!CachedSprites.AttackSequence.IsNull())
	{
		ZDInstance->AttackSequence = CachedSprites.AttackSequence.IsValid()
			? CachedSprites.AttackSequence.Get()
			: CachedSprites.AttackSequence.LoadSynchronous();
	}

	if (!CachedSprites.HitSequence.IsNull())
	{
		ZDInstance->HitSequence = CachedSprites.HitSequence.IsValid()
			? CachedSprites.HitSequence.Get()
			: CachedSprites.HitSequence.LoadSynchronous();
	}

	return ZDInstance;
}

float ACNF_CharacterPlayer2D::PlayTransientFlipbookState(const TSoftObjectPtr<UPaperFlipbook>& InFlipbook, float FallbackDuration)
{
	if (InFlipbook.IsNull())
	{
		return FallbackDuration;
	}

	SetFlipbookState(InFlipbook);

	const UPaperFlipbook* Flipbook = InFlipbook.Get();
	return Flipbook ? FMath::Max(0.1f, Flipbook->GetTotalDuration()) : FallbackDuration;
}

float ACNF_CharacterPlayer2D::PlayAttackAnimation(const TSoftObjectPtr<UAnimMontage>& OverrideMontage)
{
	if (CachedSprites.AttackSequence.IsNull())
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CharacterPlayer2D] %s: AttackSequence가 등록되지 않음 (AttackFlipbook 폴백 없음, 의도된 동작)"), *GetName());
		return 0.6f;
	}

	// BeginPlay()가 AnimInstance를 다시 만들어버릴 수 있어서, 쓰기 직전에 다시 동기화한다.
	UCNF_PaperZDAnimInstance* ZDInstance = SyncCachedSequencesToAnimInstance();
	if (!ZDInstance)
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CharacterPlayer2D] %s: AttackSequence가 등록됐지만 재생 불가"), *GetName());
		return 0.6f;
	}

	float Duration = 0.6f;
	if (!ZDInstance->PlayAttack(Duration))
	{
		return 0.6f; // 실패 사유는 UCNF_PaperZDAnimInstance::PlayAttack()에서 이미 로그로 남김
	}

	// 오버라이드 슬롯 재생이 끝나면 AnimBP 그래프의 Idle Play Sequence로 자동 복귀하므로,
	// FlipbookComponent를 직접 건드리는 SetFlipbookState는 호출하지 않는다.
	return Duration;
}

void ACNF_CharacterPlayer2D::PlayHitVisual()
{
	if (CachedSprites.HitSequence.IsNull())
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CharacterPlayer2D] %s: HitSequence가 등록되지 않음 (Hit 플립북 폴백 없음, 의도된 동작)"), *GetName());
		return;
	}

	// BeginPlay()가 AnimInstance를 다시 만들어버릴 수 있어서, 쓰기 직전에 다시 동기화한다.
	UCNF_PaperZDAnimInstance* ZDInstance = SyncCachedSequencesToAnimInstance();
	if (!ZDInstance)
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CharacterPlayer2D] %s: HitSequence가 등록됐지만 재생 불가"), *GetName());
		return;
	}

	ZDInstance->PlayHit(); // 실패 사유는 UCNF_PaperZDAnimInstance::PlayHit()에서 이미 로그로 남김
}

float ACNF_CharacterPlayer2D::ApplyDeathVisual()
{
	return PlayTransientFlipbookState(CachedSprites.Death, 0.0f);
}

bool ACNF_CharacterPlayer2D::CanDeferAttackImpactToNotify() const
{
	return !CachedSprites.AttackSequence.IsNull();
}
