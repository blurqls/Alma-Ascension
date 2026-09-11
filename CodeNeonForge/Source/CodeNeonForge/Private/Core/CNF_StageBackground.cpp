// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_StageBackground.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

namespace
{
	// 배경 레이어 개수. 늘리고 싶으면 이 값만 바꾸면 생성자 루프가 알아서 그만큼 만든다.
	constexpr int32 NumBackgroundLayers = 4;
}

ACNF_StageBackground::ACNF_StageBackground()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	// 엔진 기본 제공 Plane 메시를 기본값으로 물려둔다 - 디자이너가 각 레이어 컴포넌트에서
	// 위치/스케일/머티리얼만 원하는 대로 바꾸면 되고, 메시 자체를 새로 지정할 필요는 없다.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMeshFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));

	for (int32 LayerIndex = 0; LayerIndex < NumBackgroundLayers; ++LayerIndex)
	{
		const FName ComponentName = *FString::Printf(TEXT("LayerPlane%d"), LayerIndex);
		UStaticMeshComponent* LayerPlane = CreateDefaultSubobject<UStaticMeshComponent>(ComponentName);
		LayerPlane->SetupAttachment(SceneRoot);

		if (PlaneMeshFinder.Succeeded())
		{
			LayerPlane->SetStaticMesh(PlaneMeshFinder.Object);
		}

		// 레이어마다 깊이 방향(Y)으로 조금씩 떨어뜨려 기본 배치해둔다 - 실제 값은 각 프로젝트의
		// 배경 스케일에 맞춰 이 액터를 상속한 BP에서 자유롭게 조정할 것(참고용 기본값일 뿐).
		LayerPlane->SetRelativeLocation(FVector(0.f, LayerIndex * 500.f, 0.f));
		LayerPlane->SetRelativeScale3D(FVector(50.f, 50.f, 1.f));

		// 배경 판은 부딪힐 일이 없으니 충돌 계산 자체를 꺼서 비용을 아낀다.
		LayerPlane->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		LayerPlanes.Add(LayerPlane);
	}
}

void ACNF_StageBackground::BeginPlay()
{
	Super::BeginPlay();

	// 각 레이어 플레인에 BP에서 원래 물려둔 "기본" 머티리얼을 캐싱해둔다. "텍스처만 지정"하는
	// 테마를 적용할 때 항상 이 기본 머티리얼을 기준으로 동적 인스턴스를 새로 만들어서, 이전에
	// 다른 테마가 머티리얼을 통째로 교체해놨어도 텍스처 적용 결과가 흔들리지 않게 한다.
	DefaultLayerMaterials.SetNum(LayerPlanes.Num());
	LayerMIDs.SetNum(LayerPlanes.Num());
	for (int32 LayerIndex = 0; LayerIndex < LayerPlanes.Num(); ++LayerIndex)
	{
		if (UStaticMeshComponent* LayerPlane = LayerPlanes[LayerIndex])
		{
			DefaultLayerMaterials[LayerIndex] = LayerPlane->GetMaterial(0);
			if (!DefaultLayerMaterials[LayerIndex])
			{
				UE_LOG(LogCNF, Warning, TEXT("[StageBackground] BeginPlay: 레이어 %d에 기본 머티리얼이 할당돼 있지 않음 - 이 레이어는 'Texture만 지정'하는 테마에서 동작하지 않음(Material을 통째로 지정하는 테마는 영향 없음)"), LayerIndex);
			}
		}
	}
}

