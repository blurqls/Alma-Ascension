// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/ObjectKey.h"
#include "Engine/TimerHandle.h"
#include "Containers/Ticker.h"
#include "CNF_LocSubsystem.generated.h"

class UDataTable;
class UUserWidget;
class UTextBlock;
class URichTextBlock;

/* WBP 텍스트 자동 현지화용 위젯 인스턴스별 스냅샷 (한글 원문 / 마지막으로 적용한 값) */
struct FCNF_WidgetTextSnapshot
{
	FText Original;
	FText LastApplied;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNF_OnLanguageChanged, const FString&, NewCulture);

/**
 * CodeNeonForge 다국어(현지화) 서브시스템 — JSON 오버레이 방식(A안).
 *
 * 한국어(ko)는 원본 소스: DataTable 의 FText 와 코드 하드코딩 기본값이 그대로 기준이 된다.
 * 영어(en)/일본어(ja)는 Content/Localization/Loc.<culture>.json 오버레이로만 관리한다.
 *
 * 언어 전환 시 GameInstance 가 보유한 모든 DataTable 을 리플렉션으로 순회하여
 * 각 행(Row)의 모든 FTextProperty 를 현재 언어의 번역문으로 in-place 교체한다.
 * (원문은 최초 1회 스냅샷 → ko 복귀/종료 시 복원)
 * 따라서 Row->CardName 등 기존 읽기 코드는 한 줄도 바꿀 필요가 없다.
 *
 * UI 하드코딩 텍스트는 CNFLOC("UI.Key", "한글 기본값") 매크로로 조회한다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_LocSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/* 현재 적용된 언어 코드 ("ko", "en", "ja") */
	UPROPERTY(BlueprintReadOnly, Category = "Loc")
	FString CurrentCulture = TEXT("ko");

	/* 언어 전환: JSON 오버레이 로드 + 전 DataTable FText in-place 교체 + ini 저장 + 델리게이트 브로드캐스트 */
	UFUNCTION(BlueprintCallable, Category = "Loc")
	void SetLanguage(const FString& Culture);

	/* 저장된(또는 시스템) 언어를 읽어 최초 적용. GameInstance::Init 후반부에서 1회 호출. */
	void ApplyStartupLanguage();

	/* 새로 뜨는 위젯의 WBP 텍스트를 첫 페인트 전에 즉시 현지화(한글이 잠깐 보이는 깜빡임 방지).
	 * UCNF_PopupBaseUI::NativeConstruct 등 위젯 생성 시점에서 호출한다. */
	void LocalizeWidgetNow(UUserWidget* UserWidget);

	/* 모든 DataTable 의 FText 를 훑어 한글 원문이 채워진 번역 템플릿(Loc.template.json)을 생성.
	 * ko 상태에서 실행 권장. 생성된 파일의 값만 번역해 Loc.en/ja.json 에 붙여넣으면 됨. */
	void ExportTemplate();

	/* 언어 변경 시 브로드캐스트. 열려 있는 위젯이 스스로 갱신하고 싶을 때 바인딩. */
	UPROPERTY(BlueprintAssignable, Category = "Loc")
	FCNF_OnLanguageChanged OnLanguageChanged;

	/* UI 하드코딩 텍스트 조회. 현재 언어 오버라이드가 있으면 그 값을, 없으면 한글 기본값을 반환. */
	static FText L(const FString& Key, const FText& KoDefault);

	/* 블루프린트/WBP용 loc 게터. WBP 텍스트 속성 바인딩(Bind)에 연결하면 언어 전환 시 실시간 갱신됨.
	 * 예: Key="UI.MainMenu.Start", KoDefault="게임 시작" */
	UFUNCTION(BlueprintPure, Category = "Loc", meta = (DisplayName = "Get Loc Text"))
	static FText GetLocText(const FString& Key, FText KoDefault);

	/* Text 섹션(한글 원문 키) 기반 번역. FText::Format 템플릿이나 ToolTip 처럼 라이브 위젯 스캐너가
	 * 못 잡는 곳에서 "표시 직전"에 호출한다. 현재 언어 매핑이 없거나 ko 이면 원문 그대로 반환.
	 * 예: FText::Format(TranslateBySource(FormatTemplate), Args) */
	static FText TranslateBySource(const FText& KoSource);

	/* 월드 컨텍스트로 현재 인스턴스 획득 헬퍼 */
	static UCNF_LocSubsystem* Get(const UObject* WorldContextObject);

private:
	/* 프로세스 내 단일 인스턴스(게임 인스턴스 1개 전제). static L() 에서 사용. */
	static UCNF_LocSubsystem* Instance;

	/* 평탄화된 오버라이드 맵: "Card.C_Strike.CardName" / "UI.CombatReward.Title" -> 번역문 */
	TMap<FString, FString> Overrides;

	/* WBP 자동 현지화용 한글원문 -> 번역문 맵 (JSON "Text" 섹션). 키가 곧 한글 소스라 키 등록 불필요. */
	TMap<FString, FString> ByText;

	/* 최초 스냅샷된 한글 원문(복원용): "Table.Row.Prop" -> 원본 FText */
	TMap<FString, FText> OriginalTexts;

	/* WBP 위젯 인스턴스별 텍스트 스냅샷 (자동 현지화 재적용/복원용) */
	TMap<FObjectKey, FCNF_WidgetTextSnapshot> WidgetSnaps;

	/* 새로 생성되는 위젯을 매 프레임 즉시 반영해 언어전환/화면진입 시 한글 깜빡임(폴링 지연)을 없애는 틱 핸들.
	 * 현재 언어가 ko 가 아닐 때만 등록된다. */
	FTSTicker::FDelegateHandle WidgetLocTickerHandle;

	void ApplyLanguageInternal(const FString& Culture);
	bool LoadOverridesFromJson(const FString& Culture);
	void ApplyToDataTables();

	/* 현재 화면(뷰포트)의 모든 UserWidget 트리를 훑어 TextBlock/RichTextBlock 을 자동 현지화 */
	void LocalizeAllLiveWidgets();

	/* 언어 전환 시 1회: 살아있는 UserWidget 중 ICNF_LanguageRefreshable 구현체를 찾아 스스로 다시 그리게 함.
	 * (파라미터 포함 동적 텍스트/DataTable 기반 텍스트처럼 문자열 매칭으로는 못 고치는 것들을 화면이 재populate) */
	void RefreshLocalizableWidgets();
	void LocalizeUserWidget(UUserWidget* UserWidget);
	void ApplyToTextBlock(UTextBlock* TextBlock);
	void ApplyToRichText(URichTextBlock* RichText);
	FText ResolveWidgetText(const FObjectKey& Key, const FText& Current);

	/* (TableId, DataTable) 목록을 GameInstance 로부터 수집 */
	TArray<TPair<FString, UDataTable*>> GatherTables() const;

	static FString GetSavedCulture();
	static void SaveCulture(const FString& Culture);
};

/**
 * UI 하드코딩 문자열 현지화 매크로.
 * 사용 예:  Text->SetText(CNFLOC("UI.CombatReward.Title", "전리품!"));
 *  - 한글은 코드에 그대로 남아 가독성 유지 + ko 기본값 역할
 *  - en/ja 는 Loc.<culture>.json 의 "UI" 섹션에서 같은 키로 번역
 */
#define CNFLOC(KeyLit, KoLit) UCNF_LocSubsystem::L(TEXT(KeyLit), FText::FromString(TEXT(KoLit)))
