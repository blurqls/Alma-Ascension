// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CNF_SpriteFlipbookSet.generated.h"

class UPaperFlipbook;
class UPaperZDAnimSequence;
class USoundBase;

/* Death 스프라이트 플립북 + Idle/Attack/Hit PaperZDAnimSequence 세트.
   FCNF_CharacterDataRow, FCNF_MonsterDataRow가 공유한다. */
USTRUCT(BlueprintType)
struct CODENEONFORGE_API FCNF_SpriteFlipbookSet
{
	GENERATED_BODY()

	/* Idle을 감싼 PaperZDAnimSequence. 공유 AnimBP의 Idle Play Sequence 노드가 참조한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperZDAnimSequence> IdleSequence;

	/* PaperZDAnimSequence(+ CNF_AnimNotify_AttackImpact). PlayAttack()이 재생한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperZDAnimSequence> AttackSequence;

	/* Buff 의도 행동 시 재생. 비어 있으면 Idle 유지. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperZDAnimSequence> BuffSequence;

	/* PaperZDAnimSequence. PlayHit()이 "HitSlot"으로 재생한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperZDAnimSequence> HitSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<UPaperFlipbook> Death;

	/* Death 플립북을 좌우 반전해서 렌더링할지 여부.
	   AnimBP 경로를 안 타 자동 미러링이 안 되므로 원본 아트 방향에 맞춰 수동으로 지정한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	bool bMirrorDeath = false;

	/* Death 플립북 재생 시작 시 재생할 SFX. 비어 있으면 무음. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	TSoftObjectPtr<USoundBase> DeathSFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprite")
	float SpriteScale = 1.0f;
};
