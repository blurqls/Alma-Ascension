// Fill out your copyright notice in the Description page of Project Settings.

#include "Subsystem/CNF_LocSubsystem.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "Core/CNF_GameInstance.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "UObject/UnrealType.h"
#include "UObject/TextProperty.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ConfigCacheIni.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Dom/JsonObject.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/TextBlock.h"
#include "Components/RichTextBlock.h"
#include "TimerManager.h"
#include "Containers/Ticker.h"
#include "CodeNeonForge.h"

UCNF_LocSubsystem* UCNF_LocSubsystem::Instance = nullptr;

namespace
{
	/* 하나의 프로퍼티 값(ValuePtr)에서 FText 를 재귀 수집한다.
	 * - FText            : 그대로 수집
	 * - 구조체           : 각 멤버로 재귀 ("Key.Field")
	 * - 구조체/FText 배열 : 각 원소로 재귀 ("Key.<index>")
	 * 이로써 최상위 FText 뿐 아니라 TArray<FCNF_EventChoice> 같은 중첩 구조체 배열 안의
	 * 선택지 FText(ChoiceName/ChoiceDescription/SuccessResultText/FailureOutcome.ResultText)까지
	 * "Table.Row.Choices.0.ChoiceName" 형태의 평탄 키로 잡힌다. */
	void CollectTexts(FProperty* Prop, void* ValuePtr, const FString& Key, TArray<TPair<FString, FText*>>& Out)
	{
		if (!Prop || !ValuePtr)
		{
			return;
		}

		if (CastField<FTextProperty>(Prop))
		{
			Out.Emplace(Key, reinterpret_cast<FText*>(ValuePtr));
		}
		else if (const FStructProperty* StructProp = CastField<FStructProperty>(Prop))
		{
			for (TFieldIterator<FProperty> It(StructProp->Struct); It; ++It)
			{
				FProperty* Inner = *It;
				void* InnerPtr = Inner->ContainerPtrToValuePtr<void>(ValuePtr);
				CollectTexts(Inner, InnerPtr, Key + TEXT(".") + Inner->GetName(), Out);
			}
		}
		else if (const FArrayProperty* ArrayProp = CastField<FArrayProperty>(Prop))
		{
			FScriptArrayHelper Helper(ArrayProp, ValuePtr);
			for (int32 i = 0; i < Helper.Num(); ++i)
			{
				CollectTexts(ArrayProp->Inner, Helper.GetRawPtr(i), Key + TEXT(".") + FString::FromInt(i), Out);
			}
		}
	}

	/* 행(Row) 하나의 모든 최상위 프로퍼티에서 CollectTexts 로 (평탄키, FText*) 목록을 모은다.
	 * RowKeyPrefix 를 비워 두면 행 내부 상대 키("EventTitle"/"Choices.0.ChoiceName")를, 채우면 절대 키가 나온다. */
	void CollectRowTexts(const UScriptStruct* RowStruct, uint8* RowData, const FString& RowKeyPrefix, TArray<TPair<FString, FText*>>& Out)
	{
		if (!RowStruct || !RowData)
		{
			return;
		}
		for (TFieldIterator<FProperty> PropIt(RowStruct); PropIt; ++PropIt)
		{
			FProperty* Prop = *PropIt;
			void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(RowData);
			const FString Key = RowKeyPrefix.IsEmpty() ? Prop->GetName() : (RowKeyPrefix + TEXT(".") + Prop->GetName());
			CollectTexts(Prop, ValuePtr, Key, Out);
		}
	}

	/* 중첩 JSON 을 "A.B.C" 평탄 키 -> 문자열 값으로 재귀 전개 */
	void FlattenJson(const TSharedPtr<FJsonObject>& Obj, const FString& Prefix, TMap<FString, FString>& Out)
	{
		if (!Obj.IsValid())
		{
			return;
		}
		for (const TPair<FString, TSharedPtr<FJsonValue>>& It : Obj->Values)
		{
			const FString Key = Prefix.IsEmpty() ? It.Key : (Prefix + TEXT(".") + It.Key);
			const TSharedPtr<FJsonValue>& Val = It.Value;
			if (!Val.IsValid())
			{
				continue;
			}
			if (Val->Type == EJson::Object)
			{
				FlattenJson(Val->AsObject(), Key, Out);
			}
			else if (Val->Type == EJson::String)
			{
				Out.Add(Key, Val->AsString());
			}
		}
	}
}

