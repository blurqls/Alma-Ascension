// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Fonts/SlateFontInfo.h"
#include "Data/CNF_RelicDataRow.h"
#include "CNF_GameInstance.generated.h"


/* 기존의 구조에서 변경을 좀 했습니다!
 * 저희의 기존 덱 구조는 이제 TArrary로 관리하고 해당 TArray 안에 여러 개의 카드 ID를 가지는 거였는데요, 
 * 이 상태에서 덱을 여러개 가지게 되면 TArray<TArray> 구조를 사용하게 되는데, 이 구조는 조금 UE 상에서 사용하기 불편해서 리플렉션을 못쓴다보니 
 * 그래서 그냥 카드가 아닌 덱을 여러개 가지기 위해서 덱 자체를 이제 구조체로 저장해서 여러개의 덱을 가질 수 있게 변경했습니다. 
 */


// 덱을 저장하는 구조체 
// 로비에서 선택 가능한 덱 하나를 표현. CardIDs 는 CNF_CardDataRow RowName 과 여전히 일치

USTRUCT(BlueprintType)
struct FCNF_DeckSaveData
{
	GENERATED_BODY()

	/* 덱 표시 이름. 로비 UI 에서 사용. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck")
	FName DeckName;

	/* 이 덱에 포함된 카드 목록. 에디터에서 DataTable Row 를 드롭다운으로 선택. 중복 허용. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deck")
	TArray<FDataTableRowHandle> CardHandles;
};

/* 상점 개별 상품 캐시 데이터 (층별 재진입 시 무한 리롤 악용 방지) */
USTRUCT(BlueprintType)
struct FCNF_CachedShopItem
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Shop")
	FName ItemID = NAME_None;

	UPROPERTY(BlueprintReadWrite, Category = "Shop")
	int32 Price = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Shop")
	bool bSoldOut = false;
};

/* 특정 층 상점 방문 시의 전체 재고 캐시 */
USTRUCT(BlueprintType)
struct FCNF_CachedShopStock
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Shop")
	int32 CachedFloor = -1;

	UPROPERTY(BlueprintReadWrite, Category = "Shop")
	TArray<FCNF_CachedShopItem> Cards;

	UPROPERTY(BlueprintReadWrite, Category = "Shop")
	TArray<FCNF_CachedShopItem> Relics;

	UPROPERTY(BlueprintReadWrite, Category = "Shop")
	TArray<FCNF_CachedShopItem> Potions;

	UPROPERTY(BlueprintReadWrite, Category = "Shop")
	bool bCardRemovalPurchased = false;
};

