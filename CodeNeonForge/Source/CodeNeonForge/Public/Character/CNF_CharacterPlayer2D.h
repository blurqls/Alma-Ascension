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
	/* Super::BeginPlay() 이후(=PaperZDAnimComponent::BeginPlay()까지 끝난 시점)에 시퀀스를 한 번 더
	   동기화한다. PossessedBy가 컴포넌트 BeginPlay보다 먼저 돌면 ApplySpriteFlipbook의 세팅이 날아갈 수
	   있어서, 그 경우에도 Idle이 반영되도록 보장하기 위함. */
	virtual void BeginPlay() override;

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

	/* 몬스터/캐릭터 데이터의 상태별 플립북/시퀀스를 캐싱하고, PaperZD AnimInstance에 시퀀스를 대입한다. */
	virtual void ApplySpriteFlipbook(const FCNF_SpriteFlipbookSet& InSprites) override;

	virtual float PlayAttackAnimation(const TSoftObjectPtr<class UAnimMontage>& OverrideMontage) override;
	virtual void PlayHitVisual() override;
	virtual float ApplyDeathVisual() override;
	virtual bool CanDeferAttackImpactToNotify() const override;

	void SetFlipbookState(const TSoftObjectPtr<class UPaperFlipbook>& InFlipbook);

	/* InFlipbook으로 전환하고 재생 길이(GetTotalDuration, 없으면 FallbackDuration)를 반환한다.
	   Death 훅이 사용하는 공통 처리 — Animation은 AnimBP(PaperZD) 쪽에서 재생된다. */
	float PlayTransientFlipbookState(const TSoftObjectPtr<class UPaperFlipbook>& InFlipbook, float FallbackDuration);

	/* CachedSprites의 Idle/Attack/HitSequence 중 값이 있는 것만 UCNF_PaperZDAnimInstance에 대입하고
	   그 인스턴스를 반환한다. PaperZDAnimComponent가 없거나 AnimInstance가 그 타입이 아니면 nullptr. */
	class UCNF_PaperZDAnimInstance* SyncCachedSequencesToAnimInstance();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PaperZD", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPaperFlipbookComponent> FlipbookComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PaperZD", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPaperZDAnimationComponent> PaperZDAnimComponent;

	FCNF_SpriteFlipbookSet CachedSprites;
};
