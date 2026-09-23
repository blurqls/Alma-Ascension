// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Data/CNF_DialogueDataRow.h"
#include "Components/Button.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_DialogueWidget.generated.h"

class UImage;
class UTextBlock;
class UProgressBar;
class UPanelWidget;
class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDialogueChoiceSelected, FName, ActionTag, int32, ChoiceIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDialogueCompleted, FName, DialogueID);

class UCNF_DialogueWidget;

/**
 * 대화창 동적 생성 선택지 버튼
 */
UCLASS()
class CODENEONFORGE_API UCNF_DialogueChoiceButton : public UButton
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	int32 ChoiceIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	TWeakObjectPtr<UCNF_DialogueWidget> ParentWidget;

	UCNF_DialogueChoiceButton();

	UFUNCTION()
	void HandleClicked();
};

/**
 * 크로노 아크 스타일 2D 캐릭터 대화창 C++ 베이스 위젯
 * - 고해상도 2D 스탠딩 일러스트 슬라이드 및 표정 전환
 * - 우측 플로팅 선택지 캡슐 버튼
 * - 네온 명패 및 호감도 게이지(Heart/Level) 연동
 * - 타자기 연출, 빨리감기([Ctrl]), 스킵([ESC]) 지원
 */
UCLASS()
class CODENEONFORGE_API UCNF_DialogueWidget : public UCNF_PopupBaseUI, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	UCNF_DialogueWidget(const FObjectInitializer& ObjectInitializer);

	/* 대화 시작 (DataTable에서 DialogueID 조회) */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void StartDialogue(FName InDialogueID);

	/* 다음 대사로 넘기거나 타자기 즉시 완성 */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void AdvanceDialogue();

	/* 선택지 선택 처리 */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void SelectChoice(int32 ChoiceIndex);

	/* 대화창 강제 닫기 */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void CloseDialogue();

	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

	// ─── 델리게이트 ─────────────────────────
	UPROPERTY(BlueprintAssignable, Category = "Dialogue|Events")
	FOnDialogueChoiceSelected OnDialogueChoiceSelected;

	UPROPERTY(BlueprintAssignable, Category = "Dialogue|Events")
	FOnDialogueCompleted OnDialogueCompleted;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/* 타자기(Typewriter) 글자 타이핑 틱 */
	void OnTypewriterTick();

	/* 대사 한 줄 표출 시작 */
	void DisplayLine(int32 LineIndex);

	/* 마지막 대사 종료 후 선택지 컨테이너 팝업 */
	void PresentChoices();

	/* 호감도 게이지 및 레벨 텍스트 갱신 */
	void UpdateAffinityUI();

protected:
	// ─── UMG 위젯 바인딩 (BindWidget) ──────────────────────────

	/* 2D 스탠딩 일러스트 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Portrait;

	/* 화자 이름 텍스트 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_SpeakerName;

	/* 대사 본문 텍스트 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_DialogueContent;

	/* 우측 플로팅 선택지 컨테이너 (VerticalBox / WrapBox) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> Panel_ChoiceContainer;

	/* 호감도 전체 컨테이너 위젯 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Widget_AffinityContainer;

	/* 호감도 레벨 텍스트 (예: "Lv.2 (150/200)") */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_AffinityLevel;

	/* 호감도 프로그레스 바 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar_Affinity;

	/* 다음 버튼 (화면 클릭 대체용) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Next;

	/* 빨리감기 버튼 / 프롬프트 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_FastForward;

	/* 스킵 버튼 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Btn_Skip;

public:
	// ─── 데이터 & 에셋 설정 ───────────────────────────

	/* 대화 데이터 테이블 (기본: /Game/Data/DT_DialogueData) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dialogue|Data")
	TObjectPtr<UDataTable> DialogueDataTable;

	/* 글자당 타이핑 딜레이 (기본: 0.03초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dialogue|Setting")
	float TypewriterCharDelay = 0.03f;

	/* 빨리감기 시 글자당 타이핑 딜레이 (기본: 0.005초) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dialogue|Setting")
	float FastForwardCharDelay = 0.005f;

private:
	/* 현재 진행 중인 대화의 행 키 (언어 전환 시 번역된 행을 다시 조회하는 데 사용) */
	FName CurrentDialogueID;

	/* 현재 진행 중인 대화 데이터 행 */
	FCNF_DialogueDataRow CurrentDialogueRow;

	/* 현재 출력 중인 대사 인덱스 */
	int32 CurrentLineIndex = 0;

	/* 현재 타이핑 중인 대사의 전체 문자열 */
	FString FullCurrentLineString;

	/* 현재까지 출력된 글자 수 */
	int32 CurrentCharCount = 0;

	/* 현재 타자기 애니메이션 실행 중 여부 */
	bool bIsTyping = false;

	/* 빨리감기 모드 활성화 여부 */
	bool bIsFastForwarding = false;

	/* 타자기 타이머 핸들 */
	FTimerHandle TypewriterTimerHandle;
};
