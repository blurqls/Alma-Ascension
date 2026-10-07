// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_CharacterPlayer2D.h"
#include "Character/Anim/CNF_PaperZDAnimInstance.h"
#include "CNFLogCategories.h"
#include "PaperFlipbookComponent.h"
#include "PaperZDAnimationComponent.h"
#include "AnimSequences/PaperZDAnimSequence.h"
#include "AnimSequences/PaperZDAnimSequence_Flipbook.h"
#include "PaperFlipbook.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Subsystem/CNF_SettingsSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

ACNF_CharacterPlayer2D::ACNF_CharacterPlayer2D()
{
	FlipbookComponent = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("FlipbookComponent"));
	FlipbookComponent->SetupAttachment(GetCapsuleComponent());

	PaperZDAnimComponent = CreateDefaultSubobject<UPaperZDAnimationComponent>(TEXT("PaperZDAnimComponent"));
	PaperZDAnimComponent->InitRenderComponent(FlipbookComponent);

	ShadowComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShadowComponent"));
	ShadowComponent->SetupAttachment(FlipbookComponent);
	ShadowComponent->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));
	ShadowComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShadowComponent->SetGenerateOverlapEvents(false);
	ShadowComponent->SetCastShadow(false);
	ShadowComponent->SetVisibility(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneMesh.Succeeded())
	{
		ShadowComponent->SetStaticMesh(PlaneMesh.Object);
	}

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
		RandomizeIdleStartTime(SyncCachedSequencesToAnimInstance());
	}

	// 🛡️ [PERF-01] 사망 연출 시 런타임 동기 로드로 인한 1프레임 멈춤(Hitch)을 방지하기 위해 스폰 시점에 미리 메모리 워밍업 로드
	if (!CachedSprites.Death.IsNull() && !CachedSprites.Death.IsValid())
	{
		CachedSprites.Death.LoadSynchronous();
	}
}

float ACNF_CharacterPlayer2D::GetAutoWidgetTopOffset() const
{
	if (FlipbookComponent)
	{
		const FBoxSphereBounds Bounds = GetWidgetReferenceSpriteBounds();
		return (Bounds.Origin.Z + Bounds.BoxExtent.Z) - GetActorLocation().Z;
	}
	return Super::GetAutoWidgetTopOffset();
}

FBoxSphereBounds ACNF_CharacterPlayer2D::GetWidgetReferenceSpriteBounds() const
{
	if (const UPaperFlipbook* IdleFlipbook = GetIdleReferenceFlipbook())
	{
		return IdleFlipbook->GetRenderBounds().TransformBy(FlipbookComponent->GetComponentTransform());
	}
	return FlipbookComponent->Bounds;
}

FBox ACNF_CharacterPlayer2D::GetTargetingBounds() const
{
	return FlipbookComponent ? GetWidgetReferenceSpriteBounds().GetBox() : Super::GetTargetingBounds();
}

float ACNF_CharacterPlayer2D::GetAutoWidgetBottomOffset() const
{
	if (FlipbookComponent)
	{
		const FBoxSphereBounds Bounds = GetWidgetReferenceSpriteBounds();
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
		RandomizeIdleStartTime(SyncCachedSequencesToAnimInstance());
	}

	if (!CachedSprites.Death.IsNull() && !CachedSprites.Death.IsValid())
	{
		CachedSprites.Death.LoadSynchronous();
	}

	// 스프라이트 바닥 정렬과 위젯 앵커는 스프라이트 크기에서 파생되므로, 스프라이트가 바뀌면 다시 계산한다
	// (몬스터는 SpawnActor→BeginPlay 이후에야 InitializeFromMonsterData로 실제 스프라이트가 들어온다).
	// 둘 다 스케일이 반영된 바운드를 쓰므로 스케일을 먼저 적용해야 한다.
	ApplySpriteScale(CachedSprites.SpriteScale);
	AlignSpriteBottomToActorOrigin();
	UpdateShadow();
	RefreshWidgetAnchors();
}

void ACNF_CharacterPlayer2D::ApplySpriteScale(float InSpriteScale)
{
	if (!FlipbookComponent)
	{
		return;
	}

	// 배율을 누적 곱하면 재호출 때마다 커지므로, 처음 본 BP 기본 스케일을 기준으로 매번 절대값을 설정한다.
	if (!bBaseSpriteScaleCached)
	{
		BaseSpriteScale = FlipbookComponent->GetRelativeScale3D().GetAbs();
		bBaseSpriteScaleCached = true;
	}

	FVector NewScale = BaseSpriteScale * FMath::Max(InSpriteScale, 0.1f);
	if (FlipbookComponent->GetRelativeScale3D().X < 0.0f)
	{
		NewScale.X = -NewScale.X; // 좌우 반전 상태 유지
	}
	FlipbookComponent->SetRelativeScale3D(NewScale);
}