void UCNF_LocSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Instance = this;
}

void UCNF_LocSubsystem::Deinitialize()
{
	if (WidgetLocTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(WidgetLocTickerHandle);
		WidgetLocTickerHandle.Reset();
	}

	// 에디터 PIE 종료 후 DataTable 애셋이 번역문 상태로 남지 않도록 원문 복원
	if (!CurrentCulture.Equals(TEXT("ko"), ESearchCase::IgnoreCase))
	{
		Overrides.Empty();
		ApplyToDataTables(); // 오버라이드 없음 -> 전부 원문 복원
	}
	if (Instance == this)
	{
		Instance = nullptr;
	}
	Super::Deinitialize();
}

UCNF_LocSubsystem* UCNF_LocSubsystem::Get(const UObject* WorldContextObject)
{
	if (const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr)
	{
		if (const UGameInstance* GI = World->GetGameInstance())
		{
			return GI->GetSubsystem<UCNF_LocSubsystem>();
		}
	}
	return Instance;
}

void UCNF_LocSubsystem::ApplyStartupLanguage()
{
	ApplyLanguageInternal(GetSavedCulture());
}

void UCNF_LocSubsystem::SetLanguage(const FString& Culture)
{
	if (Culture.IsEmpty())
	{
		return;
	}
	ApplyLanguageInternal(Culture);
	SaveCulture(Culture);
	OnLanguageChanged.Broadcast(Culture);
}

void UCNF_LocSubsystem::ApplyLanguageInternal(const FString& Culture)
{
	CurrentCulture = Culture;

	// 주의: FInternationalization::SetCurrentLanguageAndLocale 은 의도적으로 호출하지 않는다.
	// 그걸 부르면 엔진 전역 컬처가 바뀌어 언리얼 에디터/엔진 UI 언어까지 함께 바뀐다.
	// 우리 시스템은 JSON 오버레이로 게임 텍스트만 직접 교체하므로 엔진 컬처를 건드릴 필요가 없다.

	Overrides.Empty();
	ByText.Empty();
	if (!Culture.Equals(TEXT("ko"), ESearchCase::IgnoreCase))
	{
		LoadOverridesFromJson(Culture);
	}

	ApplyToDataTables();

	// WBP 위젯 자동 현지화: 즉시 1회 훑고, ko 가 아니면 주기적(0.5초) 스캔을 등록한다.
	// 🛡️ 0.0f(매 프레임) 전수 위젯 스캔은 극심한 CPU 스파이크/프레임 드랍을 유발하므로 0.5초 주기로 안정화한다.
	LocalizeAllLiveWidgets();
	if (WidgetLocTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(WidgetLocTickerHandle);
		WidgetLocTickerHandle.Reset();
	}
	if (!Culture.Equals(TEXT("ko"), ESearchCase::IgnoreCase))
	{
		WidgetLocTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
			FTickerDelegate::CreateWeakLambda(this, [this](float /*DeltaTime*/)
			{
				LocalizeAllLiveWidgets();
				return true; // 0.5초마다 주기적 반복
			}), 0.5f);
	}

	// 파라미터 포함 동적 텍스트/DataTable 기반 텍스트는 문자열 스캔으로 못 고치므로,
	// 인터페이스 구현 화면이 스스로 다시 그리도록 1회 통지 (DataTable 오버레이 적용 이후 시점).
	RefreshLocalizableWidgets();

	UE_LOG(LogCNF, Log, TEXT("[Loc] 언어 적용: %s (콘텐츠 %d / WBP텍스트 %d)"), *Culture, Overrides.Num(), ByText.Num());
}

void UCNF_LocSubsystem::RefreshLocalizableWidgets()
{
	UGameInstance* GI = GetGameInstance();
	UWorld* World = GI ? GI->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	TArray<UUserWidget*> Widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UUserWidget::StaticClass(), false);
	for (UUserWidget* UW : Widgets)
	{
		if (UW && UW->Implements<UCNF_LanguageRefreshable>())
		{
			ICNF_LanguageRefreshable::Execute_OnLanguageRefreshed(UW);
		}
	}
}

