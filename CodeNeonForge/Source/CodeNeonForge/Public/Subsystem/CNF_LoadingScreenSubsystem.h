// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "UObject/UObjectGlobals.h"
#include "Engine/StreamableManager.h"
#include "CNF_LoadingScreenSubsystem.generated.h"

class UCNF_LoadingScreenWidget;
class UCNF_LoadingScreenDataAsset;
class UTexture2D;

/* 로딩 화면을 띄운 채 맵 패키지를 비동기로 미리 불러온 뒤 OpenLevel 한다.
   OpenLevel 자체는 게임 스레드를 막기 때문에, 무거운 디스크 로딩을 그 전에 끝내서 로딩바가 실제로 움직이게 한다. */
UCLASS()
class CODENEONFORGE_API UCNF_LoadingScreenSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "CNF|Loading")
	void OpenLevelWithLoadingScreen(FName LevelName);

private:
	/* AssetManager에 등록된 "LoadingScreen" 타입 DataAsset을 찾는다. 없으면 클래스 기본값(배경 없음)을 쓴다. */
	const UCNF_LoadingScreenDataAsset* GetLoadingScreenData();

	/* 다음 로딩 화면에 쓸 위젯 클래스와 배경(랜덤 1장)을 미리 비동기로 올려 둔다. 클릭 순간의 동기 로드 끊김 방지. */
	void PrepareNextScreenAssets();

	/* 다음 레벨 BeginPlay에서 동기 로드되는 에셋(덱 카드 VFX/SFX/몽타주/아이콘, 던전 UI). 미리 메모리에 올려 맵 진입 직후 끊김을 없앤다. */
	TArray<FSoftObjectPath> CollectWarmupAssetPaths(const UCNF_LoadingScreenDataAsset* Data) const;

	void OnMapPackageLoaded(const FName& PackageName, UPackage* LoadedPackage, EAsyncLoadingResult::Type Result);
	bool TickLoading(float DeltaTime);
	void HandlePostLoadMap(UWorld* LoadedWorld);

	UPROPERTY()
	TObjectPtr<UCNF_LoadingScreenDataAsset> LoadingData;

	UPROPERTY()
	TObjectPtr<UCNF_LoadingScreenWidget> LoadingWidget;

	/* OpenLevel 전 GC로 해제되지 않도록 월드를 붙잡아 둔다 (패키지만 잡으면 안의 UWorld가 수거될 수 있음). 새 맵 로드 후 해제. */
	UPROPERTY()
	TObjectPtr<UWorld> PreloadedWorld;

	TSoftObjectPtr<UTexture2D> NextBackground;
	TSharedPtr<FStreamableHandle> ScreenAssetsHandle;

	/* 런 동안 유지 (덱 컴포넌트가 재초기화할 때마다 다시 디스크에서 읽지 않도록). 다음 로딩 시작 시 교체. */
	TSharedPtr<FStreamableHandle> WarmupHandle;

	FName PendingLevelName;
	FName PendingPackageName;
	FTSTicker::FDelegateHandle TickHandle;
	double LoadStartTime = 0.0;
	double CompleteTime = 0.0;
	float DisplayedProgress = 0.0f;
	bool bIsLoading = false;
	bool bPackageLoaded = false;
	bool bWarmupLoaded = false;
	bool bReadyToOpen = false;
};
