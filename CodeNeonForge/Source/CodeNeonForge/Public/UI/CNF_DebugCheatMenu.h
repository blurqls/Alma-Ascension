// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_PopupBaseUI.h"
#include "Data/CNF_MonsterDataRow.h"
#include "Core/CNF_NodeTypes.h"
#include "CNF_DebugCheatMenu.generated.h"

class UTextBlock;
class UButton;
class UComboBoxString;
class USpinBox;
class UCheckBox;
class UDataTable;
class UCNF_GameInstance;
class ACNF_CharacterBase;
class ACNF_BattleManager;
class ACNF_NodeManager;

/**
 * 인게임 통합 마스터 개발자 디버그 & 치트 패널 C++ 베이스 클래스
 * F1 키로 언제든 토글되며 전투, 스탯, 몬스터 스폰, 덱 조작, 성유물/물약 주입, 노드 텔레포트, 세이브/로드를 제어합니다.
 * (상용화 Shipping 빌드 시 내부 치트 기능 자동 비활성화 적용)
 */
UCLASS()
class CODENEONFORGE_API UCNF_DebugCheatMenu : public UCNF_PopupBaseUI
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

public:
	// ─── 데이터테이블 에셋 연결 ───────────────────────────────────────────────────

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> CardDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> RelicDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> MonsterDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UDataTable> EventDataTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	TSubclassOf<ACNF_CharacterBase> MonsterBaseClass;

protected:
	// ─── 탭 1: 전투 & 스탯 제어 바인딩 ─────────────────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_KillAllEnemies;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_FullHeal;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_SetHP1;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_AddMana3;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_DrawCards5;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_DiscardHand;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ApplyVulnerable;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ApplyWeak;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_AddStrength10;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_AddDexterity10;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_AddBlock50;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_CleanseAll;

	// ─── 탭 2: 몬스터 스포너 바인딩 ───────────────────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UComboBoxString> Combo_MonsterList;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_SpawnMonster;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_SpawnDummy;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ClearAllMonsters;

	// ─── 탭 3: 카드 & 덱 조작 바인딩 ───────────────────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UComboBoxString> Combo_CardList;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_AddCardToHand;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_AddCardToDeck;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ExhaustHand;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_RecycleExhaust;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ShuffleDiscard;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_LoadStarterDeck;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_LoadMarkBurstDeck;

	// ─── 탭 4: 성유물, 물약, 재화 바인딩 ──────────────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UComboBoxString> Combo_RelicList;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_AddRelic;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ClearAllRelics;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_FillPotions;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_AddGold1000;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ResetGold;

	// ─── 탭 5: 노드 텔레포트 & 세이브 바인딩 ───────────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ForceCombatNode;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ForceBossNode;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ForceRewardNode;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ForceEventNode;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ClearCurrentStage;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_SaveGame;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_LoadGame;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<USpinBox> Spin_CurrentFloor;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<USpinBox> Spin_AscensionLevel;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_ApplySessionData;

	// ─── 탭 6: 배속 제어 바인딩 ───────────────────────────────────────────────────

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_Speed05x;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_Speed10x;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_Speed20x;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_Speed30x;

	UPROPERTY(meta = (BindWidget, OptionalWidget = true))
	TObjectPtr<UButton> Btn_Close;