void ACNF_StageBackground::ApplyTheme(ECNF_TowerTheme NewTheme)
{
	if (bThemeApplied && CurrentTheme == NewTheme)
	{
		// 이미 이 테마가 적용된 상태 - 같은 스테이지 안에서 매 전투마다 다시 호출돼도 그냥 무시.
		return;
	}

	const FCNF_StageBackgroundLayerSet* LayerSet = ThemeBackgrounds.Find(NewTheme);
	if (!LayerSet)
	{
		UE_LOG(LogCNF, Warning, TEXT("[StageBackground] ApplyTheme: 테마 %d에 대한 배경 세트가 지정되지 않음 - 이전 배경 유지"), (int32)NewTheme);
		return;
	}

	// 레이어 전부를 순회한다(Layers 배열 길이와 무관하게). 레이어마다 내용에 따라 세 가지 중
	// 하나로 처리한다: (1) Material 지정 → 머티리얼 통째로 교체, (2) Texture만 지정 → 기본
	// 머티리얼의 텍스처 파라미터만 교체, (3) 둘 다 비어있음(또는 배열이 짧아 인덱스 자체가 없음)
	// → 이 테마는 이 레이어를 안 쓴다는 뜻이므로 완전히 숨김. 이전 테마에서 숨겨졌던 레이어가
	// 이번 테마엔 내용이 있으면 다시 보이게 해준다.
	int32 MaterialSwapCount = 0;
	int32 TextureAppliedCount = 0;
	int32 HiddenCount = 0;

	for (int32 LayerIndex = 0; LayerIndex < LayerPlanes.Num(); ++LayerIndex)
	{
		UStaticMeshComponent* Plane = LayerPlanes[LayerIndex];
		const FCNF_StageBackgroundLayerContent* Content = LayerSet->GetLayer(LayerIndex);

		if (!Content || Content->IsEmpty())
		{
			if (Plane)
			{
				Plane->SetVisibility(false);
			}
			++HiddenCount;
			continue;
		}

		if (Plane)
		{
			// 이전 테마에서 숨겨져 있었을 수 있으니 다시 보이게 한다.
			Plane->SetVisibility(true);
		}

		if (Content->Material)
		{
			// 머티리얼 자체를 통째로 교체 - 더 이상 우리가 만든 동적 인스턴스가 아니므로 캐시를 비워둔다.
			if (Plane)
			{
				Plane->SetMaterial(0, Content->Material);
			}
			if (LayerMIDs.IsValidIndex(LayerIndex))
			{
				LayerMIDs[LayerIndex] = nullptr;
			}
			++MaterialSwapCount;
			continue;
		}

		// Texture만 지정된 경우: 항상 "기본 머티리얼"로부터 새 동적 인스턴스를 만들어 텍스처
		// 파라미터만 세팅한다. CreateAndSetMaterialInstanceDynamic 대신 굳이 새로 만드는 이유는,
		// 직전에 이 레이어가 다른 테마에 의해 통째로 다른 머티리얼로 교체돼 있었을 수도 있어서
		// "현재 슬롯의 머티리얼"이 아니라 "원래 기본 머티리얼"을 기준으로 삼아야 하기 때문이다.
		UMaterialInterface* BaseMaterial = DefaultLayerMaterials.IsValidIndex(LayerIndex) ? DefaultLayerMaterials[LayerIndex] : nullptr;
		if (!BaseMaterial)
		{
			UE_LOG(LogCNF, Warning, TEXT("[StageBackground] ApplyTheme: 레이어 %d는 기본 머티리얼이 없어 텍스처를 적용 못 함 - BP에서 Element 0에 머티리얼을 할당해주세요"), LayerIndex);
			continue;
		}

		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (Plane)
		{
			Plane->SetMaterial(0, MID);
		}
		MID->SetTextureParameterValue(LayerTextureParamName, Content->Texture);

		if (LayerMIDs.IsValidIndex(LayerIndex))
		{
			LayerMIDs[LayerIndex] = MID;
		}
		++TextureAppliedCount;
	}

	CurrentTheme = NewTheme;
	bThemeApplied = true;

	UE_LOG(LogCNF, Log, TEXT("[StageBackground] ApplyTheme: 테마 %d 배경으로 전환 (레이어 %d개 중 머티리얼 교체 %d개, 텍스처 적용 %d개, 숨김 %d개)"),
		(int32)NewTheme, LayerPlanes.Num(), MaterialSwapCount, TextureAppliedCount, HiddenCount);
}
