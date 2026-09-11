// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/CNF_CharacterBase.h"
#include "CNF_CharacterPlayer2D.generated.h"

class UPaperFlipbookComponent;
class UPaperZDAnimationComponent;

/* ACNF_CharacterBase의 GAS/전투 로직은 그대로 두고, 3D 스켈레탈 메시 대신
   PaperZD 2D 스프라이트로 렌더링하기 위한 실험용 서브클래스. */
UCLASS()
class CODENEONFORGE_API ACNF_CharacterPlayer2D : public ACNF_CharacterBase
{
	GENERATED_BODY()

public:
	ACNF_CharacterPlayer2D();

protected:
	/* 체력바/상태바 자동 배치 기준을 캡슐 대신 FlipbookComponent 바운드로 재정의한다. */
	virtual float GetAutoWidgetTopOffset() const override;
	virtual float GetAutoWidgetBottomOffset() const override;

	/* 하이라이트(CustomDepth) 대상을 3D 메시(숨겨져 있음) 대신 FlipbookComponent로 재정의한다. */
	virtual UPrimitiveComponent* GetHighlightTargetComponent() const override;

	/* 반투명 스프라이트 머티리얼은 CustomDepth 아웃라인이 제대로 안 그려져서, 스프라이트 색상을
	   틴트했다가 되돌리는 방식으로 대체한다. */
	virtual void SetEnemyHighlight(bool bHighlight) override;

	/* 타겟팅 하이라이트 시 입힐 틴트 색상 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PaperZD")
	FLinearColor HighlightTintColor = FLinearColor(1.0f, 0.85f, 0.1f, 1.0f);

	/* 몬스터/캐릭터 데이터의 상태별 플립북을 캐싱하고 Idle로 초기화한다. */
	virtual void ApplySpriteFlipbook(const FCNF_SpriteFlipbookSet& InSprites) override;

	virtual float PlayAttackAnimation(const TSoftObjectPtr<class UAnimMontage>& OverrideMontage) override;
	virtual void PlayHitVisual() override;
	virtual float ApplyDeathVisual() override;

	void SetFlipbookState(const TSoftObjectPtr<class UPaperFlipbook>& InFlipbook);

	/* ForGeneration이 예약 시점 이후로도 여전히 SpriteStateGeneration과 같을 때만 Idle로 되돌린다.
	   호출마다 로컬 FTimerHandle을 쓰므로 Attack/Hit/Death 서로가 서로의 타이머를 알 필요가 없다. */
	void RevertToIdleAfter(float Duration, int32 ForGeneration);

	/* InFlipbook으로 전환하고, 재생 길이(GetTotalDuration, 없으면 FallbackDuration)만큼 뒤 bRevertToIdle이면
	   Idle로 되돌린다. Attack/Hit/Death 세 훅이 공유하는 공통 처리. */
	float PlayTransientFlipbookState(const TSoftObjectPtr<class UPaperFlipbook>& InFlipbook, float FallbackDuration, bool bRevertToIdle);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PaperZD", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPaperFlipbookComponent> FlipbookComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PaperZD", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPaperZDAnimationComponent> PaperZDAnimComponent;

	FCNF_SpriteFlipbookSet CachedSprites;

	/* Attack/Hit/Death 호출마다 증가. 예약된 Idle 복귀 델리게이트는 발동 시점에 이 값이 자신이
	   예약될 때와 같은지만 확인하므로, 서로 다른 타이머를 직접 참조하거나 취소할 필요가 없다. */
	int32 SpriteStateGeneration = 0;
};
