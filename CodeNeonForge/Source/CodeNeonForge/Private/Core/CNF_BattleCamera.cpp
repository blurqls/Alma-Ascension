// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_BattleCamera.h"
#include "TimerManager.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/EngineTypes.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"

ACNF_BattleCamera::ACNF_BattleCamera()
{
	PrimaryActorTick.bCanEverTick = false;

	// 세로 FOV 고정 + "가장 넓게 보일 수 있는 한계(MaxAspectRatio, 기본 21:9)" 상태를 기본값(CDO)에
	// 그대로 박아둔다. BeginPlay가 아니라 생성자에서 하는 이유: 이래야 PIE/빌드를 켜지 않은
	// 에디터의 카메라 미리보기(Camera Preview)도 이 기준으로 렌더돼서, 에디터에서 맞춘 구도가
	// 곧 "실제 게임에서 나올 수 있는 가장 넓은 범위"와 정확히 일치한다 - BeginPlay에서만 설정하면
	// 에디터 미리보기는 그 이전(디자인 타임 기본값) 기준으로 보여서 실제 게임보다 좁게 보인다.
	if (UCameraComponent* Camera = GetCameraComponent())
	{
		Camera->bOverrideAspectRatioAxisConstraint = true;
		Camera->AspectRatioAxisConstraint = EAspectRatioAxisConstraint::AspectRatio_MaintainYFOV;
		Camera->bConstrainAspectRatio = true;
		Camera->AspectRatio = MaxAspectRatio;
	}
}

void ACNF_BattleCamera::BeginPlay()
{
	Super::BeginPlay();

	// 🛡️ 기본 기준 회전값을 안전하게 캐싱하여 흔들림 미발생 후 EndPlay 시 회전 초기화(0,0,0) 방지
	ShakeBaseRotation = GetActorRotation();

	// 실제 화면 크기에 맞춰(생성자가 잡아둔 "가장 넓은 경우" 기본값에서 시작해) 21:9 캡을
	// 유지할지 풀지만 여기서 결정한다. 세로 FOV 축 고정은 이미 생성자에서 끝났으므로 반복하지 않음.
	UpdateAspectRatioConstraint();

	// 창 크기 변경/전체화면 전환/해상도 변경 등으로 뷰포트 크기가 바뀔 때마다 다시 계산한다.
	FViewport::ViewportResizedEvent.AddUObject(this, &ACNF_BattleCamera::HandleViewportResized);
}

void ACNF_BattleCamera::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FViewport::ViewportResizedEvent.RemoveAll(this);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ShakeTimerHandle);
	}
	SetActorRotation(ShakeBaseRotation);
	Super::EndPlay(EndPlayReason);
}

void ACNF_BattleCamera::HandleViewportResized(FViewport* Viewport, uint32 Unused)
{
	UpdateAspectRatioConstraint();
}

// 실제 뷰포트의 가로세로 비율을 구해서, MaxAspectRatio(기본 21:9)보다 넓으면 그 비율로
// 레터박스(양옆 검은 바) 캡핑하고, 그 이하면 레터박스 없이 화면 비율 그대로 쓴다.
void ACNF_BattleCamera::UpdateAspectRatioConstraint()
{
	UCameraComponent* Camera = GetCameraComponent();
	if (!Camera || !GEngine || !GEngine->GameViewport || !GEngine->GameViewport->Viewport)
	{
		return;
	}

	const FIntPoint ViewportSize = GEngine->GameViewport->Viewport->GetSizeXY();
	if (ViewportSize.Y <= 0)
	{
		return;
	}

	const float CurrentAspect = (float)ViewportSize.X / (float)ViewportSize.Y;
	if (CurrentAspect > MaxAspectRatio)
	{
		// MaxAspectRatio보다 화면이 더 넓다 - 그 비율로 강제 고정(레터박스)해서 준비된 배경의
		// 가로 한계를 넘지 않게 한다.
		Camera->SetConstraintAspectRatio(true);
		Camera->SetAspectRatio(MaxAspectRatio);
	}
	else
	{
		// MaxAspectRatio 이하는 화면 비율 그대로(레터박스 없음) - 세로 FOV는 위에서 고정해뒀으므로
		// 가로 시야만 화면 비율만큼 넓어진다.
		Camera->SetConstraintAspectRatio(false);
	}
}

void ACNF_BattleCamera::PlayShake(float IntensityScale)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 이미 흔들리는 중이 아닐 때만 현재 각도를 새 기준각으로 저장한다(중첩 호출 시 기준각이
	// 흔들린 값으로 덮이는 것 방지).
	if (!World->GetTimerManager().IsTimerActive(ShakeTimerHandle))
	{
		ShakeBaseRotation = GetActorRotation();
	}

	ShakeElapsed = 0.0f;
	ShakeIntensityScale = FMath::Max(0.0f, IntensityScale);
	World->GetTimerManager().SetTimer(ShakeTimerHandle, this, &ACNF_BattleCamera::TickShake, 0.016f, true);
}

void ACNF_BattleCamera::TickShake()
{
	UWorld* World = GetWorld();
	const float DeltaTime = World ? World->GetDeltaSeconds() : 0.016f;
	ShakeElapsed += DeltaTime;

	if (ShakeElapsed >= ShakeDuration)
	{
		SetActorRotation(ShakeBaseRotation);
		ShakeElapsed = 0.0f;
		ShakeIntensityScale = 1.0f;
		if (World)
		{
			World->GetTimerManager().ClearTimer(ShakeTimerHandle);
		}
		return;
	}

	// 남은 시간에 비례해 진폭이 선형으로 줄어드는 감쇠
	const float Alpha = 1.0f - (ShakeElapsed / ShakeDuration);
	const float Amplitude = ShakeAmplitude * ShakeIntensityScale;

	FRotator NewRotation = ShakeBaseRotation;
	NewRotation.Pitch += FMath::RandRange(-Amplitude, Amplitude) * Alpha;
	NewRotation.Yaw   += FMath::RandRange(-Amplitude, Amplitude) * Alpha;
	SetActorRotation(NewRotation);
}
