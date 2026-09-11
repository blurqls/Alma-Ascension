// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/CNF_TowerThemeData.h"
#include "CNF_StageBackground.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTexture2D;

/* 테마 하나의 레이어 하나에 뭘 적용할지 지정. 아래 둘 중 하나를 채우면 된다(동시에 채우면
   Material이 우선):
   - Material을 지정하면: 그 레이어 플레인의 머티리얼 자체를 통째로 이걸로 교체한다. 완전히 다른
     셰이더/이펙트(예: 흐르는 라바, 반짝이는 별 등 텍스처 파라미터 하나로는 표현 안 되는 연출)를
     테마마다 다르게 쓰고 싶을 때 사용.
   - Texture만 지정하면: 레이어 플레인에 원래(BP에서) 물려있던 기본 머티리얼은 그대로 두고, 거기서
     만든 동적 인스턴스의 텍스처 파라미터(LayerTextureParamName)만 이 텍스처로 바꿔 적용한다 -
     테마마다 같은 셰이더에 그림만 다르게 넣고 싶을 때 사용.
   - 둘 다 비워두면 그 레이어는 이 테마에서 아예 숨겨진다. */
USTRUCT(BlueprintType)
struct FCNF_StageBackgroundLayerContent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Background")
	TObjectPtr<UMaterialInterface> Material;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Background")
	TObjectPtr<UTexture2D> Texture;

	bool IsEmpty() const { return !Material && !Texture; }
};

/* 테마 하나가 쓸 레이어별(원경~근경) 배경 세트. Layer0이 LayerPlanes[0]에, Layer1이
   LayerPlanes[1]에 대응하는 식으로 1:1로 매칭된다. 특정 레이어의 내용이 비어있으면(Material/
   Texture 둘 다 None) 그 레이어는 이 테마에서 완전히 숨겨진다.
   레이어 4개를 TArray 하나로 담지 않고 Layer0~3로 고정 필드를 쓰는 이유: TMap의 값(Value)으로
   쓰이는 구조체 안에 TArray가 들어있으면 언리얼 Details 패널에서 그 배열의 추가(+) 버튼이
   비활성화되는 알려진 제약이 있어서(맵→구조체→배열 3중 중첩), 배열 대신 고정 필드 4개로
   우회한다. */
USTRUCT(BlueprintType)
struct FCNF_StageBackgroundLayerSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Background")
	FCNF_StageBackgroundLayerContent Layer0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Background")
	FCNF_StageBackgroundLayerContent Layer1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Background")
	FCNF_StageBackgroundLayerContent Layer2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Background")
	FCNF_StageBackgroundLayerContent Layer3;

	// LayerIndex(0~3)에 대응하는 항목을 반환한다(그 외 인덱스는 nullptr). LayerPlanes.Num()이
	// 4가 아니게 바뀌면 이 함수와 위 필드 4개도 함께 늘리거나 줄여야 한다.
	const FCNF_StageBackgroundLayerContent* GetLayer(int32 LayerIndex) const
	{
		switch (LayerIndex)
		{
		case 0: return &Layer0;
		case 1: return &Layer1;
		case 2: return &Layer2;
		case 3: return &Layer3;
		default: return nullptr;
		}
	}
};

/**
 * 스테이지(층 테마)가 바뀔 때마다 배경을 갈아끼우는, 레벨에 "딱 하나만" 배치하는 액터.
 * 레이어(원경/중경/근경/전경 등)마다 Plane 스태틱메시 컴포넌트를 하나씩 들고 있다. 테마별로
 * 레이어마다 "머티리얼 통째로 교체" 또는 "기본 머티리얼의 텍스처 파라미터만 교체" 중 하나를
 * 골라 적용한다(FCNF_StageBackgroundLayerContent 참고) - 레벨의 Plane 배치/스케일은 그대로 두고
 * 겉모습만 스테이지 전환 시 바뀐다.
 * ACNF_GameMode가 ApplyTheme()을 호출해주므로, 이 액터 자체는 스테이지 전환을 직접 감지하지
 * 않는다 (전투 카메라/몬스터 스폰 포인트와 마찬가지로 GameMode가 태그로 찾아 제어하는 패턴).
 */
UCLASS()
class CODENEONFORGE_API ACNF_StageBackground : public AActor
{
	GENERATED_BODY()

public:
	ACNF_StageBackground();

	// 지정한 테마용 레이어 세트를 적용한다. 이미 같은 테마가 적용돼 있으면 아무 일도 하지 않는다
	// (같은 스테이지 안에서 매 전투마다 다시 호출돼도 낭비하지 않도록).
	UFUNCTION(BlueprintCallable, Category = "Background")
	void ApplyTheme(ECNF_TowerTheme NewTheme);

protected:
	virtual void BeginPlay() override;

	// 배경을 구성하는 레이어 플레인들. 배열 순서(인덱스)가 곧 레이어 번호이며, ThemeBackgrounds의
	// Layers 배열과 인덱스로 1:1 매칭된다. 기본 4개(원경/중경/근경/전경 정도로 생각하면 됨)로
	// 생성해두며, 각자의 상대 위치/스케일/기본 머티리얼은 이 액터를 상속한 BP에서 자유롭게 조정한다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Background")
	TArray<TObjectPtr<UStaticMeshComponent>> LayerPlanes;

	// "텍스처만 지정"하는 레이어에서, 기본 머티리얼의 어떤 파라미터 이름에 텍스처를 넣을지.
	// 그 기본 머티리얼(인스턴스)이 이 이름의 Texture Parameter를 갖고 있어야 한다.
	UPROPERTY(EditDefaultsOnly, Category = "Background")
	FName LayerTextureParamName = TEXT("Texture");

	// 테마(ECNF_TowerTheme)별로 레이어에 적용할 내용. 11개 테마 전부 채우지 않아도 되며, 못 찾은
	// 테마는 경고 로그만 남기고 이전 배경을 그대로 유지한다.
	UPROPERTY(EditAnywhere, Category = "Background")
	TMap<ECNF_TowerTheme, FCNF_StageBackgroundLayerSet> ThemeBackgrounds;

private:
	// 각 레이어 플레인에 BP에서 원래(디자인 타임에) 물려둔 "기본" 머티리얼. BeginPlay에서 한 번만
	// 캐싱해두고, "텍스처만 지정"하는 테마를 적용할 때 항상 이 기본 머티리얼로부터 새 동적
	// 인스턴스를 만드는 기준으로 쓴다 - 이전에 다른 테마가 머티리얼을 통째로 교체해놨어도 영향
	//받지 않고 항상 이 기본 머티리얼 기준으로 텍스처 파라미터를 세팅하기 위함.
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> DefaultLayerMaterials;

	// "텍스처만 지정" 방식으로 마지막에 만들어 적용해둔 동적 머티리얼 인스턴스(레이어별). 머티리얼
	// 자체를 통째로 교체한 레이어는 nullptr로 비워둔다(더 이상 우리가 만든 인스턴스가 아니므로).
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> LayerMIDs;

	// 마지막으로 적용한 테마. 같은 테마를 다시 적용하려는 중복 호출을 걸러내는 데 쓴다.
	ECNF_TowerTheme CurrentTheme = ECNF_TowerTheme::Library;
	bool bThemeApplied = false;
};
