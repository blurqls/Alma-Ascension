// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/CNF_HallCharacter.h"
#include "Character/CNF_NPCBase.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Kismet/GameplayStatics.h"
#include "CodeNeonForge.h"

ACNF_HallCharacter::ACNF_HallCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	// 컨트롤러 회전과 무관하게, 캐릭터는 이동 방향을 바라보도록 회전
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->JumpZVelocity = 600.f;
	GetCharacterMovement()->AirControl = 0.35f;

	// 2.5D 고정 시점 카메라: 캐릭터가 회전해도 카메라 각도는 항상 동일하게 유지
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = CameraArmLength;
	CameraBoom->SetRelativeRotation(FixedCameraRotation);
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bDoCollisionTest = false;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
}

void ACNF_HallCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 생성자 이후 디테일 패널에서 값이 바뀌었을 수 있으므로 재적용
	CameraBoom->TargetArmLength = CameraArmLength;
	CameraBoom->SetRelativeRotation(FixedCameraRotation);

	// Enhanced Input 매핑 컨텍스트 등록 (IMC/IA 에셋은 에디터에서 직접 할당)
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void ACNF_HallCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ACNF_HallCharacter::Move);
		}

		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACNF_HallCharacter::StartJump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACNF_HallCharacter::StopJump);
		}

		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &ACNF_HallCharacter::Interact);
		}
	}

	if (!InteractAction)
	{
		// 기본 F키 다이렉트 바인딩 (IA 미할당 시에만 폴백으로 작동하도록 지원하여 2중 실행 방지)
		PlayerInputComponent->BindKey(DefaultInteractKey, IE_Pressed, this, &ACNF_HallCharacter::Interact);
	}
}

void ACNF_HallCharacter::Interact()
{
	TArray<AActor*> AllNPCs;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACNF_NPCBase::StaticClass(), AllNPCs);

	ACNF_NPCBase* ClosestNPC = nullptr;
	float MinDistSq = 400.0f * 400.0f; // 최대 상호작용 감지 반경: 400 유닛

	for (AActor* Actor : AllNPCs)
	{
		if (ACNF_NPCBase* NPC = Cast<ACNF_NPCBase>(Actor))
		{
			if (!NPC->IsPlayerInRange())
			{
				continue;
			}
			const float DistSq = FVector::DistSquared(GetActorLocation(), NPC->GetActorLocation());
			if (DistSq < MinDistSq)
			{
				MinDistSq = DistSq;
				ClosestNPC = NPC;
			}
		}
	}

	if (ClosestNPC)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			UE_LOG(LogCNF, Log, TEXT("[HallCharacter] NPC 상호작용 실행: %s"), *ClosestNPC->GetName());
			ClosestNPC->Interact(PC);
		}
	}
	else
	{
		UE_LOG(LogCNF, Verbose, TEXT("[HallCharacter] 상호작용 가능한 NPC가 근처에 없습니다."));
	}
}

void ACNF_HallCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();

	// 카메라가 항상 고정된 각도(2.5D)이므로, 카메라의 Yaw를 기준으로 이동 방향을 계산한다.
	// (WASD가 캐릭터의 현재 회전이 아니라 화면상의 앞/옆 방향과 일치하도록 함)
	//
	// 주의: 여기서 CameraBoom->GetComponentRotation()을 쓰면 안 된다. SpringArm의 bInheritYaw=false는
	// "카메라 소켓 위치"를 계산할 때만 참조되는 내부 값이고, GetComponentRotation() 자체는 일반
	// SceneComponent 규칙대로 부모(캐릭터)의 현재 Yaw + 상대 Yaw를 그대로 합산해 반환한다.
	// 즉 캐릭터가 회전할 때마다 이 값도 같이 바뀌어버려서, bOrientRotationToMovement로 인해
	// "이동 방향 계산 → 캐릭터 회전 → 이동 방향 재계산 → 또 회전"이 반복되는 피드백 루프가 생기고
	// 캐릭터가 제자리에서 계속 빙글빙글 도는 원인이 된다. 항상 고정인 FixedCameraRotation.Yaw(상수)를
	// 직접 사용해야 이 피드백 루프 없이 화면 기준 이동이 안정적으로 유지된다.
	const FRotator CameraYawRotation(0.f, FixedCameraRotation.Yaw, 0.f);
	const FVector ForwardDirection = FRotationMatrix(CameraYawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(CameraYawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, MovementVector.Y);
	AddMovementInput(RightDirection, MovementVector.X);
}

void ACNF_HallCharacter::StartJump(const FInputActionValue& Value)
{
	Jump();
}

void ACNF_HallCharacter::StopJump(const FInputActionValue& Value)
{
	StopJumping();
}
