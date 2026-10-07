// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CNF_LoadingScreenDataAsset.generated.h"

class UTexture2D;
class UCNF_LoadingScreenWidget;

/* 레벨 전환 로딩 화면 설정. AssetManager가 /Game/Data 아래의 "LoadingScreen" 타입 애셋을 찾아 사용한다 (DefaultGame.ini PrimaryAssetTypesToScan). */
UCLASS(BlueprintType)
class CODENEONFORGE_API UCNF_LoadingScreenDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType PrimaryAssetType;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	/* 로딩 배경 이미지. 여러 장이면 매번 랜덤으로 하나를 고른다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading Screen")
	TArray<TSoftObjectPtr<UTexture2D>> BackgroundImages;

	/* 로딩이 빨리 끝나도 최소 이 시간(초)만큼은 로딩 화면을 보여준다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading Screen", meta = (ClampMin = "0.0"))
	float MinDisplayTime = 1.0f;

	/* 로딩바가 100%에 도달한 뒤 레벨로 넘어가기 전까지 머무는 시간(초). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading Screen", meta = (ClampMin = "0.0"))
	float CompleteHoldTime = 0.3f;

	/* 기본 레이아웃(WidgetClass 비움)일 때만 적용. WBP를 쓰면 WBP의 ProgressBar 스타일이 그대로 쓰인다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading Screen")
	FLinearColor BarFillColor = FLinearColor(0.0f, 0.9f, 1.0f, 1.0f);

	/* 레이아웃을 WBP로 직접 꾸미고 싶을 때 지정 (UCNF_LoadingScreenWidget 상속, BackgroundImage/LoadingBar 이름으로 바인딩). 비우면 기본 레이아웃. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading Screen")
	TSoftClassPtr<UCNF_LoadingScreenWidget> WidgetClass;

	/* 로딩 화면 동안 함께 미리 메모리에 올려둘 클래스 (다음 레벨에서 동기 로드되는 위젯 BP 등). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading Screen|Warmup")
	TArray<TSoftClassPtr<UObject>> WarmupClasses;

	/* 로딩 화면 동안 함께 미리 메모리에 올려둘 애셋 (텍스처, 사운드, 이펙트 등). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading Screen|Warmup")
	TArray<TSoftObjectPtr<UObject>> WarmupAssets;
};
