// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "CNF_BattleCamera.generated.h"

class FViewport;

/**
 * 전투 화면(사이드뷰)에 쓰이는 전용 카메라 액터. 레벨에 "딱 하나만" 배치하며, ACNF_GameMode가
 * BattleCameraTag로 찾아 PC->SetViewTarget()으로 전환해 쓴다(위치/회전/줌은 레벨에 배치한 그대로,
 * 코드가 건드리지 않음) - 몬스터 스폰 포인트/스테이지 배경과 동일한 "전용 액터를 태그로 찾아
 * GameMode가 제어하는" 패턴.
 * 일반 ACameraActor와 다른 점 두 가지:
 * 1) 피격/타격 시 짧게 흔들렸다가 원래 각도로 복귀하는 셰이크 연출을 이 카메라 자신이 직접
 *    관리한다 - GameMode는 그냥 PlayShake()만 호출해주면 된다.
 * 2) 화면 가로세로 비율이 넓어져도(울트라와이드 모니터 등) 세로 시야각(FOV)은 항상 고정하고,
 *    가로만 넓어지게 하되, 준비된 배경 그림이 감당할 수 있는 한계(MaxAspectRatio, 기본 21:9)를
 *    넘어서면 그 이상은 레터박스(양옆 검은 바)로 잘라 더 안 보이게 한다.
 */
UCLASS()
class CODENEONFORGE_API ACNF_BattleCamera : public ACameraActor
{
	GENERATED_BODY()

public:
	ACNF_BattleCamera();

	/* 짧은 시간 동안 무작위로 흔들었다가 원래 각도로 복귀시킨다. IntensityScale로 진폭을
	   조절한다(예: 완전 방어 시 약하게, 실제 피격 시 강하게). */
	UFUNCTION(BlueprintCallable, Category = "Battle|Camera")
	void PlayShake(float IntensityScale = 1.0f);

	/* 이 카메라가 레터박스로 캡핑하는 최대 가로세로 비율(기본 21:9). UI 쪽(예: UCNF_DungeonWidget)이
	   자기 화면 영역을 이 카메라가 실제로 비추는 영역과 맞추기 위해 참조한다 - 값이 두 군데(카메라/
	   UI)에서 따로 놀지 않도록 UI는 이 값을 그대로 읽어가서 쓴다. */
	UFUNCTION(BlueprintPure, Category = "Battle|Camera")
	float GetMaxAspectRatio() const { return MaxAspectRatio; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/* 흔들림 지속시간(초). */
	UPROPERTY(EditDefaultsOnly, Category = "Battle|Camera")
	float ShakeDuration = 0.15f;

	/* 흔들림 최대 각도(도). */
	UPROPERTY(EditDefaultsOnly, Category = "Battle|Camera")
	float ShakeAmplitude = 3.0f;

	/* 화면이 이 비율보다 넓어지면(가로/세로), 그 이상은 레터박스로 잘라 이 비율을 넘지 않게
	   한다. 기본값 21.f/9.f ≈ 2.3333 - 준비된 배경 그림의 가로 한계에 맞춰 조절할 것. */
	UPROPERTY(EditDefaultsOnly, Category = "Battle|Camera")
	float MaxAspectRatio = 21.f / 9.f;

private:
	/* PlayShake 진행 중 반복 호출되어 흔들림 오프셋을 갱신하고, 종료 시 원래 각도로 복귀시킨다. */
	void TickShake();

	FTimerHandle ShakeTimerHandle;
	FRotator ShakeBaseRotation = FRotator::ZeroRotator;
	float ShakeElapsed = 0.0f;
	float ShakeIntensityScale = 1.0f;

	/* 현재 뷰포트의 실제 가로세로 비율을 확인해, MaxAspectRatio보다 넓으면 그 비율로 레터박스
	   캡핑하고 그 이하면(레터박스 없이) 화면 비율 그대로 쓰도록 카메라 컴포넌트를 갱신한다.
	   BeginPlay와 뷰포트 크기가 바뀔 때(창 크기 변경/전체화면 전환/해상도 변경)마다 호출된다. */
	void UpdateAspectRatioConstraint();

	void HandleViewportResized(FViewport* Viewport, uint32 Unused);
};
