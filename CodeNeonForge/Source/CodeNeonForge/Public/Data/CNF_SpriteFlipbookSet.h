// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CNF_SpriteFlipbookSet.generated.h"

class UPaperFlipbook;
class UPaperZDAnimSequence;

/* Idle/Death 상태별 스프라이트 플립북 + Idle/Attack/Hit PaperZDAnimSequence 세트.
   FCNF_CharacterDataRow, FCNF_MonsterDataRow가 공유한다. */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_SpriteFlipbookSet
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperFlipbook> Idle;

	/* Idle을 감싼 PaperZDAnimSequence. 공유 AnimBP의 Idle Play Sequence 노드가 참조한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperZDAnimSequence> IdleSequence;

	/* PaperZDAnimSequence(+ CNF_AnimNotify_AttackImpact). PlayAttack()이 재생한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperZDAnimSequence> AttackSequence;

	/* PaperZDAnimSequence. PlayHit()이 "HitSlot"으로 재생한다.
	   TODO:: 몬스터는 아직 이 필드가 DataTable에 연결돼 있지 않다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperZDAnimSequence> HitSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperFlipbook> Death;
};