bool UCNF_LocSubsystem::LoadOverridesFromJson(const FString& Culture)
{
	const FString Path = FPaths::ProjectContentDir() / TEXT("Localization") / FString::Printf(TEXT("Loc.%s.json"), *Culture);

	FString Raw;
	if (!FFileHelper::LoadFileToString(Raw, *Path))
	{
		UE_LOG(LogCNF, Warning, TEXT("[Loc] JSON 파일 없음/읽기 실패: %s (한글 원문으로 폴백)"), *Path);
		return false;
	}

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Raw);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		UE_LOG(LogCNF, Error, TEXT("[Loc] JSON 파싱 실패: %s"), *Path);
		return false;
	}

	FlattenJson(Root, FString(), Overrides);

	// "Text" 섹션은 한글원문 -> 번역문 맵으로 별도 로드 (WBP 자동 현지화용, 키=한글 소스)
	const TSharedPtr<FJsonObject>* TextObj = nullptr;
	if (Root->TryGetObjectField(TEXT("Text"), TextObj) && TextObj && TextObj->IsValid())
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& It : (*TextObj)->Values)
		{
			if (It.Value.IsValid() && It.Value->Type == EJson::String)
			{
				ByText.Add(It.Key, It.Value->AsString());
			}
		}
	}
	return true;
}

TArray<TPair<FString, UDataTable*>> UCNF_LocSubsystem::GatherTables() const
{
	TArray<TPair<FString, UDataTable*>> Result;

	UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance());
	if (!GI)
	{
		return Result;
	}

	// TableId 는 JSON 최상위 키로도 그대로 사용된다.
	auto Add = [&Result](const FString& Id, UDataTable* Table)
	{
		if (Table)
		{
			Result.Emplace(Id, Table);
		}
	};

	Add(TEXT("Card"), GI->CardDataTable);
	Add(TEXT("Relic"), GI->RelicDataTable);
	Add(TEXT("Monster"), GI->MonsterDataTable);
	Add(TEXT("Potion"), GI->PotionDataTable);
	Add(TEXT("Battle"), GI->BattleDataTable);
	Add(TEXT("Event"), GI->EventDataTable);
	Add(TEXT("Dialogue"), GI->DialogueDataTable);
	Add(TEXT("Enchantment"), GI->EnchantmentDataTable);
	Add(TEXT("Character"), GI->CharacterDataTable);
	Add(TEXT("Achievement"), GI->AchievementDataTable);

	return Result;
}

void UCNF_LocSubsystem::ApplyToDataTables()
{
	for (const TPair<FString, UDataTable*>& TablePair : GatherTables())
	{
		const FString& TableId = TablePair.Key;
		UDataTable* Table = TablePair.Value;

		const UScriptStruct* RowStruct = Table->GetRowStruct();
		if (!RowStruct)
		{
			continue;
		}

		for (const TPair<FName, uint8*>& RowIt : Table->GetRowMap())
		{
			const FName RowName = RowIt.Key;
			uint8* RowData = RowIt.Value;
			if (!RowData)
			{
				continue;
			}

			// 최상위 FText 뿐 아니라 중첩 구조체/구조체 배열(예: Event.Choices[]) 안의 FText 까지 재귀 수집
			TArray<TPair<FString, FText*>> Texts;
			CollectRowTexts(RowStruct, RowData, FString::Printf(TEXT("%s.%s"), *TableId, *RowName.ToString()), Texts);

			for (const TPair<FString, FText*>& TextPair : Texts)
			{
				const FString& Key = TextPair.Key;
				FText* ValuePtr = TextPair.Value;
				if (!ValuePtr)
				{
					continue;
				}

				// 최초 1회 원문 스냅샷
				if (!OriginalTexts.Contains(Key))
				{
					OriginalTexts.Add(Key, *ValuePtr);
				}

				const FString* Override = Overrides.Find(Key);
				if (Override && !Override->IsEmpty())
				{
					*ValuePtr = FText::FromString(*Override);
				}
				else
				{
					// 오버라이드 없음 -> 한글 원문 복원(ko 로 되돌릴 때 포함)
					*ValuePtr = OriginalTexts[Key];
				}
			}
		}
	}
}

