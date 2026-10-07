// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_LoadingScreenSubsystem.h"
#include "Data/CNF_LoadingScreenDataAsset.h"
#include "UI/CNF_LoadingScreenWidget.h"
#include "CodeNeonForge.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/AssetManager.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Core/CNF_GameInstance.h"
#include "Data/CNF_CardDataRow.h"

void UCNF_LoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UCNF_LoadingScreenSubsystem::HandlePostLoadMap);
	PrepareNextScreenAssets();
}

void UCNF_LoadingScreenSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	Super::Deinitialize();
}

void UCNF_LoadingScreenSubsystem::OpenLevelWithLoadingScreen(FName LevelName)
{
	if (bIsLoading)
	{
		return;
	}

	bIsLoading = true;
	bPackageLoaded = false;
	bReadyToOpen = false;
	DisplayedProgress = 0.0f;
	CompleteTime = 0.0;
	LoadStartTime = FPlatformTime::Seconds();
	PendingLevelName = LevelName;

	// PrepareNextScreenAssets로 미리 올려둔 상태면 즉시 반환되고, 아직이면 동기 로드로 폴백한다.
	const UCNF_LoadingScreenDataAsset* Data = GetLoadingScreenData();
	TSubclassOf<UCNF_LoadingScreenWidget> WidgetClass = Data->WidgetClass.IsNull()
		? UCNF_LoadingScreenWidget::StaticClass()
		: Data->WidgetClass.LoadSynchronous();
	if (!WidgetClass)
	{
		WidgetClass = UCNF_LoadingScreenWidget::StaticClass();
	}

	LoadingWidget = CreateWidget<UCNF_LoadingScreenWidget>(GetGameInstance(), WidgetClass);
	if (LoadingWidget)
	{
		LoadingWidget->ApplyData(Data, NextBackground.IsNull() ? nullptr : NextBackground.LoadSynchronous());
		LoadingWidget->AddToViewport(1000);
	}

	FString LongPackageName = LevelName.ToString();
	if (!FPackageName::IsValidLongPackageName(LongPackageName)
		&& !FPackageName::SearchForPackageOnDisk(LongPackageName + FPackageName::GetMapPackageExtension(), &LongPackageName))
	{
		UE_LOG(LogCNF, Warning, TEXT("[LoadingScreen] %s 맵 패키지 경로를 찾지 못함 - 사전 로드 없이 OpenLevel"), *LevelName.ToString());
		bPackageLoaded = true;
	}
	else
	{
		PendingPackageName = FName(*LongPackageName);
		LoadPackageAsync(LongPackageName, FLoadPackageAsyncDelegate::CreateUObject(this, &UCNF_LoadingScreenSubsystem::OnMapPackageLoaded));
	}

	bWarmupLoaded = false;
	const TArray<FSoftObjectPath> WarmupPaths = CollectWarmupAssetPaths(Data);
	WarmupHandle = WarmupPaths.IsEmpty() ? nullptr : UAssetManager::GetStreamableManager().RequestAsyncLoad(
		WarmupPaths, FStreamableDelegate::CreateWeakLambda(this, [this]() { bWarmupLoaded = true; }));
	if (!WarmupHandle.IsValid())
	{
		bWarmupLoaded = true;
	}

	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UCNF_LoadingScreenSubsystem::TickLoading));
}

const UCNF_LoadingScreenDataAsset* UCNF_LoadingScreenSubsystem::GetLoadingScreenData()
{
	if (!LoadingData)
	{
		TArray<FPrimaryAssetId> AssetIds;
		UAssetManager::Get().GetPrimaryAssetIdList(UCNF_LoadingScreenDataAsset::PrimaryAssetType, AssetIds);
		if (AssetIds.Num() > 1)
		{
			UE_LOG(LogCNF, Warning, TEXT("[LoadingScreen] LoadingScreen 타입 DataAsset이 %d개 - %s 사용"), AssetIds.Num(), *AssetIds[0].ToString());
		}
		if (!AssetIds.IsEmpty())
		{
			LoadingData = Cast<UCNF_LoadingScreenDataAsset>(UAssetManager::Get().GetPrimaryAssetPath(AssetIds[0]).TryLoad());
		}
		if (!LoadingData)
		{
			UE_LOG(LogCNF, Warning, TEXT("[LoadingScreen] LoadingScreen 타입 DataAsset을 찾지 못함 - 기본값(배경 없음) 사용"));
			LoadingData = GetMutableDefault<UCNF_LoadingScreenDataAsset>();
		}
	}
	return LoadingData;
}

void UCNF_LoadingScreenSubsystem::PrepareNextScreenAssets()
{
	const UCNF_LoadingScreenDataAsset* Data = GetLoadingScreenData();

	TArray<TSoftObjectPtr<UTexture2D>> Candidates = Data->BackgroundImages;
	Candidates.RemoveAll([](const TSoftObjectPtr<UTexture2D>& Ptr) { return Ptr.IsNull(); });
	NextBackground = Candidates.IsEmpty() ? nullptr : Candidates[FMath::RandRange(0, Candidates.Num() - 1)];

	TArray<FSoftObjectPath> Paths;
	if (!NextBackground.IsNull())
	{
		Paths.Add(NextBackground.ToSoftObjectPath());
	}
	if (!Data->WidgetClass.IsNull())
	{
		Paths.Add(Data->WidgetClass.ToSoftObjectPath());
	}

	ScreenAssetsHandle = Paths.IsEmpty() ? nullptr : UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
}

