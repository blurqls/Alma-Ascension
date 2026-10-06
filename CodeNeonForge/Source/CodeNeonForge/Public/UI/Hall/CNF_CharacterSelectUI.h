// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_CharacterSelectUI.generated.h"

class UTextBlock;
class UButton;
class UImage;
class UPanelWidget;
class UTexture2D;
class UCNF_GameInstance;
class UCNF_CharacterSelectButton;
class UCNF_CharacterSelectNavBar;
class FViewport;

/**
 * [오르마 탑] 슬레이 더 스파이어 스타일 정통 캐릭터 선택 UI C++ 베이스 클래스 (WBP_CharacterSelectUI)
 */
UCLASS()
class CODENEONFORGE_API UCNF_CharacterSelectUI : public UCNF_PopupBaseUI, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	UCNF_CharacterSelectUI(const FObjectInitializer& ObjectInitializer);

	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// 던전 UI(CNF_DungeonWidget)와 동일한 레터박스 방식: 화면이 이 비율보다 넓어져도 이 위젯은
	// 가로로 그 이상 늘어나지 않고(세로는 그대로) 중앙 정렬된 채 고정되어, 바깥으로 위젯이
	// 튀어나가거나 지나치게 넓게 늘어지는 것을 막는다.
	UPROPERTY(EditDefaultsOnly, Category = "UI|Safe Area")
	float MaxAspectRatio = 21.f / 9.f;

	/* 현재 뷰포트 크기를 기준으로 이 위젯이 뷰포트 안에서 실제로 차지할 영역(중앙 정렬, 최대
	   21:9)을 계산해 적용한다. NativeConstruct와 뷰포트 크기가 바뀔 때(창 크기 변경/전체화면
	   전환/해상도 변경)마다 호출된다. */
	void ApplyLetterboxSafeArea();

	void HandleViewportResized(FViewport* Viewport, uint32 Unused);

	/* 📊 캐릭터 마스터 데이터 테이블 (DT_CharacterData 연동) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data")
	TObjectPtr<UDataTable> CharacterDataTable;

	/* 🗺️ 출전 클릭 시 전환할 던전 레벨 이름 (기본값: "Dungeon") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	FName DungeonLevelName = FName("Dungeon");

	/* 🗺️ 뒤로가기 클릭 시 전환할 로비 레벨 이름 (기본값: "Lobby") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	FName LobbyLevelName = FName("Lobby");

	// ─── UI BindWidget 매핑 ───────────────────────────────────────────────────

	/* 우측 메인 배경 이미지 (DT_CharacterData::BackgroundTexture) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_CharacterArtwork;

	/* 캐릭터 Live2D(동영상) 텍스처를 표시할 이미지 (DT_CharacterData::CharacterLive2D) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_CharacterLive2D;

	/* 캐릭터 선택이 바뀔 때 Image_CharacterArtwork/Image_CharacterLive2D가 즉시 바뀌지 않고
	   먼저 페이드아웃 → 텍스처 교체 → 페이드인 순으로 부드럽게 전환되는 속도. 클수록 더 빠르게
	   전환된다. 블루프린트 디테일 패널에서 조정 가능. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CharacterSelect|Transition", meta = (ClampMin = "0.1"))
	float ImageTransitionSpeed = 6.f;

	/* 캐릭터 한글 이름 (예: "아이언클래드", "요원 A") */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_CharacterName;

	/* 캐릭터 플레이스타일 및 스토리 설명 텍스트 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_CharacterDescription;

	/* 시작 체력 (예: "80 / 80") */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_MaxHP;

	/* 시작 골드 (예: "99") */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_StartingGold;

	/* 시작 고유 유물 이름 (예: "불타는 혈액") */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_StartingRelicName;

	/* 시작 고유 유물 설명 (예: "매 전투 종료 시, 체력을 6 회복합니다.") */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_StartingRelicDescription;

	/* 시작 유물 아이콘 이미지 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_StartingRelicIcon;

	// ─── 하단 캐릭터 썸네일 초상화 버튼들 (DT_CharacterData 행마다 동적 생성) ──────────────

	/* 캐릭터 선택 썸네일 버튼(WBP_CharacterSelectButton) 위젯 클래스 */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect")
	TSubclassOf<UCNF_CharacterSelectButton> CharacterSelectButtonClass;

	/* 캐릭터 선택 썸네일 버튼들이 동적으로 추가될 컨테이너 (Horizontal Box 또는 Wrap Box 자유롭게 사용 가능) */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UPanelWidget> CharacterButtonContainer;

	/* 캐릭터 선택 버튼들 사이의 간격(픽셀). 버튼 자체의 크기(가로 길이)에는 영향을 주지 않고,
	   버튼 사이에 이 크기만큼의 빈 Spacer 위젯을 끼워 넣는 방식으로 간격을 띄운다. */
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSelect", meta = (ClampMin = "0.0"))
	float ButtonSpacing = 0.f;

	/* DT_CharacterData의 모든 행을 순회하며 캐릭터 선택 버튼을 동적으로 생성한다. */
	void PopulateCharacterButtons();

	// ─── 하단 승천 난이도 조절 ─────────────────────────────────────────────────

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Widget_AscensionContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_AscensionPrev;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_AscensionNext;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_AscensionLevel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_AscensionDescription;

	// ─── 하단 뒤로가기 & 등반 시작(출전) 버튼 ──────────────────────────────────────

	/* 뒤로가기/출전 버튼을 묶은 위젯(WBP_CharacterSelectNavBar). 실제 레벨 전환/게임 상태 설정
	   로직은 이 클래스(OnBackClicked/OnEmbarkClicked)가 그대로 담당하고, NavBar는 버튼 클릭
	   델리게이트 전달과 활성/비활성 상태 제어만 담당한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCNF_CharacterSelectNavBar> NavBar;

	// 세이브 데이터 전체 초기화 버튼 (테스트/디버그용, 없어도 무방하므로 Optional)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_ResetSave;

private:
	/* 동적 생성된 캐릭터 선택 버튼 클릭 콜백 (버튼이 자신의 CharacterID를 실어 브로드캐스트) */
	UFUNCTION() void OnCharacterButtonClicked(FName CharacterID);

	/* 버튼 호버 시작/종료 콜백. 호버 중인 버튼을 뺀 나머지 모든 버튼에 SetAnySiblingHovered를
	   전파해, 선택된 버튼이 다른 버튼 호버 중에만 일시적으로 어두워지게 한다. */
	UFUNCTION() void OnCharacterButtonHoverStarted(UCNF_CharacterSelectButton* HoveredButton);
	UFUNCTION() void OnCharacterButtonHoverEnded(UCNF_CharacterSelectButton* HoveredButton);

	/* 승천 레벨 조절 콜백 */
	UFUNCTION() void OnAscensionPrevClicked();
	UFUNCTION() void OnAscensionNextClicked();

	/* 탑 출전 & 뒤로가기 콜백 */
	UFUNCTION() void OnEmbarkClicked();
	UFUNCTION() void OnBackClicked();

	/* 세이브 데이터 전체 초기화 콜백 */
	UFUNCTION() void OnResetSaveClicked();

	/* 선택된 캐릭터 UI 실시간 갱신 */
	void UpdateSelectedCharacterUI(FName CharacterID);

	/* 승천 난이도 UI 실시간 갱신 */
	void UpdateAscensionUI();

	/* Image_CharacterArtwork(배경)와 Image_CharacterLive2D(캐릭터)를 각각 따로 페이드시키지 않고,
	   단 하나의 공유 오파시티 값으로 두 이미지를 동시에 구동한다. 그래야 두 이미지가 항상 완전히
	   같은 프레임에 페이드아웃/교체/페이드인되어, 캐릭터와 배경의 전환 타이밍이 미세하게라도
	   어긋나는 일이 없다(과거 각자 독립적으로 보간하던 방식에서, 한쪽은 리소스가 없어 즉시
	   Collapsed되는 등의 이유로 두 보간값이 서로 달라져 타이밍이 어긋나는 문제가 있었다). */
	void RequestCharacterImageTransition(UObject* NewArtworkResource, UObject* NewLive2DResource);

	/* 공유 오파시티를 Current → Target으로 매 틱 보간해 Artwork/Live2D 두 이미지에 동일하게 적용한다.
	   페이드아웃이 완료되면(0에 가까워지면) 대기 중이던 리소스로 두 이미지를 동시에 교체하고 다시
	   1로 페이드인한다. */
	void TickCharacterImageTransition(float DeltaTime);

	/* Resource(텍스처 또는 머티리얼, 또는 nullptr)를 Image에 적용한다. 타입에 맞춰 텍스처/머티리얼
	   브러시로 설정하거나, 아무 것도 없으면 Collapsed 처리한다. */
	void ApplyImageResource(UImage* Image, UObject* Resource) const;

	FName CurrentlySelectedCharID = FName("OA");
	int32 CurrentAscensionLevel = 0;

	// ─── Image_CharacterArtwork / Image_CharacterLive2D 크로스페이드 상태(공유) ───────────────
	// (UTexture2D 또는 UMaterialInterface 중 하나를 담을 수 있다 - DT_CharacterData::BackgroundTexture 참고)
	UPROPERTY()
	TObjectPtr<UObject> PendingArtworkResource;

	UPROPERTY()
	TObjectPtr<UObject> PendingLive2DResource;

	bool bCharacterImagePendingSwap = false;
	float CurrentCharacterImageOpacity = 0.f;
	float TargetCharacterImageOpacity = 0.f;

	/* 중복 출전 클릭(OpenLevel 중복 호출) 방어 플래그 */
	bool bIsEmbarking = false;

	/* PopulateCharacterButtons가 동적으로 생성한 버튼들 - 선택 상태(테두리) 갱신에 사용 */
	UPROPERTY()
	TArray<TObjectPtr<UCNF_CharacterSelectButton>> SpawnedCharacterButtons;
};