void UCNF_LocSubsystem::LocalizeWidgetNow(UUserWidget* UserWidget)
{
	// ko(원본)이면 되돌릴 것이 없고, 새로 뜬 위젯은 이미 한글이라 깜빡임도 없음
	if (!UserWidget || CurrentCulture.Equals(TEXT("ko"), ESearchCase::IgnoreCase))
	{
		return;
	}
	// 첫 페인트 전에 이 위젯 트리의 TextBlock/RichTextBlock 을 현재 언어로 즉시 교체
	LocalizeUserWidget(UserWidget);
}

void UCNF_LocSubsystem::LocalizeAllLiveWidgets()
{
	UGameInstance* GI = GetGameInstance();
	UWorld* World = GI ? GI->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	// ko 이면서 스냅샷이 없다면 되돌릴 것도 없음 (성능 절약)
	if (CurrentCulture.Equals(TEXT("ko"), ESearchCase::IgnoreCase) && WidgetSnaps.Num() == 0)
	{
		return;
	}

	// 🛡️ 메모리 누수 방지: 파괴된 동적 위젯의 FObjectKey 스냅샷 정기 프루닝
	for (auto It = WidgetSnaps.CreateIterator(); It; ++It)
	{
		if (!It.Key().ResolveObjectPtr())
		{
			It.RemoveCurrent();
		}
	}

	TArray<UUserWidget*> Widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UUserWidget::StaticClass(), false);
	for (UUserWidget* UW : Widgets)
	{
		LocalizeUserWidget(UW);
	}
}

void UCNF_LocSubsystem::LocalizeUserWidget(UUserWidget* UserWidget)
{
	if (!UserWidget || !UserWidget->WidgetTree)
	{
		return;
	}

	UserWidget->WidgetTree->ForEachWidget([this](UWidget* W)
	{
		if (UTextBlock* T = Cast<UTextBlock>(W))
		{
			ApplyToTextBlock(T);
		}
		else if (URichTextBlock* R = Cast<URichTextBlock>(W))
		{
			ApplyToRichText(R);
		}
	});
}

FText UCNF_LocSubsystem::ResolveWidgetText(const FObjectKey& Key, const FText& Current)
{
	FCNF_WidgetTextSnapshot* Snap = WidgetSnaps.Find(Key);

	// 스냅샷이 없거나, 위젯이 (우리가 아닌) 스스로 텍스트를 바꿔치웠다면 원문을 새로 스냅샷
	if (!Snap || !Current.EqualTo(Snap->LastApplied))
	{
		FCNF_WidgetTextSnapshot NewSnap;
		NewSnap.Original = Current;
		NewSnap.LastApplied = Current;
		Snap = &WidgetSnaps.Add(Key, NewSnap);
	}

	FText Target;
	if (CurrentCulture.Equals(TEXT("ko"), ESearchCase::IgnoreCase))
	{
		Target = Snap->Original; // 한글 원문 복원
	}
	else
	{
		const FString* Tr = ByText.Find(Snap->Original.ToString());
		Target = (Tr && !Tr->IsEmpty()) ? FText::FromString(*Tr) : Snap->Original;
	}

	Snap->LastApplied = Target;
	return Target;
}

void UCNF_LocSubsystem::ApplyToTextBlock(UTextBlock* TextBlock)
{
	if (!TextBlock)
	{
		return;
	}
	const FText Current = TextBlock->GetText();
	const FText Target = ResolveWidgetText(FObjectKey(TextBlock), Current);
	if (!Current.EqualTo(Target))
	{
		TextBlock->SetText(Target);
	}
}

void UCNF_LocSubsystem::ApplyToRichText(URichTextBlock* RichText)
{
	if (!RichText)
	{
		return;
	}
	const FText Current = RichText->GetText();
	const FText Target = ResolveWidgetText(FObjectKey(RichText), Current);
	if (!Current.EqualTo(Target))
	{
		RichText->SetText(Target);
	}
}

