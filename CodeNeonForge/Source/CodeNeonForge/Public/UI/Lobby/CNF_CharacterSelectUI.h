// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_CharacterSelectUI.generated.h"

class UTextBlock;
class UButton;
class UImage;
class UCNF_GameInstance;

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

	/* 우측 메인 캐릭터 대형 일러스트 이미지 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_CharacterArtwork;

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

	// ─── 하단 캐릭터 썸네일 초상화 버튼들 ──────────────────────────────────────────

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Char_OA;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Char_OB;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Char_OC;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Char_OA;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Char_OB;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Char_OC;

	/* 🖼️ 데이터테이블(DT_CharacterData)의 PortraitTexture를 하단 썸네일 버튼/이미지에 동적 로드 */
	void LoadCharacterThumbnailIcons();

	/* 이미 로드되어 있으면 즉시, 아니면 비동기 스트리밍 로딩 후 OnLoaded 콜백 실행 (히치/프레임드랍 방지) */
	void RequestTextureAsync(const TSoftObjectPtr<UTexture2D>& SoftTexture, TFunction<void(UTexture2D*)> OnLoaded);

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

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Back;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Embark;

	// 세이브 데이터 전체 초기화 버튼 (테스트/디버그용, 없어도 무방하므로 Optional)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_ResetSave;

private:
	/* 캐릭터 선택 콜백 */
	UFUNCTION() void OnCharOAClicked();
	UFUNCTION() void OnCharOBClicked();
	UFUNCTION() void OnCharOCClicked();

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

	FName CurrentlySelectedCharID = FName("OA");
	int32 CurrentAscensionLevel = 0;

	/* 중복 출전 클릭(OpenLevel 중복 호출) 방어 플래그 */
	bool bIsEmbarking = false;
};
