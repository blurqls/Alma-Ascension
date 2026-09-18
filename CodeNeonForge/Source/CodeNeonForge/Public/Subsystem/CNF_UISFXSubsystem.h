// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/CNF_UISFXDataAsset.h"
#include "CNF_UISFXSubsystem.generated.h"

/**
 * UI/조작 SFX 재생 전담 서브시스템. DA_UISFX 애셋에서 사운드를 찾아 재생하며,
 * 실제 볼륨 값은 CNF_SettingsSubsystem(설정 담당)에게 위임받아 사용한다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_UISFXSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayUISFX(ECNF_UISFXType Type);

	/* 위젯 등에서 서브시스템을 직접 찾을 필요 없이 한 줄로 UI SFX를 재생하기 위한 헬퍼. */
	UFUNCTION(BlueprintCallable, Category = "Audio", meta = (WorldContext = "WorldContextObject"))
	static void Play(const UObject* WorldContextObject, ECNF_UISFXType Type);

private:
	UPROPERTY()
	TObjectPtr<UCNF_UISFXDataAsset> CachedUISFXData = nullptr;
};
