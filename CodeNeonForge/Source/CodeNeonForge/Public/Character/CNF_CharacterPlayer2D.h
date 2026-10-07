// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/CNF_CharacterBase.h"
#include "CNF_CharacterPlayer2D.generated.h"

class UPaperFlipbookComponent;
class UPaperZDAnimationComponent;
class UStaticMeshComponent;
class UMaterialInterface;

/* ACNF_CharacterBase의 GAS/전투 로직은 그대로 두고, 3D 스켈레탈 메시 대신
   PaperZD 2D 스프라이트로 렌더링하기 위한 실험용 서브클래스. */
UCLASS()
class CODENEONFORGE_API ACNF_CharacterPlayer2D : public ACNF_CharacterBase
{
	GENERATED_BODY()

public:
	ACNF_CharacterPlayer2D();

	/* 스케일이 반영된 Idle 스프라이트 바운드를 타겟팅 영역으로 쓴다. */
	virtual FBox GetTargetingBounds() const override;

protected:
	/* Super::BeginPlay() 이후(=PaperZDAnimComponent::BeginPlay()까지 끝난 시점)에 시퀀스를 한 번 더
	   동기화한다. PossessedBy가 컴포넌트 BeginPlay보다 먼저 돌면 ApplySpriteFlipbook의 세팅이 날아갈 수
	   있어서, 그 경우에도 Idle이 반영되도록 보장하기 위함. */
	virtual void BeginPlay() override;

	/* 체력바/상태바 자동 배치 기준을 캡슐 대신 FlipbookComponent 바운드로 재정의한다. */
	virtual float GetAutoWidgetTopOffset() const override;
	virtual float GetAutoWidgetBottomOffset() const override;

	/* 위젯 앵커 기준 스프라이트 바운드(월드). PaperZD는 시퀀스를 다음 틱에야 FlipbookComponent에
	   반영하므로, 현재 프레임 대신 데이터상의 Idle 플립북을 우선 기준으로 삼는다(없으면 컴포넌트 바운드). */
	FBoxSphereBounds GetWidgetReferenceSpriteBounds() const;

	void ApplySpriteScale(float InSpriteScale);

	/* Idle 플립북 바운드의 바닥이 액터 원점 Z에 오도록 FlipbookComponent 높이를 맞춘다(스폰 Z가 같으면 바닥 정렬). */
	void AlignSpriteBottomToActorOrigin();

	/* 데이터(CachedSprites)상 Idle 시퀀스의 대표 플립북. 바닥 정렬/위젯 앵커의 공통 기준. 없으면 nullptr. */
	const class UPaperFlipbook* GetIdleReferenceFlipbook() const;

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
	virtual float PlayBuffAnimation() override;
	virtual void PlayHitVisual() override;
	virtual float ApplyDeathVisual() override;
	virtual bool CanDeferAttackImpactToNotify() const override;

	/* InFlipbook을 동기 로드해 FlipbookComponent에서 직접 반복 재생하고, 재생 길이(GetTotalDuration,
	   없으면 FallbackDuration)를 반환한다. ApplyDeathVisual()이 사용하는 공통 처리. */
	float PlayTransientFlipbookState(const TSoftObjectPtr<class UPaperFlipbook>& InFlipbook, float FallbackDuration);

	/* CachedSprites의 Idle/Attack/Buff/HitSequence 중 값이 있는 것만 UCNF_PaperZDAnimInstance에 대입하고
	   그 인스턴스를 반환한다. PaperZDAnimComponent가 없거나 AnimInstance가 그 타입이 아니면 nullptr. */
	class UCNF_PaperZDAnimInstance* SyncCachedSequencesToAnimInstance();

	void RandomizeIdleStartTime(class UCNF_PaperZDAnimInstance* ZDInstance);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PaperZD", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPaperFlipbookComponent> FlipbookComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PaperZD", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPaperZDAnimationComponent> PaperZDAnimComponent;

	/* 발밑 원형 그림자. FlipbookComponent에 붙어 스프라이트 스케일/바닥 정렬을 그대로 따라간다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PaperZD|Shadow", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> ShadowComponent;

	/* 그림자 머티리얼(Translucent/Unlit, 검은색 + 원형 그라데이션 Opacity). 비워두면 그림자를 숨긴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PaperZD|Shadow")
	TObjectPtr<UMaterialInterface> ShadowMaterial;

	/* Idle 스프라이트 폭 대비 그림자 가로 길이 비율. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PaperZD|Shadow", meta = (ClampMin = "0.0"))
	float ShadowWidthRatio = 0.6f;

	/* 그림자 가로 길이 대비 세로 길이 비율(타원 납작함). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PaperZD|Shadow", meta = (ClampMin = "0.0"))
	float ShadowHeightRatio = 0.2f;

	/* 그림자 중심을 발 라인에서 아래로 내리는 정도(그림자 세로 길이 대비). 배틀 카메라가 수평이라 발 라인 위쪽은
	   스프라이트에 가려지므로, 진한 중심부가 발밑에 보이도록 내린다. 0 = 중심이 발 라인, 0.5 = 윗변이 발 라인. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PaperZD|Shadow")
	float ShadowDropRatio = 0.35f;

	/* 스프라이트 평면보다 카메라 반대쪽(-Y)으로 그림자를 미는 거리. 같은 평면이면 그림자가 발 위에 덮여 그려진다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PaperZD|Shadow", meta = (ClampMin = "0.0"))
	float ShadowBehindOffset = 2.0f;

	/* 스프라이트 배율(SpriteScale)이 그림자 크기에 반영되는 정도. 1 = 배율 그대로, 0.5 = 2배 스케일일 때 약 1.41배, 0 = 배율 무시. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PaperZD|Shadow", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ShadowScaleExponent = 0.5f;

	/* Idle 스프라이트 바닥에 맞춰 그림자 크기/위치를 갱신한다. */
	void UpdateShadow();

	FCNF_SpriteFlipbookSet CachedSprites;

	FVector BaseSpriteScale = FVector::OneVector;
	bool bBaseSpriteScaleCached = false;
};
