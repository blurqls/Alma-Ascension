// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CNF_UISFXDataAsset.generated.h"

class USoundBase;

// UI/조작 SFX 종류. CNF_UISFXSubsystem::PlayUISFX 호출 키로 사용.
UENUM(BlueprintType)
enum class ECNF_UISFXType : uint8
{
	CardDragStart,
	CardDropSuccess,
	CardDropFail,
	TurnEndButton,
	ModalOpen,
	ModalClose,
	RewardCardSelect,
	MapNodeSelect,
	GoldChanged,
	CampfireRest,
	RelicAcquire,
	PotionUse,
	StageClearFanfare,
	DefeatScreen,
};

/**
 * UI/조작 SFX 애셋을 한 곳에서 지정하는 데이터 애셋.
 * CNF_SettingsSubsystem이 고정 경로(/Game/Data/SFX/DA_UISFX)로 로드해 사용한다.
 */
UCLASS(BlueprintType)
class CODENEONFORGE_API UCNF_UISFXDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "SFX")
	TMap<ECNF_UISFXType, TSoftObjectPtr<USoundBase>> Sounds;
};
