// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PaperZDAnimInstance.h"
#include "CNF_PaperZDAnimInstance.generated.h"

class UPaperZDAnimSequence;

/* 모든 2D 캐릭터가 공유하는 단일 AnimBP의 부모 클래스. 캐릭터별 시퀀스는 그래프가 아니라 이 인스턴스의
   프로퍼티에 담긴다(ACNF_CharacterPlayer2D::ApplySpriteFlipbook에서 대입).
   그래프: Idle → Override Slot "DefaultSlot"(Attack) → Override Slot "HitSlot"(Hit) → Output.
   Hit이 Attack과 슬롯을 분리된 이유: 같은 슬롯이면 동시 발생 시(반격 등) 한쪽이 다른 쪽을 끊어버림. */
UCLASS(Blueprintable)
class CODENEONFORGE_API UCNF_PaperZDAnimInstance : public UPaperZDAnimInstance
{
	GENERATED_BODY()

public:
	/* AnimGraph의 Idle Play Sequence 노드가 참조하는 변수 ("Get IdleSequence"로 바인딩). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CNF")
	TObjectPtr<UPaperZDAnimSequence> IdleSequence;

	/* PlayAttack()이 "DefaultSlot" 오버라이드 슬롯으로 재생할 시퀀스.
	   TODO:: 이 시퀀스 타임라인에 CNF_AnimNotify_AttackImpact 노티파이가 심어져 있어야 실제 타격
	   시점에 ACNF_CharacterBase::OnAttackImpact가 발동한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CNF")
	TObjectPtr<UPaperZDAnimSequence> AttackSequence;

	/* PlayBuff()가 "DefaultSlot"으로 재생할 시퀀스. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CNF")
	TObjectPtr<UPaperZDAnimSequence> BuffSequence;

	/* PlayHit()이 "HitSlot" 오버라이드 슬롯으로 재생할 시퀀스. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CNF")
	TObjectPtr<UPaperZDAnimSequence> HitSequence;

	/* AttackSequence를 "DefaultSlot"으로 재생한다. 성공 시 OutDuration에 재생 길이(초, 최소 0.6초)를 채우고
	   true를 반환한다. AttackSequence 미설정/로드 실패/재생 실패 시 false와 함께 원인을 로그로 남긴다. */
	bool PlayAttack(float& OutDuration);

	/* BuffSequence를 "DefaultSlot"으로 재생한다. 반환/로그 규칙은 PlayAttack()과 동일. */
	bool PlayBuff(float& OutDuration);

	/* HitSequence를 "HitSlot"으로 재생한다. HitSequence 미설정/로드 실패/재생 실패 시 false와 함께
	   원인을 로그로 남긴다. */
	bool PlayHit();

private:
	bool PlayDefaultSlot(UPaperZDAnimSequence* Sequence, const TCHAR* SequenceLabel, float& OutDuration);
};