public:
	// ─── 치트 실행 함수들 (블루프린트 호출 가능) ───────────────────────────────────

	UFUNCTION(BlueprintCallable, Category = "Cheat|Combat")
	void Cheat_KillAllEnemies();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Combat")
	void Cheat_FullHeal();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Combat")
	void Cheat_SetHP1();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Combat")
	void Cheat_AddMana(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Combat")
	void Cheat_DrawCards(int32 Count);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Combat")
	void Cheat_DiscardHand();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Status")
	void Cheat_ApplyVulnerable(float Stacks);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Status")
	void Cheat_ApplyWeak(float Stacks);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Status")
	void Cheat_AddStrength(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Status")
	void Cheat_AddDexterity(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Status")
	void Cheat_AddBlock(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Status")
	void Cheat_CleanseAll();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Monster")
	void Cheat_SpawnMonster(FName MonsterID);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Monster")
	void Cheat_SpawnTrainingDummy();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Monster")
	void Cheat_ClearAllMonsters();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Cards")
	void Cheat_AddCardToHand(FName CardID);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Cards")
	void Cheat_AddCardToDeck(FName CardID);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Cards")
	void Cheat_ExhaustHand();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Cards")
	void Cheat_RecycleExhaust();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Cards")
	void Cheat_ShuffleDiscard();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Cards")
	void Cheat_LoadStarterDeck();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Cards")
	void Cheat_LoadMarkBurstDeck();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Relic")
	void Cheat_AddRelic(FName RelicID);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Relic")
	void Cheat_ClearAllRelics();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Potion")
	void Cheat_FillPotions();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Session")
	void Cheat_AddGold(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Session")
	void Cheat_SetFloor(int32 NewFloor);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Session")
	void Cheat_SetAscension(int32 NewAscension);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Node")
	void Cheat_ForceNodeType(ECNF_NodeType TargetNodeType);

	UFUNCTION(BlueprintCallable, Category = "Cheat|Node")
	void Cheat_ClearStage();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Save")
	void Cheat_SaveGame();

	UFUNCTION(BlueprintCallable, Category = "Cheat|Save")
	void Cheat_LoadGame();

	UFUNCTION(BlueprintCallable, Category = "Cheat|System")
	void Cheat_SetGameSpeed(float Speed);

private:
	// ─── 내부 버튼 클릭 이벤트 핸들러 (AddDynamic 호환) ──────────────────────────
	UFUNCTION() void OnAddMana3Clicked();
	UFUNCTION() void OnDrawCards5Clicked();
	UFUNCTION() void OnApplyVulnerableClicked();
	UFUNCTION() void OnApplyWeakClicked();
	UFUNCTION() void OnAddStrength10Clicked();
	UFUNCTION() void OnAddDexterity10Clicked();
	UFUNCTION() void OnAddBlock50Clicked();
	UFUNCTION() void OnSpawnMonsterClicked();
	UFUNCTION() void OnAddCardToHandClicked();
	UFUNCTION() void OnAddCardToDeckClicked();
	UFUNCTION() void OnExhaustHandClicked();
	UFUNCTION() void OnRecycleExhaustClicked();
	UFUNCTION() void OnShuffleDiscardClicked();
	UFUNCTION() void OnAddRelicClicked();
	UFUNCTION() void OnClearAllRelicsClicked();
	UFUNCTION() void OnFillPotionsClicked();
	UFUNCTION() void OnAddGold1000Clicked();
	UFUNCTION() void OnResetGoldClicked();
	UFUNCTION() void OnApplySessionDataClicked();
	UFUNCTION() void OnForceCombatNodeClicked();
	UFUNCTION() void OnForceBossNodeClicked();
	UFUNCTION() void OnForceRewardNodeClicked();
	UFUNCTION() void OnForceEventNodeClicked();
	UFUNCTION() void OnClearCurrentStageClicked();
	UFUNCTION() void OnSaveGameClicked();
	UFUNCTION() void OnLoadGameClicked();
	UFUNCTION() void OnSpeed05xClicked();
	UFUNCTION() void OnSpeed10xClicked();
	UFUNCTION() void OnSpeed20xClicked();
	UFUNCTION() void OnSpeed30xClicked();

	void PopulateComboBoxes();
	UCNF_GameInstance* GetCNFGameInstance() const;
	ACNF_CharacterBase* GetPlayerCharacter() const;
	ACNF_BattleManager* GetBattleManager() const;
	ACNF_NodeManager* GetNodeManager() const;
};