void UCNF_LocSubsystem::ExportTemplate()
{
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();

	int32 FieldCount = 0;
	for (const TPair<FString, UDataTable*>& TablePair : GatherTables())
	{
		const FString& TableId = TablePair.Key;
		UDataTable* Table = TablePair.Value;
		const UScriptStruct* RowStruct = Table->GetRowStruct();
		if (!RowStruct)
		{
			continue;
		}

		TSharedRef<FJsonObject> TableObj = MakeShared<FJsonObject>();
		for (const TPair<FName, uint8*>& RowIt : Table->GetRowMap())
		{
			uint8* RowData = RowIt.Value;
			if (!RowData)
			{
				continue;
			}

			TSharedRef<FJsonObject> RowObj = MakeShared<FJsonObject>();

			// 행 내부 상대 키("EventTitle"/"Choices.0.ChoiceName")로 중첩 FText 까지 모두 수집
			TArray<TPair<FString, FText*>> Texts;
			CollectRowTexts(RowStruct, RowData, FString(), Texts);
			for (const TPair<FString, FText*>& TextPair : Texts)
			{
				const FString& SubKey = TextPair.Key;
				if (!TextPair.Value)
				{
					continue;
				}

				const FString FullKey = FString::Printf(TEXT("%s.%s.%s"), *TableId, *RowIt.Key.ToString(), *SubKey);
				const FText* Orig = OriginalTexts.Find(FullKey);          // 스냅샷된 한글 원문 우선
				const FString Val = Orig ? Orig->ToString() : TextPair.Value->ToString();
				if (Val.IsEmpty())
				{
					continue;
				}
				// 점(.)이 포함된 평탄 키를 필드명으로 그대로 쓴다. FlattenJson 이 로드 시 같은 키로 되살린다.
				RowObj->SetStringField(SubKey, Val);
				++FieldCount;
			}

			if (RowObj->Values.Num() > 0)
			{
				TableObj->SetObjectField(RowIt.Key.ToString(), RowObj);
			}
		}
		Root->SetObjectField(TableId, TableObj);
	}

	FString Out;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Out);
	FJsonSerializer::Serialize(Root, Writer);

	const FString Path = FPaths::ProjectContentDir() / TEXT("Localization") / TEXT("Loc.template.json");
	if (FFileHelper::SaveStringToFile(Out, *Path, FFileHelper::EEncodingOptions::ForceUTF8))
	{
		UE_LOG(LogCNF, Log, TEXT("[Loc] 템플릿 생성 완료: %s (텍스트 필드 %d개)"), *Path, FieldCount);
	}
	else
	{
		UE_LOG(LogCNF, Error, TEXT("[Loc] 템플릿 저장 실패: %s"), *Path);
	}
}

FText UCNF_LocSubsystem::L(const FString& Key, const FText& KoDefault)
{
	if (Instance)
	{
		if (const FString* Val = Instance->Overrides.Find(Key))
		{
			if (!Val->IsEmpty())
			{
				return FText::FromString(*Val);
			}
		}
	}
	return KoDefault;
}

FText UCNF_LocSubsystem::GetLocText(const FString& Key, FText KoDefault)
{
	return L(Key, KoDefault);
}

FText UCNF_LocSubsystem::TranslateBySource(const FText& KoSource)
{
	// 라이브 위젯 스캐너와 동일한 "Text" 섹션(한글원문 -> 번역문) 맵을 사용하되,
	// 포맷 확장/툴팁처럼 스캐너가 훑기 전에 텍스트가 변형되는 경우를 위해 표시 직전 직접 조회한다.
	if (Instance && !Instance->CurrentCulture.Equals(TEXT("ko"), ESearchCase::IgnoreCase))
	{
		if (const FString* Tr = Instance->ByText.Find(KoSource.ToString()))
		{
			if (!Tr->IsEmpty())
			{
				return FText::FromString(*Tr);
			}
		}
	}
	return KoSource;
}

FString UCNF_LocSubsystem::GetSavedCulture()
{
	FString Saved;
	if (GConfig && GConfig->GetString(TEXT("Internationalization"), TEXT("Culture"), Saved, GGameUserSettingsIni) && !Saved.IsEmpty())
	{
		return Saved;
	}
	// 저장값이 없으면 시스템 로케일 기반 추정, 지원 언어가 아니면 ko
	const FString SysLang = FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName();
	if (SysLang == TEXT("en") || SysLang == TEXT("ja") || SysLang == TEXT("ko"))
	{
		return SysLang;
	}
	return TEXT("ko");
}

void UCNF_LocSubsystem::SaveCulture(const FString& Culture)
{
	if (GConfig)
	{
		GConfig->SetString(TEXT("Internationalization"), TEXT("Culture"), *Culture, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}
