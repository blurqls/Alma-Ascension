// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Data/CNF_SpriteFlipbookSet.h"
#include "CNF_CharacterDataRow.generated.h"

class UTexture2D;
class UPaperFlipbook;

/**
 * 캐릭터 데이터테이블 행 구조체 (DT_CharacterData 전용)
 */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_CharacterDataRow : public FTableRowBase
{
	GENERATED_BODY()

public:
	/* 캐릭터 고유 식별자 (예: "OA", "OB", "OC") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	FName CharacterID;

	/* 캐릭터 표시 이름 (예: "아이언클래드 (요원 A)") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	FText CharacterName;

	/* 캐릭터 스토리 및 플레이스타일 설명 텍스트 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	FText Description;

	/* 시작 최대 체력 (예: 80, 70, 75) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Stats")
	int32 BaseMaxHP = 80;

	/* 시작 골드 (예: 99) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "2. Stats")
	int32 StartingGold = 99;

	/* 캐릭터 고유 색상. CharacterSelectUI 하단 NavBar의 Image_Back1/Image_Embark1 Color and
	 * Opacity에 그대로 적용되어, 캐릭터마다 다른 색감의 뒤로가기/출전 버튼을 표현한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "1. Identity")
	FLinearColor CharacterPersnalColor = FLinearColor::White;

	/* 우측 대형 배경 이미지 에셋. UTexture2D 또는 UMaterialInterface(머티리얼/머티리얼 인스턴스)
	 * 중 하나를 넣을 수 있다 - 실제 타입에 맞춰 CharacterSelectUI가 알아서 텍스처/머티리얼
	 * 브러시로 적용한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Assets", meta = (AllowedClasses = "/Script/Engine.Texture2D,/Script/Engine.MaterialInterface"))
	TSoftObjectPtr<UObject> BackgroundTexture;

	/* 캐릭터 Live2D(동영상) 텍스처 에셋. 미디어 플레이어 등으로 재생된 프레임을 받는
	 * UTexture2D(예: 렌더타겟 또는 영상 텍스처)를 할당한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Assets")
	TSoftObjectPtr<UTexture2D> CharacterLive2D;

	/* 하단 선택 썸네일 초상화 아이콘 에셋 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Assets")
	TSoftObjectPtr<UTexture2D> PortraitTexture;

	/* Idle을 감싼 PaperZDAnimSequence. 공유 AnimBP의 Idle Play Sequence 노드가 참조한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Assets")
	TSoftObjectPtr<class UPaperZDAnimSequence> IdleSequence;

	/* PaperZDAnimSequence(+ CNF_AnimNotify_AttackImpact). PlayAttack()이 재생한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Assets")
	TSoftObjectPtr<class UPaperZDAnimSequence> AttackSequence;

	/* PaperZDAnimSequence. PlayHit()이 "HitSlot"으로 재생한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Assets")
	TSoftObjectPtr<class UPaperZDAnimSequence> HitSequence;

	/* Death 스프라이트 플립북 (ACNF_CharacterPlayer2D 전용). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Assets")
	TSoftObjectPtr<UPaperFlipbook> DeathFlipbook;

	/* DeathFlipbook 원본 아트가 반대 방향을 보고 있을 때 좌우 반전해서 재생. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "3. Assets")
	bool bMirrorDeathFlipbook = false;

	/* 시작 고유 유물 ID (예: "Relic_BurningBlood", "Relic_RingOfSnake") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "4. Starting Equipment")
	FName StartingRelicID;

	/* 시작 고유 유물 한글 이름 (예: "🔥 불타는 혈액") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "4. Starting Equipment")
	FText StartingRelicName;

	/* 시작 고유 유물 설명 (예: "매 전투 종료 시, 체력을 6 회복합니다.") */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "4. Starting Equipment")
	FText StartingRelicDescription;

	/* 시작 스타팅 덱 카드 ID 리스트 (10~12장 구성) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "4. Starting Equipment")
	TArray<FName> StartingDeckCardIDs;
};