void ACNF_CharacterPlayer2D::AlignSpriteBottomToActorOrigin()
{
	const UPaperFlipbook* IdleFlipbook = GetIdleReferenceFlipbook();
	if (!FlipbookComponent || !IdleFlipbook)
	{
		return; // 데이터상 Idle이 없으면 BP에 배치된 위치 그대로 둔다
	}

	// Sprite Pivot이 중앙이라 그림 키에 따라 바닥 높이가 달라지므로, Idle 바운드 바닥을 액터 원점 Z에 맞춘다.
	// → 스폰 Z가 같으면 캐릭터/몬스터 바닥이 한 줄로 정렬된다. 현재 트랜스폼 기준으로 매번 다시 구하므로 반복 호출해도 안전.
	const FBoxSphereBounds Bounds = IdleFlipbook->GetRenderBounds().TransformBy(FlipbookComponent->GetComponentTransform());
	const float SpriteBottomZ = Bounds.Origin.Z - Bounds.BoxExtent.Z;
	FlipbookComponent->AddWorldOffset(FVector(0.0f, 0.0f, GetActorLocation().Z - SpriteBottomZ));
}

void ACNF_CharacterPlayer2D::UpdateShadow()
{
	if (!ShadowComponent || !FlipbookComponent)
	{
		return;
	}

	const UPaperFlipbook* IdleFlipbook = GetIdleReferenceFlipbook();
	if (!ShadowMaterial || !IdleFlipbook)
	{
		ShadowComponent->SetVisibility(false);
		return;
	}

	// FlipbookComponent 로컬 공간 기준이라 스프라이트 스케일은 부모에서 자동으로 곱해진다.
	constexpr float PlaneSize = 100.0f;
	const FBoxSphereBounds LocalBounds = IdleFlipbook->GetRenderBounds();
	// 부모 스케일이 이미 SpriteScale만큼 곱해 주므로, 지수 보정분만 역으로 곱해 큰 몬스터의 그림자가 과하게 커지지 않게 한다.
	const float AppliedSpriteScale = FMath::Max(CachedSprites.SpriteScale, 0.1f);
	const float ScaleCompensation = FMath::Pow(AppliedSpriteScale, ShadowScaleExponent - 1.0f);
	const float Width = LocalBounds.BoxExtent.X * 2.0f * ShadowWidthRatio * ScaleCompensation;
	const float Height = Width * ShadowHeightRatio;

	ShadowComponent->SetMaterial(0, ShadowMaterial);
	ShadowComponent->SetRelativeScale3D(FVector(Width / PlaneSize, Height / PlaneSize, 1.0f));
	const float FeetZ = LocalBounds.Origin.Z - LocalBounds.BoxExtent.Z;
	// 스프라이트(Masked)와 같은 평면이면 깊이가 같아 발 부분 위에 그림자가 덮여 그려지므로, 카메라 반대쪽(-Y)으로 살짝 민다.
	ShadowComponent->SetRelativeLocation(FVector(LocalBounds.Origin.X, -ShadowBehindOffset, FeetZ - Height * ShadowDropRatio));
	ShadowComponent->SetVisibility(true);
}

const UPaperFlipbook* ACNF_CharacterPlayer2D::GetIdleReferenceFlipbook() const
{
	const UPaperZDAnimSequence* Sequence = CachedSprites.IdleSequence.IsValid()
		? CachedSprites.IdleSequence.Get()
		: CachedSprites.IdleSequence.LoadSynchronous();
	const UPaperZDAnimSequence_Flipbook* IdleSequence = Cast<UPaperZDAnimSequence_Flipbook>(Sequence);
	return (IdleSequence && IdleSequence->GetAnimDataSource().Num() > 0)
		? IdleSequence->GetAnimDataSource()[0].Animation.Get()
		: nullptr;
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

	if (!CachedSprites.BuffSequence.IsNull())
	{
		ZDInstance->BuffSequence = CachedSprites.BuffSequence.IsValid()
			? CachedSprites.BuffSequence.Get()
			: CachedSprites.BuffSequence.LoadSynchronous();
	}

	if (!CachedSprites.HitSequence.IsNull())
	{
		ZDInstance->HitSequence = CachedSprites.HitSequence.IsValid()
			? CachedSprites.HitSequence.Get()
			: CachedSprites.HitSequence.LoadSynchronous();
	}

	return ZDInstance;
}

void ACNF_CharacterPlayer2D::RandomizeIdleStartTime(UCNF_PaperZDAnimInstance* ZDInstance)
{
	if (!ZDInstance || !ZDInstance->IdleSequence)
	{
		return;
	}

	const float IdleDuration = ZDInstance->IdleSequence->GetTotalDuration();
	if (IdleDuration > KINDA_SMALL_NUMBER)
	{
		ZDInstance->Tick(FMath::FRandRange(0.0f, IdleDuration));
	}
}

