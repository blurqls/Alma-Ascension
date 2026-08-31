// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CNF_NPCBase.generated.h"

class USphereComponent;
class USkeletalMeshComponent;
class UWidgetComponent;
class UCNF_DialogueWidget;

/**
 * 마을(Hall)에 배치되어 플레이어와 상호작용하는 NPC 액터 베이스 클래스
 * - 근접 시 머리 위 '[F] 대화하기' 프롬프트 자동 표출
 * - F 키 또는 마우스 클릭 시 WBP_DialogueUI 대화창 호출
 */
UCLASS()
class CODENEONFORGE_API ACNF_NPCBase : public AActor
{
	GENERATED_BODY()

public:
	ACNF_NPCBase();

	/* NPC 고유 ID (DT_DialogueData 및 SaveGame 호감도 맵과 연동, 예: Helia, Vex, Kyle) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	FName NPCID = TEXT("Helia");

	/* NPC 표출 이름 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	FText NPCName;

	/* 상호작용 시 시작할 기본 대화 ID (DT_DialogueData 행 이름) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	FName DefaultDialogueID = TEXT("Dialogue_Helia_Greeting");

	/* 던전 안내 NPC 여부 (true일 경우 대화 종료 시 캐릭터 선택 화면 WBP_CharacterSelectUI 팝업) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	bool bIsDungeonGuideNPC = false;

	/* 대화창 위젯 클래스 (WBP_DialogueUI) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NPC|UI")
	TSubclassOf<UCNF_DialogueWidget> DialogueWidgetClass;

	/* 플레이어가 상호작용(F키/클릭)했을 때 호출 */
	UFUNCTION(BlueprintCallable, Category = "NPC")
	void Interact(APlayerController* InteractingPC);

	/* 상호작용 가능 여부 (플레이어가 반경 내에 있을 때 true) */
	UFUNCTION(BlueprintPure, Category = "NPC")
	bool IsPlayerInRange() const { return bPlayerInRange; }

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void HandleDialogueEnded(FName CompletedDialogueID);

protected:
	/* 3D 스켈레탈 메쉬 컴포넌트 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> MeshComponent;

	/* 상호작용 감지용 구체 콜리전 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> InteractionSphere;

	/* 머리 위 '[F] 대화하기' 안내 위젯 컴포넌트 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWidgetComponent> PromptWidgetComponent;

	/* 활성화된 대화창 위젯 인스턴스 */
	UPROPERTY()
	TObjectPtr<UCNF_DialogueWidget> ActiveDialogueWidget;

	/* 플레이어 반경 진입 여부 */
	bool bPlayerInRange = false;
};
