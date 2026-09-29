// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_DungeonStatusBar.generated.h"

class UButton;
class UTextBlock;
class UCNF_OptionsMenu;
struct FOnAttributeChangeData;

/* 지도 보기 버튼 클릭 시 브로드캐스트. DungeonHUD가 구독해 NodeSelectUI를 보기 모드로 토글한다.
   (이 위젯 자신은 NodeSelectUI를 몰라도 되도록, 실제 토글은 DungeonHUD에 위임한다.) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMapButtonClicked);

/**
 * 던전 진행 중 상시 표시되는 상단 상태바 UI.
 * 기존 CNF_DungeonWidget에 있던 층수/골드/체력 표시와 설정/지도 버튼을 분리한 것.
 * - Btn_Map: 클릭 시 OnMapButtonClicked를 브로드캐스트한다. 실제 지도(WBP_NodeSelectUI) 토글은
 *   DungeonHUD가 이 델리게이트를 구독해 처리한다.
 * - Btn_Settings: 클릭 시 WBP_OptionsMenu 팝업을 직접 생성해 띄운다.
 * - FloorText/GoldText/HealthText: NativeTick에서 값이 실제로 바뀔 때만, 체력은 어트리뷰트 변경
 *   델리게이트로 즉시 갱신된다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_DungeonStatusBar : public UCNF_WidgetBase, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	UCNF_DungeonStatusBar(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

	UPROPERTY(BlueprintAssignable, Category = "Dungeon|StatusBar")
	FOnMapButtonClicked OnMapButtonClicked;

	// 골드/현재 층수 텍스트 갱신. 외부(휴식터 UI 등)에서도 호출할 수 있도록 public 공개.
	UFUNCTION(BlueprintCallable, Category = "Dungeon|StatusBar")
	void RefreshGoldAndFloorText();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// 지도(노드맵) 보기 버튼. 실제 지도를 띄우는 로직은 DungeonHUD가 담당(OnMapButtonClicked 구독).
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Map;

	// 설정(옵션) 메뉴를 여는 버튼.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Settings;

	// 전체 마스터 덱 팝업을 여는 버튼.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_MasterDeck;

	// NodeManager::StageIndex/FloorInStage 로 계산한 현재 층수를 표시할 텍스트.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FloorText;

	// GameInstance::PlayerGold 를 표시할 텍스트.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GoldText;

	// 플레이어 현재/최대 체력을 표시할 텍스트 (예: "HP 45 / 80").
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HealthText;

	// 마스터 덱 카드 장수를 표시할 배지 텍스트.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MasterDeckCountText;

	// 설정(옵션) 팝업 UI 클래스 (에디터에서 WBP_OptionsMenu 지정)
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dungeon|StatusBar")
	TSubclassOf<UCNF_OptionsMenu> OptionsMenuClass;

	// 마스터 덱 조회 팝업 UI 클래스 (에디터에서 WBP_CardListPopupUI 지정)
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dungeon|StatusBar")
	TSubclassOf<class UCNF_CardListPopupUI> CardListPopupClass;

	// 카드 데이터테이블 (DT_CardData)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dungeon|StatusBar")
	TObjectPtr<UDataTable> CardDataTable;

private:
	UFUNCTION()
	void OnMapButtonClickedInternal();

	UFUNCTION()
	void OnSettingsButtonClicked();

	UFUNCTION()
	void OnMasterDeckButtonClicked();

	// 플레이어 체력/최대체력 어트리뷰트 변경 시 호출되어 HealthText를 갱신
	void HandleHealthAttributeChanged(const FOnAttributeChangeData& Data);
	void HandleMaxHealthAttributeChanged(const FOnAttributeChangeData& Data);

	// HealthText에 "현재/최대" 체력을 세팅. Cbburrent/MaxHealth 중 하나만 바뀌어도 나머지는
	// 캐시값을 그대로 써서 항상 최신 조합을 표시한다.
	void SetHealthText();

	float CachedCurrentHealth = 0.f;
	float CachedMaxHealth = 0.f;

	// RefreshGoldAndFloorText 에서 값이 실제로 바뀐 경우에만 SetText 하기 위한 마지막 표시값 캐시.
	int32 LastDisplayedGold = -1;
	int32 LastDisplayedStageIndex = -1;
	int32 LastDisplayedFloorInStage = -1;
	int32 LastDisplayedMasterDeckCount = -1;

	// 0.25초 주기 UI 갱신 타이머 핸들 (NativeTick 제거 및 성능 최적화)
	FTimerHandle RefreshTimerHandle;

	// 어트리뷰트 변경 델리게이트 해제용 핸들
	FDelegateHandle HealthAttributeDelegateHandle;
	FDelegateHandle MaxHealthAttributeDelegateHandle;
};
