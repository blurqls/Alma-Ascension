// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_UISFXSubsystem.h"
#include "Subsystem/CNF_SettingsSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"
#include "CNFLogCategories.h"

namespace
{
	// 🛡️ 호버 사운드 전용 AudioComponent 약포인터 추적 (이전 호버음이 재생 중이면 새 호버음 차단)
	TWeakObjectPtr<UAudioComponent> ActiveHoverAudioComp = nullptr;
	double LastHoverPlayTime = 0.0;

	// 버튼 호버링 및 빠른 반복 선택에 사용되는 SFX 타입 판별
	bool IsHoverSFXType(ECNF_UISFXType InType)
	{
		return InType == ECNF_UISFXType::MapNodeSelect ||
		       InType == ECNF_UISFXType::RewardCardSelect;
	}
}

void UCNF_UISFXSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	CachedUISFXData = Cast<UCNF_UISFXDataAsset>(StaticLoadObject(UCNF_UISFXDataAsset::StaticClass(), nullptr, TEXT("/Game/Data/SFX/DA_UISFX.DA_UISFX")));
	if (!CachedUISFXData)
	{
		UE_LOG(LogCNFAudio, Error, TEXT("[UISFXSubsystem] Initialize: DA_UISFX 애셋을 찾을 수 없음"));
		return;
	}

	// 재생 시점에 동기 로드 히치가 생기지 않도록 시작 시점에 전부 미리 로드해둔다.
	for (const TPair<ECNF_UISFXType, TSoftObjectPtr<USoundBase>>& Pair : CachedUISFXData->Sounds)
	{
		Pair.Value.LoadSynchronous();
	}
}

void UCNF_UISFXSubsystem::PlayUISFX(ECNF_UISFXType Type)
{
	UWorld* World = GetWorld();
	if (!World || !CachedUISFXData)
	{
		return;
	}

	const TSoftObjectPtr<USoundBase>* SoundPtr = CachedUISFXData ? CachedUISFXData->Sounds.Find(Type) : nullptr;
	USoundBase* SFX = SoundPtr ? SoundPtr->LoadSynchronous() : nullptr;
	if (!SFX)
	{
		if (Type == ECNF_UISFXType::ModalClose)
		{
			static USoundBase* FallbackCloseSFX = Cast<USoundBase>(
				StaticLoadObject(USoundBase::StaticClass(), nullptr, TEXT("/Game/Data/SFX/System/SFX_popclose_modal_bad.SFX_popclose_modal_bad")));
			SFX = FallbackCloseSFX;
		}
	}
	if (!SFX)
	{
		return;
	}

	float Volume = 1.0f;
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UCNF_SettingsSubsystem* Settings = GI->GetSubsystem<UCNF_SettingsSubsystem>())
		{
			Volume = Settings->GetEffectiveSFXVolume();
		}
	}

	// 🛡️ 호버 사운드 중복 재생 방어: 다른 호버 사운드가 아직 재생 중이거나 초고속 스윕 중이면 스킵
	const double CurrentTime = FPlatformTime::Seconds();
	if (IsHoverSFXType(Type))
	{
		if (ActiveHoverAudioComp.IsValid() && ActiveHoverAudioComp->IsPlaying())
		{
			// 이전 호버 사운드가 아직 재생 중이므로 새 호버 사운드는 재생하지 않음
			return;
		}

		// 초고속 스윕(마우스 급이동) 시 오디오 스레드 상태 갱신 지연 대비 안전 쿨다운 (0.08초)
		if (CurrentTime - LastHoverPlayTime < 0.08)
		{
			return;
		}
		LastHoverPlayTime = CurrentTime;
	}

	UAudioComponent* SpawnedAudio = UGameplayStatics::SpawnSound2D(World, SFX, Volume);
	if (IsHoverSFXType(Type) && SpawnedAudio)
	{
		ActiveHoverAudioComp = SpawnedAudio;
	}
}

void UCNF_UISFXSubsystem::Play(const UObject* WorldContextObject, ECNF_UISFXType Type)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	if (UCNF_UISFXSubsystem* SFXSub = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UCNF_UISFXSubsystem>() : nullptr)
	{
		SFXSub->PlayUISFX(Type);
	}
}