UCLASS()
class CODENEONFORGE_API UCNF_GameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	/* 바벨탑 현재 등반 층수 (1~100). 스테이지 승리 시 ++ 연산. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	int32 CurrentBabelFloor = 1;

	/* 선택/해금된 승천 난이도 레벨 (0~20). 몬스터 AI·드랍률 보정 원천 데이터. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	int32 AscensionLevel = 0;

	/* 현재 회차 소지 골드. 전투 승리 시 가산, 상점 구매/카드 제거 시 차감. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	int32 PlayerGold = 100;

	/* 소지 골드가 Amount 이상인지 확인 (구매 가능 여부 체크용) */
	UFUNCTION(BlueprintCallable, Category = "Session")
	bool CanAffordGold(int32 Amount) const { return PlayerGold >= Amount; }

	/* 골드 차감 시도. 부족하면 아무것도 바꾸지 않고 false 반환, 성공 시 차감 후 true 반환.
	   bPlaySound=false는 서버 RPC처럼 "당사자가 아닌 쪽(호스트)"에서 대신 실행될 때 중복 재생을 막기 위함 */
	UFUNCTION(BlueprintCallable, Category = "Session")
	bool TrySpendGold(int32 Amount, bool bPlaySound = true);

	/* 골드 증감(델타 적용). 결과가 0 미만으로 내려가지 않도록 클램프.
	   bPlaySound=false는 서버 RPC처럼 "당사자가 아닌 쪽(호스트)"에서 대신 실행될 때 중복 재생을 막기 위함 */
	UFUNCTION(BlueprintCallable, Category = "Session")
	void AddGold(int32 Delta, bool bPlaySound = true);

	/* 회차 중 카드 제거 서비스 이용 횟수 (기본 75G에서 카드 제거할 때마다 +25G 누적 인상) */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	int32 CardRemovalCount = 0;

	/* 현재 카드 제거 비용 계산 헬퍼 함수 (75G + CardRemovalCount * 25G) */
	UFUNCTION(BlueprintCallable, Category = "Session")
	int32 GetCurrentCardRemovalCost() const { return 75 + (CardRemovalCount * 25); }

	/* 현재 회차 플레이어 최대 체력 (캐릭터 선택 시 동적 반영) */
	UPROPERTY(BlueprintReadWrite, Category = "Session|Stats")
	float PlayerMaxHP = 80.0f;

	/* 현재 회차 플레이어 현재 체력 (전투/휴식 층간 영구 유지) */
	UPROPERTY(BlueprintReadWrite, Category = "Session|Stats")
	float PlayerCurrentHP = 80.0f;

	/* 🤖 AI 보정모드 옵션 활성화 여부 (true일 경우 AI 보정모드 카드 일러스트 교체 표시) */
	UPROPERTY(BlueprintReadWrite, Category = "Session|Settings")
	bool bEnableAICorrectionMode = false;

	/* 🎭 현재 회차 선택된 캐릭터 식별자 ("OA" = 1번 캐릭터, "OB" = 2번 캐릭터, "OC" = 3번 캐릭터) */
	UPROPERTY(BlueprintReadWrite, Category = "Session|Character")
	FName SelectedCharacterID = FName("OA");

	/* 플레이어가 캐릭터 선택 화면에서 실제로 버튼을 클릭했거나(또는 저장된 런을 복원해) 명시적으로
	   캐릭터를 선택한 적이 있는지. false면 SelectedCharacterID는 그냥 하드코딩된 기본값일 뿐이므로,
	   CNF_CharacterSelectUI는 DT_CharacterData의 실제 첫 번째 행을 기본 선택으로 보여준다. */
	UPROPERTY(BlueprintReadWrite, Category = "Session|Character")
	bool bHasExplicitCharacterSelection = false;

	/* 캐릭터 선택 헬퍼 함수 (OA, OB, OC) */
	UFUNCTION(BlueprintCallable, Category = "Session|Character")
	void SelectCharacterID(FName InCharID);

	/* 현재 회차 마스터 덱 카드 ID 리스트. 보상·상점·카드 제거 시 갱신. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	TArray<FName> MasterDeckCardIDs;

	//덱 목록

	/*사용할 수 있는 덱 목록.*/
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Deck")
	TArray<FCNF_DeckSaveData> DeckList;

	/* 업적 조건 정의 DataTable (RowStruct = FCNF_AchievementDataRow). BP_GameInstance 기본값에서 지정하며 AchievementSubsystem 이 참조. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Achievement")
	TObjectPtr<UDataTable> AchievementDataTable;

	/* 전투에서 사용할려고 선택한 덱 목록*/
	UPROPERTY(BlueprintReadWrite, Category = "Deck")
	int32 SelectedDeckIndex = 0;

	/* 회차 중 수집한 성유물 ID 리스트. 전투 시작 시 RelicComponent 에 일괄 주입. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	TArray<FName> AcquiredRelicIDs;

	/* 회차 중 소지한 물약 ID 리스트 (최대 3개). PotionComponent 와 동기화. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	TArray<FName> AcquiredPotionIDs;

	/* 회차 중 지급된 저주 유물의 진행 상태(잔여 발동 횟수/지급 층수). Level 재로드에도 살아남는 원본.
	 * RelicComponent::Relics 는 매 BeginPlay 마다 이 배열로부터 다시 채워진다. */
	UPROPERTY(BlueprintReadWrite, Category = "Session")
	TArray<FCNF_TimedRelicState> ActiveTimedRelics;

	/* 방문 중인 상점의 상품 목록 캐시 (노드 재진입 시 무한 리롤 악용 방지) */
	UPROPERTY(BlueprintReadWrite, Category = "Session|Shop")
	FCNF_CachedShopStock CachedShopStock;

	// 회차 세션

	UFUNCTION(BlueprintCallable, Category = "Deck")
	bool SelectDeck(int32 DeckIndex);

	/* 현재 회차 MasterDeckCardIDs 를 새 덱 프리셋으로 DeckList 에 추가. 던전 클리어 시 호출. */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void SaveCurrentDeckAsNewPreset(FName NewDeckName);

	/* 선택한 카드 ID 를 현재 회차 덱에 추가. 카드 보상 선택 UI 에서 호출. */
	UFUNCTION(BlueprintCallable, Category = "Deck")
	void AddCardToDeck(FName CardID);

	/* 플레이어 사망 시 세션을 스타팅 덱·기본 골드(100G)로 초기화. */
	UFUNCTION(BlueprintCallable, Category = "Session")
	void ResetSession();

	/* 현재 세션 데이터를 SaveGameSubsystem 에 주입하여 .sav 파일로 기록. */
	UFUNCTION(BlueprintCallable, Category = "Session")
	void SaveSession();

	/* 진행 중인 런 체크포인트를 .sav 파일에 기록. 스테이지 클리어 후 "저장 후 Hall 복귀" 선택 시 호출. */
	UFUNCTION(BlueprintCallable, Category = "Session")
	void SaveRunProgress();

	/* .sav 파일에서 세션 데이터를 복원. 레벨 로드 후 GameMode 에서 호출. */
	UFUNCTION(BlueprintCallable, Category = "Session")
	void LoadSession();

	/* 세이브 파일(.sav)을 완전히 삭제하고 현재 회차 세션도 새 게임 상태로 초기화한다.
	   최고기록/도감 해금/저장된 런 체크포인트까지 전부 사라지는 전체 초기화(테스트/디버그용). */
	UFUNCTION(BlueprintCallable, Category = "Session")
	void ResetAllProgress();

	/* 던전/마을 진입 시 프레임 드랍(Hitch)을 방지하기 위해 핵심 데이터테이블 및 에셋을 사전 로드 */
	UFUNCTION(BlueprintCallable, Category = "Asset")
	void PreloadCommonGameAssets();

	/* ─── 중앙 캐시된 핵심 데이터테이블 (StaticLoadObject 중복 호출 및 히칭 방지) ─── */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data|Cached")
	TObjectPtr<UDataTable> CardDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data|Cached")
	TObjectPtr<UDataTable> RelicDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data|Cached")
	TObjectPtr<UDataTable> MonsterDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data|Cached")
	TObjectPtr<UDataTable> PotionDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data|Cached")
	TObjectPtr<UDataTable> BattleDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data|Cached")
	TObjectPtr<UDataTable> EventDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data|Cached")
	TObjectPtr<UDataTable> DialogueDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data|Cached")
	TObjectPtr<UDataTable> EnchantmentDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data|Cached")
	TObjectPtr<UDataTable> CharacterDataTable;

	/* 프로젝트 전체 UI에서 공통으로 사용할 기본 폰트. 여기서 한 번만 지정하면
	 * UCNF_WidgetBase를 상속하는 모든 위젯이 생성 시 자동으로 이 폰트를 적용받는다.
	 * (FontObject가 비어있으면 아무 위젯도 건드리지 않고 기존 폰트를 그대로 둔다.) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	FSlateFontInfo DefaultUIFont;

	/* DefaultUIFont를 쓸 때, 폰트 자체의 ascender/descender 메트릭이 한쪽으로 치우쳐 있어서
	 * 글자가 라인 박스 안에서 위/아래로 쏠려 보이는 걸 보정하는 전역 기본값(폰트 Size 대비
	 * 비율, 음수면 위로/양수면 아래로 이동. 예: -0.08이면 Size의 8%만큼 위로 이동).
	 * 개별 위젯에서 UCNF_WidgetBase::bOverrideTextBaselineOffsetRatio를 켜면 이 전역값 대신
	 * 그 위젯만의 값을 쓸 수 있다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	float DefaultTextBaselineOffsetRatio = 0.f;

	/* 월드 컨텍스트로부터 UCNF_GameInstance 인스턴스를 손쉽게 획득하는 정적 헬퍼 */
	static UCNF_GameInstance* Get(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Data|Cached")
	UDataTable* GetCardDataTable() const { return CardDataTable; }

	UFUNCTION(BlueprintPure, Category = "Data|Cached")
	UDataTable* GetRelicDataTable() const { return RelicDataTable; }

	UFUNCTION(BlueprintPure, Category = "Data|Cached")
	UDataTable* GetMonsterDataTable() const { return MonsterDataTable; }

	UFUNCTION(BlueprintPure, Category = "Data|Cached")
	UDataTable* GetPotionDataTable() const { return PotionDataTable; }

	UFUNCTION(BlueprintPure, Category = "Data|Cached")
	UDataTable* GetBattleDataTable() const { return BattleDataTable; }

	UFUNCTION(BlueprintPure, Category = "Data|Cached")
	UDataTable* GetEventDataTable() const { return EventDataTable; }

	UFUNCTION(BlueprintPure, Category = "Data|Cached")
	UDataTable* GetDialogueDataTable() const { return DialogueDataTable; }

	UFUNCTION(BlueprintPure, Category = "Data|Cached")
	UDataTable* GetEnchantmentDataTable() const { return EnchantmentDataTable; }

	UFUNCTION(BlueprintPure, Category = "Data|Cached")
	UDataTable* GetCharacterDataTable() const { return CharacterDataTable; }

	/* 🌐 콘솔 치트: 언어 전환. PIE 콘솔(~)에 "CNFLang en" / "CNFLang ja" / "CNFLang ko" 입력. */
	UFUNCTION(Exec)
	void CNFLang(const FString& Culture);

	/* 🌐 콘솔 치트: 모든 DataTable 텍스트를 한글로 채운 번역 템플릿(Content/Localization/Loc.template.json) 생성.
	 * ko 상태에서 "CNFLocExport" 실행 → 값만 번역해 Loc.en/ja.json 에 붙여넣기. */
	UFUNCTION(Exec)
	void CNFLocExport();

private:
	/* GameInstance 수명 동안 메모리에 상주시켜 레벨 로딩 렉을 방지하는 사전 로드 에셋 캐시 */
	UPROPERTY()
	TArray<TObjectPtr<UObject>> PreloadedPermanentAssets;
};