float ACNF_CharacterPlayer2D::PlayTransientFlipbookState(const TSoftObjectPtr<UPaperFlipbook>& InFlipbook, float FallbackDuration)
{
	if (InFlipbook.IsNull())
	{
		return FallbackDuration;
	}

	// Death 플립북은 미리 로드돼 있지 않을 수 있어 여기서 동기 로드한다.
	// 사망 직후 승패 판정과 맵 전환이 바로 이어지므로, 로드가 늦으면 화면에 한 번도 안 보이고 넘어간다.
	UPaperFlipbook* Flipbook = InFlipbook.IsValid() ? InFlipbook.Get() : InFlipbook.LoadSynchronous();
	if (!Flipbook)
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CharacterPlayer2D] %s: 플립북 로드 실패 (%s) - 에셋 참조가 깨졌을 수 있음"),
			*GetName(), *InFlipbook.ToSoftObjectPath().ToString());
		return FallbackDuration;
	}

	if (!FlipbookComponent)
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CharacterPlayer2D] %s: FlipbookComponent가 없어 %s 재생 불가"), *GetName(), *Flipbook->GetName());
		return FallbackDuration;
	}

	// PaperZD가 FlipbookComponent를 수동 구동 모드로 정지시켜놔서 SetFlipbook만으론 정지 이미지로 보인다.
	// 사망 모션은 Idle로 안 돌아가고 계속 반복 재생한다.
	FlipbookComponent->SetFlipbook(Flipbook);
	FlipbookComponent->SetLooping(true);
	FlipbookComponent->PlayFromStart();
	const float Duration = FMath::Max(0.1f, Flipbook->GetTotalDuration());
	UE_LOG(LogCNFAnimation, Log, TEXT("[CharacterPlayer2D] %s: %s 재생 시작 (길이=%.2fs)"), *GetName(), *Flipbook->GetName(), Duration);
	return Duration;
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

	// 오버라이드 슬롯 재생이 끝나면 AnimBP 그래프의 Idle Play Sequence로 자동 복귀하므로 FlipbookComponent를 직접 건드리지 않는다.
	return Duration;
}

float ACNF_CharacterPlayer2D::PlayBuffAnimation()
{
	// 버프 모션이 없으면 Idle 유지
	if (CachedSprites.BuffSequence.IsNull())
	{
		return 0.6f;
	}

	UCNF_PaperZDAnimInstance* ZDInstance = SyncCachedSequencesToAnimInstance();
	float Duration = 0.6f;
	if (!ZDInstance || !ZDInstance->PlayBuff(Duration))
	{
		return 0.6f;
	}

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
	if (CachedSprites.Death.IsNull())
	{
		UE_LOG(LogCNFAnimation, Warning, TEXT("[CharacterPlayer2D] %s: DeathFlipbook이 등록되지 않음 (Death 비주얼 없이 즉시 종료)"), *GetName());
		return 0.0f;
	}

	// AnimBP가 계속 Tick하면 Idle Play Sequence가 매 프레임 FlipbookComponent를 Idle로 덮어쓴다.
	// 그러면 Death SetFlipbook이 바로 다음 프레임에 지워지므로, 사망 시 AnimBP 구동 자체를 끈다.
	if (PaperZDAnimComponent)
	{
		PaperZDAnimComponent->SetComponentTickEnabled(false);
	}

	const float Duration = PlayTransientFlipbookState(CachedSprites.Death, 0.0f);

	if (USoundBase* DeathSound = CachedSprites.DeathSFX.LoadSynchronous())
	{
		float Volume = 1.0f;
		if (const UGameInstance* GI = GetGameInstance())
		{
			if (const UCNF_SettingsSubsystem* Settings = GI->GetSubsystem<UCNF_SettingsSubsystem>())
			{
				Volume = Settings->GetEffectiveSFXVolume();
			}
		}
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation(), Volume);
	}

	// AnimBP 경로가 아니라 SetFlipbook을 직접 호출하므로 MirrorMode 자동 미러링이 적용되지 않아 여기서 수동 반전한다.
	// 남아있는 반전 상태를 물려받지 않도록 부호를 항상 명시적으로 정한다.
	if (FlipbookComponent)
	{
		FVector Scale = FlipbookComponent->GetRelativeScale3D();
		Scale.X = CachedSprites.bMirrorDeath ? -FMath::Abs(Scale.X) : FMath::Abs(Scale.X);
		FlipbookComponent->SetRelativeScale3D(Scale);
	}

	return Duration;
}

bool ACNF_CharacterPlayer2D::CanDeferAttackImpactToNotify() const
{
	return !CachedSprites.AttackSequence.IsNull();
}
