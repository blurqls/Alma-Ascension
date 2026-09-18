// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CNF_PlayerController.generated.h"

class ACNF_CharacterBase;
class ACNF_BattleManager;

UCLASS()
class CODENEONFORGE_API ACNF_PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACNF_PlayerController();



	// ─── Server RPCs ─────────────────────────────────────────────────────────

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_PlayCardAbility(int32 HandIndex, ACNF_CharacterBase* TargetChar = nullptr, FName ExpectedCardID = NAME_None);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_UsePotion(int32 SlotIndex, ACNF_CharacterBase* TargetChar);

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_EndPlayerTurn();

	/* 2~9층 3택 선택지 중 하나를 선택. UI(Node Select)에서 호출. */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_SelectDungeonNode(int32 OptionIndex);

	/* 스테이지 클리어 후 "다음 스테이지 진행" 선택. UI(Stage Clear)에서 호출. */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_ChooseNextStage();

	/* 스테이지 클리어 후 "진행 저장 + Hall 복귀" 선택. UI(Stage Clear)에서 호출. */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_ChooseReturnToHall();

	/* 보상방에서 제시된 카드 3장 중 하나를 선택해(또는 NAME_None 으로 스킵) 보상을 확정. UI(CardRewardDraft)에서 호출. */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_ConfirmRoomReward(FName ChosenCardID);

	/* 상점 카드 구매 RPC (서버 권한 검증) */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_PurchaseShopCard(FName CardID, int32 Price);

	/* 상점 성유물 구매 RPC (서버 권한 검증) */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_PurchaseShopRelic(FName RelicID, int32 Price);

	/* 상점 물약 구매 RPC (서버 권한 검증) */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_PurchaseShopPotion(FName PotionID, int32 Price);

	/* 상점 카드 제거 서비스 구매 RPC (서버 권한 검증) */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_PurchaseCardRemoval(FName CardID, int32 Price);

	/* 휴식터(모닥불) 휴식 실행 RPC (서버 권한 검증 및 체력 회복) */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_ExecuteCampfireRest();

	/* 휴식터(모닥불) 카드 제련 실행 RPC (서버 권한 검증 및 카드 강화) */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_ExecuteCampfireUpgrade(int32 DeckIndex);

	/* 휴식터(모닥불) 종료 및 다음 층 전이 통보 RPC */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_FinishCampfire();

	/* 개발자 디버그 치트 위젯 클래스 (WBP_DebugCheatMenu) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Debug")
	TSubclassOf<UUserWidget> DebugCheatMenuClass;

	/* 디버그 메뉴 토글 단축키 (기본값: F12 - 언리얼 F1 와이어프레임 뷰 모드 충돌 방지) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Debug")
	FKey DebugToggleKey = EKeys::F12;

	/* 디버그 위젯 인스턴스 */
	UPROPERTY()
	TObjectPtr<UUserWidget> DebugCheatMenuInstance;

	UFUNCTION(BlueprintCallable, Category = "Debug")
	void ToggleDebugMenu();

	// 현재 레벨의 NodeManager 참조. DungeonWidget 등 UI에서 현재 스테이지/층수 표시에 사용.
	class ACNF_NodeManager* GetNodeManager() const;

	/* 플레이어가 현재 상점 노드에 유효하게 체류 중인지 검증 (상점 구매 RPC 검증용) */
	bool IsPlayerInActiveShopNode() const;

	/* 플레이어가 현재 휴식터 노드에 유효하게 체류 중인지 검증 (캠프파이어 RPC 검증용) */
	bool IsPlayerInActiveCampfireNode() const;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	ACNF_BattleManager* GetBattleManager() const;
};
