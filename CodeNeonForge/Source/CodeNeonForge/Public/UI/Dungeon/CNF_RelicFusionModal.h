// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_RelicFusionModal.generated.h"

class UTextBlock;
class UButton;
class UImage;
class UScrollBox;
class UDataTable;
class UCNF_GameInstance;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRelicFusionCompleted, FName, SynthesizedRelicID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRelicFusionCancelled);

USTRUCT()
struct FCNF_RelicFusionEntry
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UButton> ItemButton = nullptr;

	UPROPERTY()
	FName RelicID = NAME_None;
};

/**
 * 휴식터에서 소지한 성유물 3개를 바쳐 상위 등급 성유물 1개로 합성 연성하는 성유물 연금술 모달 UI
 */
UCLASS()
class CODENEONFORGE_API UCNF_RelicFusionModal : public UCNF_PopupBaseUI, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	UCNF_RelicFusionModal(const FObjectInitializer& ObjectInitializer);
	virtual void ClosePopup() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	// ─── UI 위젯 바인딩 ─────────────────────────────────────────────────────────────

	/* 모달 제목 텍스트 */
	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UTextBlock> Text_ModalTitle;

	/* 3대 재료 등록 슬롯 버튼 & 아이콘 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Slot_1;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Slot_1;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Slot_2;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Slot_2;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Slot_3;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Slot_3;

	/* 소지 성유물 목록 스크롤 박스 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> ScrollBox_OwnedRelics;

	/* 합성 연성 실행 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Synthesize;

	/* 취소 / 닫기 버튼 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Cancel;

	// ─── 데이터 & 위젯 클래스 지정 ──────────────────────────────────────────────────

	/* 성유물 데이터테이블 에셋 (DT_RelicData) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> RelicDataTable;

	/* 성유물 조합 레시피 데이터테이블 (DT_RelicRecipe, 선택 사항) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> RecipeDataTable;

public:
	// ─── 델리게이트 이벤트 ─────────────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Fusion")
	FOnRelicFusionCompleted OnRelicFusionCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Fusion")
	FOnRelicFusionCancelled OnFusionCancelled;

	/* 현재 3개 슬롯에 등록된 성유물 ID 배열 */
	UPROPERTY(BlueprintReadOnly, Category = "Fusion")
	TArray<FName> SelectedRelicIDs;

public:
	// ─── 연금술 합성 인터페이스 ───────────────────────────────────────────────────

	/* 소지 성유물 목록을 로딩하여 스크롤 박스에 전시 */
	UFUNCTION(BlueprintCallable, Category = "Fusion")
	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

	void RefreshOwnedRelics();

	/* 특정 성유물을 재료 슬롯에 등록 */
	UFUNCTION(BlueprintCallable, Category = "Fusion")
	bool AddRelicToSlot(FName InRelicID);

	/* 슬롯에서 성유물 제거 */
	UFUNCTION(BlueprintCallable, Category = "Fusion")
	void RemoveRelicFromSlot(int32 SlotIndex);

	/* 3개 성유물 합성 연성 확정 실행 */
	UFUNCTION(BlueprintCallable, Category = "Fusion")
	void ExecuteRelicFusion();

private:
	UPROPERTY()
	TArray<FCNF_RelicFusionEntry> ActiveRelicEntries;

	UFUNCTION()
	void HandleRelicItemClicked();

	UFUNCTION()
	void OnSlot1Clicked();

	UFUNCTION()
	void OnSlot2Clicked();

	UFUNCTION()
	void OnSlot3Clicked();

	UFUNCTION()
	void OnSynthesizeButtonClicked();

	UFUNCTION()
	void OnCancelButtonClicked();

	void UpdateSlotVisuals();
	UCNF_GameInstance* GetCNFGameInstance() const;

	bool bIsSynthesizing = false;
	bool bFusionCompleted = false;
};
