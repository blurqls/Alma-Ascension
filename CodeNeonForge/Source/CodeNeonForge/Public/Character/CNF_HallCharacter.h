// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "CNF_HallCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

/**
 * Hall(마을/스테이징 허브) 레벨 전용 간단한 플레이어 캐릭터
 * - WASD 이동, Space 점프
 * - 카메라는 캐릭터 회전과 무관하게 항상 고정된 각도를 유지하는 2.5D 시점
 * - 인풋 액션/매핑 컨텍스트는 에디터(블루프린트 디테일 패널)에서 직접 할당
 */
UCLASS()
class CODENEONFORGE_API ACNF_HallCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ACNF_HallCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// ---------------------------------------------------
	// 입력 처리 함수
	// ---------------------------------------------------
	void Move(const FInputActionValue& Value);
	void StartJump(const FInputActionValue& Value);
	void StopJump(const FInputActionValue& Value);
	void Interact();

protected:
	// ---------------------------------------------------
	// 2.5D 고정 시점 카메라
	// ---------------------------------------------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FollowCamera;

	// 카메라 고정 각도 및 거리 (에디터/블루프린트에서 조정 가능)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	FRotator FixedCameraRotation = FRotator(-15.f, 90.f, 0.f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	float CameraArmLength = 1000.f;

	// ---------------------------------------------------
	// 인풋 액션 / 매핑 컨텍스트 (에디터에서 직접 할당)
	// ---------------------------------------------------
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	/* 상호작용 기본 키 (기본값: F) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	FKey DefaultInteractKey = EKeys::F;
};