TArray<FSoftObjectPath> UCNF_LoadingScreenSubsystem::CollectWarmupAssetPaths(const UCNF_LoadingScreenDataAsset* Data) const
{
	TArray<FSoftObjectPath> Paths;
	for (const TSoftClassPtr<UObject>& Class : Data->WarmupClasses)
	{
		if (!Class.IsNull())
		{
			Paths.AddUnique(Class.ToSoftObjectPath());
		}
	}
	for (const TSoftObjectPtr<UObject>& Asset : Data->WarmupAssets)
	{
		if (!Asset.IsNull())
		{
			Paths.AddUnique(Asset.ToSoftObjectPath());
		}
	}

	const UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance());
	const UDataTable* CardTable = GI ? GI->GetCardDataTable() : nullptr;
	if (!CardTable)
	{
		return Paths;
	}

	for (const FName& CardID : TSet<FName>(GI->MasterDeckCardIDs))
	{
		FName BaseCardID;
		bool bIsUpgraded = false;
		FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded);

		if (const FCNF_CardDataRow* Row = CardTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("LoadingWarmup"), false))
		{
			for (const FSoftObjectPath& Path : { Row->CardVFX.ToSoftObjectPath(), Row->CardSFX.ToSoftObjectPath(),
				Row->CastAnimation.ToSoftObjectPath(), Row->CardIcon.ToSoftObjectPath() })
			{
				if (!Path.IsNull())
				{
					Paths.AddUnique(Path);
				}
			}
		}
	}

	return Paths;
}

void UCNF_LoadingScreenSubsystem::OnMapPackageLoaded(const FName& PackageName, UPackage* LoadedPackage, EAsyncLoadingResult::Type Result)
{
	if (Result == EAsyncLoadingResult::Succeeded && LoadedPackage)
	{
		PreloadedWorld = UWorld::FindWorldInPackage(LoadedPackage);
	}
	bPackageLoaded = true;
}

bool UCNF_LoadingScreenSubsystem::TickLoading(float DeltaTime)
{
	const double Now = FPlatformTime::Seconds();

	// 로딩바가 100%로 그려진 프레임을 한 번 보여준 뒤에 게임 스레드를 막는 OpenLevel을 호출한다.
	if (bReadyToOpen)
	{
		TickHandle.Reset();
		if (UWorld* World = GetGameInstance()->GetWorld())
		{
			UGameplayStatics::OpenLevel(World, PendingLevelName);
		}
		return false;
	}

	const float Elapsed = static_cast<float>(Now - LoadStartTime);
	const bool bAllLoaded = bPackageLoaded && bWarmupLoaded;

	float Target = 1.0f;
	if (!bAllLoaded)
	{
		// 비동기 로더가 퍼센트를 지원하지 않으면(-1) 경과 시간 기반으로 서서히 채운다.
		float MapProgress = 1.0f;
		if (!bPackageLoaded)
		{
			const float Percent = GetAsyncLoadPercentage(PendingPackageName);
			MapProgress = Percent >= 0.0f ? Percent / 100.0f : 1.0f - FMath::Exp(-Elapsed / 1.5f);
		}
		const float WarmupProgress = bWarmupLoaded ? 1.0f : (WarmupHandle.IsValid() ? WarmupHandle->GetProgress() : 0.0f);
		Target = 0.95f * (MapProgress * 0.7f + WarmupProgress * 0.3f);
	}

	DisplayedProgress = FMath::Max(DisplayedProgress, FMath::FInterpTo(DisplayedProgress, Target, DeltaTime, 8.0f));
	if (bAllLoaded && DisplayedProgress > 0.98f)
	{
		DisplayedProgress = 1.0f;
	}
	if (DisplayedProgress >= 1.0f && CompleteTime <= 0.0)
	{
		CompleteTime = Now;
	}

	if (LoadingWidget)
	{
		LoadingWidget->SetProgress(DisplayedProgress);
	}

	const UCNF_LoadingScreenDataAsset* Data = GetLoadingScreenData();
	if (DisplayedProgress >= 1.0f
		&& Elapsed >= Data->MinDisplayTime
		&& Now - CompleteTime >= Data->CompleteHoldTime)
	{
		bReadyToOpen = true;
	}

	return true;
}

void UCNF_LoadingScreenSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
	// 전역 델리게이트라 다른 GameInstance(멀티 클라이언트 PIE 등)의 맵 로드에도 불린다.
	if (!bIsLoading || !LoadedWorld || LoadedWorld->GetGameInstance() != GetGameInstance())
	{
		return;
	}

	PreloadedWorld = nullptr;
	LoadingWidget = nullptr;
	bIsLoading = false;
	PrepareNextScreenAssets();
}
