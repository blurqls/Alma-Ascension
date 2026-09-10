// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CNF_SpriteFlipbookSet.generated.h"

class UPaperFlipbook;

/* Idle/Attack/Hit/Death 상태별 스프라이트 플립북 세트. FCNF_CharacterDataRow, FCNF_MonsterDataRow가 공유한다. */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_SpriteFlipbookSet
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperFlipbook> Idle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperFlipbook> Attack;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperFlipbook> Hit;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperFlipbook> Death;
};
